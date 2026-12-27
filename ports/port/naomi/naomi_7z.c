/*
 * naomi_7z.c  The ROM set's files from a 7z of it: the archive's headers, and its LZMA or LZMA2 streams, unpacked
 * in order and each file given to the caller as it goes by. A set is often one solid stream, so the files are taken
 * in one pass. The methods a ROM set never has (filters, encryption, several packed streams to a folder) are refused.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "LzmaDec.h"
#include "naomi_host.h"

#define MAX_FOLDERS 256
#define MAX_FILES 1024
#define OUT_SIZE (1u << 20)

typedef struct {
    int method;                 /* 0 copy, 1 LZMA, 2 LZMA2 */
    uint8_t props[5];
    uint64_t pack_at, pack_size, size;
    uint32_t streams;           /* files in it */
} FOLDER;

typedef struct {
    char name[128];             /* without its folder */
    uint64_t size;
    uint32_t crc;
    int empty;
} ENTRY;

typedef struct {
    FOLDER folder[MAX_FOLDERS];
    uint32_t folders;
    ENTRY file[MAX_FILES];
    uint32_t files;
    uint64_t sub_size[MAX_FILES];
    uint32_t sub_crc[MAX_FILES];
    uint32_t subs;
} ARCHIVE;

typedef struct {
    const uint8_t *p, *end;
    int bad;
} READER;

static void* sz_alloc(ISzAllocPtr a, size_t n) {
    (void)a;
    return malloc(n);
}

static void sz_free(ISzAllocPtr a, void* p) {
    (void)a;
    free(p);
}

static const ISzAlloc heap = { sz_alloc, sz_free };

static uint32_t byte(READER* r) {
    if (r->p >= r->end) {
        r->bad = 1;
        return 0;
    }
    return *r->p++;
}

static uint32_t get32(const uint8_t* p) {
    return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

/* a number: the first byte's leading ones say how many more there are */
static uint64_t number(READER* r) {
    uint32_t first = byte(r), mask = 0x80;
    uint64_t v = 0;
    int i;
    for (i = 0; i < 8; i++, mask >>= 1) {
        if (!(first & mask)) {
            return v | (uint64_t)(first & (mask - 1)) << (8 * i);
        }
        v |= (uint64_t)byte(r) << (8 * i);
    }
    return v;
}

static const uint8_t* skip(READER* r, uint64_t n) {
    const uint8_t* p = r->p;
    if (n > (uint64_t)(r->end - r->p)) {
        r->bad = 1;
        return r->end;
    }
    r->p += (size_t)n;
    return p;
}

/* a bit for each of n, or "all": into set */
static void bits(READER* r, uint32_t n, uint8_t* set, int all_byte) {
    uint32_t i, v = 0, mask = 0;
    if (all_byte && byte(r) != 0) {
        memset(set, 1, n);
        return;
    }
    for (i = 0; i < n; i++, mask >>= 1) {
        if (mask == 0) {
            v = byte(r);
            mask = 0x80;
        }
        set[i] = (v & mask) != 0;
    }
}

static int folder(READER* r, FOLDER* f) {
    uint32_t coders = (uint32_t)number(r), flags, n, i;
    uint64_t id = 0;
    const uint8_t* p;
    if (coders != 1) {
        return 0;
    }
    flags = byte(r);
    n = flags & 15;
    p = skip(r, n);
    for (i = 0; !r->bad && i < n; i++) {
        id = id << 8 | p[i];
    }
    if (flags & 0x10) {
        return 0;       /* not one stream in and one out */
    }
    if (flags & 0x20) {
        uint64_t size = number(r);
        p = skip(r, size);
        if (!r->bad) {
            memcpy(f->props, p, size < sizeof f->props ? (size_t)size : sizeof f->props);
        }
    }
    f->method = id == 0 ? 0 : id == 0x030101 ? 1 : id == 0x21 ? 2 : -1;
    return !r->bad && f->method >= 0;
}

/* a streams' part of a header: where the folders are packed, how, and the files in each */
static int streams(READER* r, ARCHIVE* a) {
    uint64_t at = 0, sizes[MAX_FOLDERS];
    uint32_t packs = 0, i, k, id;
    uint8_t has[MAX_FILES];
    uint32_t folder_crc[MAX_FOLDERS];
    uint8_t folder_has[MAX_FOLDERS];
    memset(sizes, 0, sizeof sizes);
    memset(folder_has, 0, sizeof folder_has);
    for (;;) {
        id = (uint32_t)number(r);
        if (r->bad) {
            return 0;
        }
        if (id == 0) {
            break;
        } else if (id == 6) {                           /* the packed streams */
            at = 32 + number(r);
            packs = (uint32_t)number(r);
            if (packs > MAX_FOLDERS) {
                return 0;
            }
            while ((id = (uint32_t)number(r)) != 0 && !r->bad) {
                if (id == 9) {
                    for (i = 0; i < packs; i++) {
                        sizes[i] = number(r);
                    }
                } else if (id == 10) {
                    bits(r, packs, has, 1);
                    for (i = 0; i < packs; i++) {
                        if (has[i]) {
                            skip(r, 4);
                        }
                    }
                } else {
                    return 0;
                }
            }
        } else if (id == 7) {                           /* the folders */
            if (number(r) != 11) {
                return 0;
            }
            a->folders = (uint32_t)number(r);
            if (a->folders > MAX_FOLDERS || a->folders != packs || byte(r) != 0) {
                return 0;
            }
            for (i = 0; i < a->folders; i++) {
                if (!folder(r, &a->folder[i])) {
                    return 0;
                }
                a->folder[i].pack_at = at;
                a->folder[i].pack_size = sizes[i];
                a->folder[i].streams = 1;
                at += sizes[i];
            }
            if (number(r) != 12) {
                return 0;
            }
            for (i = 0; i < a->folders; i++) {
                a->folder[i].size = number(r);
            }
            while ((id = (uint32_t)number(r)) != 0 && !r->bad) {
                if (id != 10) {
                    return 0;
                }
                bits(r, a->folders, folder_has, 1);
                for (i = 0; i < a->folders; i++) {
                    if (folder_has[i]) {
                        folder_crc[i] = get32(skip(r, r->end - r->p >= 4 ? 4 : 0));
                    }
                }
            }
        } else if (id == 8) {                           /* the files in each folder */
            uint32_t unknown = 0;
            id = (uint32_t)number(r);
            if (id == 13) {
                for (i = 0; i < a->folders; i++) {
                    a->folder[i].streams = (uint32_t)number(r);
                }
                id = (uint32_t)number(r);
            }
            a->subs = 0;
            for (i = 0; i < a->folders; i++) {
                uint64_t left = a->folder[i].size;
                if (a->folder[i].streams > MAX_FILES - a->subs) {
                    return 0;
                }
                for (k = 0; k < a->folder[i].streams; k++) {
                    uint64_t n = left;
                    if (k + 1 < a->folder[i].streams) {
                        n = id == 9 ? number(r) : 0;
                    }
                    if (n > left) {
                        return 0;
                    }
                    left -= n;
                    a->sub_size[a->subs++] = n;
                }
            }
            if (id == 9) {
                id = (uint32_t)number(r);
            }
            for (i = k = 0; i < a->folders; k += a->folder[i++].streams) {
                if (a->folder[i].streams == 1 && folder_has[i]) {
                    a->sub_crc[k] = folder_crc[i];
                } else {
                    unknown += a->folder[i].streams;
                }
            }
            while (id != 0 && !r->bad) {
                if (id != 10) {
                    return 0;
                }
                bits(r, unknown, has, 1);
                for (i = k = unknown = 0; i < a->folders; i++) {
                    uint32_t j;
                    for (j = 0; j < a->folder[i].streams; j++, k++) {
                        if (a->folder[i].streams == 1 && folder_has[i]) {
                            continue;
                        }
                        a->sub_crc[k] = has[unknown] ? get32(skip(r, r->end - r->p >= 4 ? 4 : 0)) : 0;
                        unknown++;
                    }
                }
                id = (uint32_t)number(r);
            }
        } else {
            return 0;
        }
    }
    if (a->subs == 0) {                                 /* no list: a file a folder */
        for (i = 0; i < a->folders; i++) {
            a->sub_size[i] = a->folder[i].size;
            a->sub_crc[i] = folder_has[i] ? folder_crc[i] : 0;
        }
        a->subs = a->folders;
    }
    return !r->bad;
}

static int files(READER* r, ARCHIVE* a) {
    uint8_t empty[MAX_FILES];
    uint32_t i, k, id;
    a->files = (uint32_t)number(r);
    if (a->files > MAX_FILES) {
        return 0;
    }
    memset(empty, 0, sizeof empty);
    while ((id = (uint32_t)number(r)) != 0 && !r->bad) {
        uint64_t size = number(r);
        READER p;
        p.p = skip(r, size);
        p.end = r->p;
        p.bad = r->bad;
        if (id == 14) {
            bits(&p, a->files, empty, 0);
        } else if (id == 17) {
            if (byte(&p) != 0) {
                return 0;
            }
            for (i = 0; i < a->files; i++) {
                char* o = a->file[i].name;
                for (k = 0;;) {
                    uint32_t c = byte(&p);
                    c |= byte(&p) << 8;
                    if (p.bad || c == 0) {
                        break;
                    }
                    if (c == '/' || c == '\\') {
                        k = 0;
                    } else if (k < sizeof a->file[i].name - 1) {
                        o[k++] = (char)(c >= 'A' && c <= 'Z' ? c + 32 : c < 127 ? c : '?');
                    }
                }
                o[k] = 0;
            }
        }
        if (p.bad) {
            return 0;
        }
    }
    for (i = k = 0; i < a->files; i++) {
        a->file[i].empty = empty[i];
        if (!empty[i]) {
            if (k >= a->subs) {
                return 0;
            }
            a->file[i].size = a->sub_size[k];
            a->file[i].crc = a->sub_crc[k++];
        }
    }
    return !r->bad;
}

/* ---- unpacking ---- */

typedef struct {
    FILE* f;
    uint64_t left;
    uint8_t* buf;
    size_t pos, len;
} INPUT;

static int fill(INPUT* in) {
    if (in->pos == in->len && in->left > 0) {
        size_t n = in->left < OUT_SIZE ? (size_t)in->left : OUT_SIZE;
        if (fread(in->buf, 1, n, in->f) != n) {
            return 0;
        }
        in->left -= n;
        in->pos = 0;
        in->len = n;
    }
    return in->pos < in->len;
}

static int in_byte(INPUT* in) {
    return fill(in) ? in->buf[in->pos++] : -1;
}

typedef int (*SINK)(void* arg, const uint8_t* p, size_t n);

/* what the decoder put in its window since from, given to the sink; the window starts again when it is full */
static int drain(CLzmaDec* d, SizeT* from, SINK sink, void* arg) {
    int ok = d->dicPos == *from || sink(arg, d->dic + *from, d->dicPos - *from);
    if (d->dicPos == d->dicBufSize) {
        d->dicPos = 0;
    }
    *from = d->dicPos;
    return ok;
}

/* up to n bytes made from a run of LZMA data (packed: the bytes it takes, or no limit) */
static int lzma_run(CLzmaDec* d, INPUT* in, uint64_t n, uint64_t packed, SINK sink, void* arg) {
    SizeT from = d->dicPos;
    while (n > 0) {
        SizeT room = d->dicBufSize - d->dicPos, take = n < room ? (SizeT)n : room, before = d->dicPos, src;
        ELzmaStatus status;
        fill(in);
        src = in->len - in->pos;
        if (src > packed) {
            src = (SizeT)packed;
        }
        if (LzmaDec_DecodeToDic(d, before + take, in->buf + in->pos, &src, LZMA_FINISH_ANY, &status) != SZ_OK) {
            return 0;
        }
        in->pos += src;
        packed -= src;
        n -= d->dicPos - before;
        if (src == 0 && d->dicPos == before) {
            return 0;
        }
        if (d->dicPos == d->dicBufSize && !drain(d, &from, sink, arg)) {
            return 0;
        }
    }
    if (packed != 0 && packed < 0x10000) {      /* an LZMA2 chunk's last bytes, which make nothing */
        while (packed-- > 0) {
            if (in_byte(in) < 0) {
                return 0;
            }
        }
    }
    return drain(d, &from, sink, arg);
}

void LzmaDec_InitDicAndState(CLzmaDec* p, BoolInt init_dic, BoolInt init_state);

static int lzma2(CLzmaDec* d, INPUT* in, uint64_t size, SINK sink, void* arg) {
    while (size > 0) {
        int c = in_byte(in);
        uint32_t n, packed;
        if (c <= 0) {
            return 0;
        }
        n = (uint32_t)in_byte(in) << 8;
        n |= (uint32_t)in_byte(in);
        if (c < 0x80) {                         /* a stored chunk: 1 with a new window, 2 without */
            n += 1;
            if (c > 2 || n > size) {
                return 0;
            }
            LzmaDec_InitDicAndState(d, c == 1, 0);
            size -= n;
            while (n > 0) {
                SizeT from = d->dicPos, k = d->dicBufSize - d->dicPos;
                if (!fill(in)) {
                    return 0;
                }
                k = k < n ? k : n;
                k = k < in->len - in->pos ? k : in->len - in->pos;
                memcpy(d->dic + d->dicPos, in->buf + in->pos, k);
                in->pos += k;
                d->dicPos += k;
                if (d->checkDicSize == 0 && d->prop.dicSize - d->processedPos <= k) {
                    d->checkDicSize = d->prop.dicSize;
                }
                d->processedPos += (UInt32)k;
                n -= (uint32_t)k;
                if (!drain(d, &from, sink, arg)) {
                    return 0;
                }
            }
            continue;
        }
        n = (n | (uint32_t)(c & 0x1F) << 16) + 1;
        packed = (uint32_t)in_byte(in) << 8;
        packed = (packed | (uint32_t)in_byte(in)) + 1;
        if (c >= 0xC0) {                        /* new lc, lp and pb */
            int p = in_byte(in);
            if (p < 0 || p >= 9 * 5 * 5) {
                return 0;
            }
            d->prop.lc = (Byte)(p % 9);
            d->prop.pb = (Byte)(p / 45);
            d->prop.lp = (Byte)(p / 9 % 5);
        }
        LzmaDec_InitDicAndState(d, c >= 0xE0, c >= 0xA0);
        if (n > size || !lzma_run(d, in, n, packed, sink, arg)) {
            return 0;
        }
        size -= n;
    }
    return 1;
}

static int unpack(FILE* f, const FOLDER* q, SINK sink, void* arg) {
    INPUT in = { f, q->pack_size, NULL, 0, 0 };
    CLzmaDec d;
    uint8_t props[5];
    int ok = 0;
    if (fseek(f, (long)q->pack_at, SEEK_SET) != 0 || (in.buf = malloc(OUT_SIZE)) == NULL) {
        return 0;
    }
    if (q->method == 0) {
        uint64_t left = q->size;
        for (ok = 1; ok && left > 0 && fill(&in);) {
            size_t n = in.len - in.pos;
            n = n < left ? n : (size_t)left;
            ok = sink(arg, in.buf + in.pos, n);
            in.pos += n;
            left -= n;
        }
        ok = ok && left == 0;
    } else {
        LzmaDec_CONSTRUCT(&d);
        memcpy(props, q->props, 5);
        if (q->method == 2) {
            uint32_t k = q->props[0], dict = k >= 40 ? 0xFFFFFFFFu : (2u | (k & 1)) << (k / 2 + 11);
            props[0] = 4;           /* any lc, lp and pb whose sum is 4: a chunk sets them */
            memcpy(props + 1, &dict, 4);
        }
        if (LzmaDec_Allocate(&d, props, LZMA_PROPS_SIZE, &heap) == SZ_OK) {
            LzmaDec_Init(&d);
            ok = q->method == 1 ? lzma_run(&d, &in, q->size, ~(uint64_t)0, sink, arg)
                                : lzma2(&d, &in, q->size, sink, arg);
            LzmaDec_Free(&d, &heap);
        }
    }
    free(in.buf);
    return ok;
}

/* ---- the files ---- */

typedef struct {
    uint8_t* p;
    uint64_t n;
} MEMORY;

static int to_memory(void* arg, const uint8_t* p, size_t n) {
    MEMORY* m = arg;
    if (n > m->n) {
        return 0;
    }
    memcpy(m->p, p, n);
    m->p += n;
    m->n -= n;
    return 1;
}

typedef struct {
    const ARCHIVE* a;
    uint32_t i;                 /* the file going by */
    uint64_t at;
    uint8_t* to;                /* where the caller wants it, or NULL */
    uint8_t* (*want)(const char* name, uint32_t size);
    uint32_t crc;
    int bad;
} TAKE;

static void next_file(TAKE* t) {
    while (t->i < t->a->files && t->a->file[t->i].empty) {
        t->i++;
    }
    t->at = 0;
    t->crc = 0xFFFFFFFFu;
    t->to = t->i < t->a->files && t->a->file[t->i].size < 0x10000000u
                ? t->want(t->a->file[t->i].name, (uint32_t)t->a->file[t->i].size) : NULL;
}

static int to_files(void* arg, const uint8_t* p, size_t n) {
    TAKE* t = arg;
    while (n > 0) {
        const ENTRY* e;
        size_t k;
        if (t->i >= t->a->files) {
            return 0;
        }
        e = &t->a->file[t->i];
        k = e->size - t->at < n ? (size_t)(e->size - t->at) : n;
        if (t->to != NULL) {
            memcpy(t->to + (size_t)t->at, p, k);
            t->crc = host_crc32(t->crc, p, k);
        }
        t->at += k;
        p += k;
        n -= k;
        if (t->at == e->size) {
            if (t->to != NULL && e->crc != 0 && (t->crc ^ 0xFFFFFFFFu) != e->crc) {
                host_log("%s in the 7z fails its CRC", e->name);
                t->bad = 1;
            }
            t->i++;
            next_file(t);
        }
    }
    return 1;
}

/* a header, unpacked first when it is packed */
static uint8_t* header(FILE* f, ARCHIVE* a, size_t* size) {
    uint8_t head[32], *p = NULL;
    uint64_t at, n;
    if (fseek(f, 0, SEEK_SET) != 0 || fread(head, 1, 32, f) != 32 || memcmp(head, "7z\xBC\xAF\x27\x1C", 6) != 0) {
        return NULL;
    }
    at = 32 + (get32(head + 12) | (uint64_t)get32(head + 16) << 32);
    n = get32(head + 20) | (uint64_t)get32(head + 24) << 32;
    if (n == 0 || n > 0x1000000 || at > 0x7FFFFFFF || (p = malloc((size_t)n)) == NULL || fseek(f, (long)at, SEEK_SET) != 0 ||
        fread(p, 1, (size_t)n, f) != n) {
        free(p);
        return NULL;
    }
    while (p != NULL && p[0] == 0x17) {
        READER r = { p + 1, p + n, 0 };
        MEMORY m;
        uint8_t* out = NULL;
        memset(a, 0, sizeof *a);
        if (streams(&r, a) && a->folders == 1 && a->folder[0].size > 0 && a->folder[0].size < 0x1000000 &&
            (out = malloc((size_t)a->folder[0].size)) != NULL) {
            m.p = out;
            m.n = n = a->folder[0].size;
            if (!unpack(f, &a->folder[0], to_memory, &m) || m.n != 0) {
                free(out);
                out = NULL;
            }
        }
        free(p);
        p = out;
    }
    *size = (size_t)n;
    return p;
}

/* each file of the archive unpacked to where want puts it (NULL: passed over); 1 when all went well */
int naomi_7z_read(const char* path, uint8_t* (*want)(const char* name, uint32_t size)) {
    FILE* f = fopen(path, "rb");
    ARCHIVE* a = malloc(sizeof *a);
    uint8_t* h = NULL;
    size_t n = 0;
    int ok = 0;
    if (f != NULL && a != NULL && (h = header(f, a, &n)) != NULL && h[0] == 1) {
        READER r = { h + 1, h + n, 0 };
        uint32_t id = (uint32_t)number(&r), i;
        memset(a, 0, sizeof *a);
        if (id == 4 && streams(&r, a) && number(&r) == 5 && files(&r, a)) {
            TAKE t = { a, 0, 0, NULL, want, 0, 0 };
            next_file(&t);
            for (ok = 1, i = 0; ok && i < a->folders; i++) {
                ok = unpack(f, &a->folder[i], to_files, &t);
            }
            ok = ok && !t.bad;
        }
    }
    free(h);
    free(a);
    if (f != NULL) {
        fclose(f);
    }
    return ok;
}
