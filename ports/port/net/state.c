/*
 * state.c  The game's state at a frame's end, saved and put back for rollback
 *
 * It is three things: the variables the next frames read (the game's, by a list, and those of the port's layers under it),
 * the used part of each waiting coroutine's stack, and a journal. Files and textures are loaded seldom and are big, so
 * they aren't copied at each save: what a load goes over is kept in the journal as it happens, and put back on the way to
 * an older state. Nor are the pages of the game's variables that nothing has written to for a while (state_pages.c).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef __ARM_NEON
#include <arm_neon.h>
#endif

#include "naomi_host.h"
#include "nl_late.h"
#include "nl_port.h"
#include "rd.h"
#include "rd_list.h"
#include "state.h"
#include "state_pages.h"

#define MAX_PIECES 4096
#define MAX_PARTS (MAX_PIECES + PAGES_MOST)
#define NEAR_ 128
#define MAX_STACKS 20
#define KEPT 64                 /* the states a load may go back over */
#define STACK_ROOM 0x10000

typedef struct {
    char* at;
    size_t n;
    const char* name;
    int slot;                   /* a slot's cloth, or -1 */
    uint64_t stages;            /* the stages it is kept in, a bit each; 0: always */
} PIECE;

struct STATE {
    PAGES pages;
    int nstacks;
    struct {
        coro* co;
        void* sp;
        size_t n;
    } stack[MAX_STACKS];
    size_t stacks;              /* their bytes, after the variables */
    size_t bytes;               /* all it holds */
    unsigned cloth;             /* the slots whose cloth it holds, a bit each */
    uint64_t stages;            /* and the stages whose variables: the two loaded */
    int kept;                   /* it holds one */
    unsigned frame;             /* naomi_frames(): the frame before the one about to run */
    char data[];
};

typedef struct ENTRY {
    struct ENTRY* before;
    unsigned frame;             /* the one it was made in. A frame run again makes its own anew */
    char* at;                   /* main RAM, or NULL */
    size_t n;
    int file;                   /* a file went there, not a change to a model */
    int tex_no;
    NL_TEX tex;
    const int32_t* list;    /* not NULL: bytes has VERTEXes of the model at at, those that this list names */
    char bytes[];
} ENTRY;

typedef struct {
    int32_t ofs;
    float place[3];
} VERTEX;

int state_again, state_loaded, state_over_loads;
static PIECE piece[MAX_PIECES];
static int npieces;
/* the pieces, cut where a page that may be left out begins or ends */
static struct {
    char* at;
    size_t n;
    const PIECE* piece;
    int page;                   /* or -1 */
} part[MAX_PARTS];
static int nparts;
static size_t total;
static ENTRY* last;
static size_t journal, journal_most;
static int sure;

/* the files loaded but not made ready: the game turns their offsets into addresses where they lie, once */
#define FILE_MAX_ 16
#define PASSING 0x0DE00000u     /* from here on files only pass through */
static struct {
    struct {
        void* at;
        size_t n;
    } file[FILE_MAX_];
    int n;
} fresh;

static uint64_t add_stages;     /* the next pieces' */

static void add(void* p, size_t n, const char* name) {
    size_t from = (size_t)((char*)p - state_sway_at), size = (size_t)state_sway_size;
    int slot = from < size * (size_t)state_sway_slots ? (int)(from / size) : -1;
    /* cut where a slot's cloth begins or ends */
    size_t cut = slot >= 0 ? size - from % size : (char*)p < state_sway_at ? (size_t)(state_sway_at - (char*)p) : n;
    if (cut < n) {
        add(p, cut, name);
        add((char*)p + cut, n - cut, name);
        return;
    }
    if (npieces == MAX_PIECES) {
        host_log("state: too many pieces");
        exit(2);
    }
    /* a few bytes more cost less than a piece more */
    if (npieces != 0 && piece[npieces - 1].slot == slot && piece[npieces - 1].stages == add_stages &&
        (char*)p >= piece[npieces - 1].at + piece[npieces - 1].n &&
        (size_t)((char*)p - piece[npieces - 1].at) <= piece[npieces - 1].n + NEAR_) {
        PIECE* q = &piece[npieces - 1];
        total += (size_t)((char*)p + n - q->at) - q->n;
        q->n = (size_t)((char*)p + n - q->at);
        return;
    }
    piece[npieces].at = p, piece[npieces].n = n, piece[npieces].name = name, piece[npieces].slot = slot;
    piece[npieces].stages = add_stages;
    npieces++;
    total += n;
}

/* a list's lines: an address, a length, both hexadecimal, and a name */
static int read_list(const char* path) {
    FILE* f = fopen(path, "r");
    char line[256], name[128];
    unsigned long at, n;
    if (f == NULL) {
        host_log("state: no list %s", path);
        return 0;
    }
    while (fgets(line, sizeof line, f) != NULL) {
        if (line[0] != '#' && sscanf(line, "%lx %lx %127s", &at, &n, name) == 3) {
            add((void*)(uintptr_t)at, n, strdup(name));
        }
    }
    fclose(f);
    return 1;
}

int state_on(void) {
    return npieces != 0;
}

/* the game's variables from at to end, but for what state_out.tsv leaves out */
static void add_game(char* at, char* end, const char* name) {
    const STATE_OUT* o;
    for (o = state_out; o->n != 0; o++) {
        if (o->at < at || o->at >= end) {
            continue;
        }
        if (o->at > at) {
            add(at, (size_t)(o->at - at), name);
        }
        if (o->stages != 0) {
            add_stages = o->stages;
            add(o->at, o->n, o->name);
            add_stages = 0;
        }
        at = o->at + o->n;
    }
    if (at < end) {
        add(at, (size_t)(end - at), name);
    }
}

/* the whole pages of the game's data or bss in a piece may be left out: the port's own data has other threads */
static void add_pages(const PIECE* p, char* lo, char* hi) {
    char *from, *to;
    lo = (char*)(((uintptr_t)lo + PAGE_SIZE_ - 1) / PAGE_SIZE_ * PAGE_SIZE_);
    hi = (char*)((uintptr_t)hi / PAGE_SIZE_ * PAGE_SIZE_);
    from = p->at > lo ? p->at : lo;
    to = p->at + p->n < hi ? p->at + p->n : hi;
    if (from < to) {
        pages_add(from, (size_t)(to - from));
    }
}

static void cut(void) {
    const HOST_SPAN* s = &arc_program.span;
    int i;
    pages_begin(s->data < s->bss ? s->data : s->bss, s->data < s->bss ? s->bss_end : s->data_end);
    for (i = 0; i < npieces; i++) {
        add_pages(&piece[i], s->data, s->data_end);
        add_pages(&piece[i], s->bss, s->bss_end);
    }
    nparts = 0;
    for (i = 0; i < npieces; i++) {
        char *at = piece[i].at, *end = at + piece[i].n;
        while (at < end) {
            int page = pages_find(at);
            char* to = at;
            while (to < end && pages_find(to) == page) {
                to = (char*)(((uintptr_t)to / PAGE_SIZE_ + 1) * PAGE_SIZE_);
            }
            to = to < end ? to : end;
            if (nparts == MAX_PARTS) {
                host_log("state: too many parts");
                exit(2);
            }
            part[nparts].at = at, part[nparts].n = (size_t)(to - at), part[nparts].piece = &piece[i], part[nparts].page = page;
            nparts++;
            at = to;
        }
    }
}

int state_init(void) {
    const char* list = getenv("DOA2_STATE_LIST");
    npieces = 0, total = 0;
    if (list != NULL) {
        if (!read_list(list)) {
            return 0;
        }
    } else {
        const HOST_SPAN* s = &arc_program.span;
        const char* e = getenv("DOA2_STATE_ALL");
        if (e != NULL && atoi(e) != 0) {
            add(s->data, (size_t)(s->data_end - s->data), "game data");
            add(s->bss, (size_t)(s->bss_end - s->bss), "game bss");
        } else {
            add_game(s->data, s->data_end, "game data");
            add_game(s->bss, s->bss_end, "game bss");
        }
    }
    board_state(add);
    task_host_state(add);
    nl_sys_state(add);
    nl_tex_state(add);
    nla_state(add);
    snd_state(add);
    nl_obj_state(add);
    nl_vertices_state(add);
    nl_ta_keep(add);
    add(rd_frame->background, sizeof rd_frame->background, "background");
    add(&rd_fog, sizeof rd_fog, "fog");
    add(&rd_shadow, sizeof rd_shadow, "shadow");
    add(rd_palette, sizeof rd_palette, "palette");
    add(&fresh, sizeof fresh, "files");
    cut();
    host_detail("state: %d pieces, %u bytes", npieces, (unsigned)total);
    return 1;
}

static int holds(const STATE* s, const PIECE* p) {
    return (p->slot < 0 || s->cloth >> p->slot & 1) && (p->stages == 0 || p->stages & s->stages);
}

/* the next part that s has, those side by side taken as one, from the ith on: its first byte, or NULL */
static char* next_part(const STATE* s, int* i, size_t* n) {
    char* at = NULL;
    for (*n = 0; *i < nparts; ++*i) {
        int has = holds(s, part[*i].piece) && pages_held(&s->pages, part[*i].page);
        if (at != NULL && (!has || part[*i].at != at + *n)) {
            break;
        }
        if (has) {
            at = at != NULL ? at : part[*i].at;
            *n += part[*i].n;
        }
    }
    return at;
}

/* most of it isn't in the cache: on the MiSTer's Cortex-A9 fetching the source ahead beats memcpy by 12 to 20 %; the target
   ahead as well costs more than it brings */
static void copy(char* to, const char* from, size_t n) {
#ifdef __ARM_NEON
    for (; n >= 64; to += 64, from += 64, n -= 64) {
        uint8x16_t a, b, c, d;
        __builtin_prefetch(from + 128);
        __builtin_prefetch(from + 160);
        a = vld1q_u8((const uint8_t*)from), b = vld1q_u8((const uint8_t*)from + 16);
        c = vld1q_u8((const uint8_t*)from + 32), d = vld1q_u8((const uint8_t*)from + 48);
        vst1q_u8((uint8_t*)to, a), vst1q_u8((uint8_t*)to + 16, b);
        vst1q_u8((uint8_t*)to + 32, c), vst1q_u8((uint8_t*)to + 48, d);
    }
#endif
    memcpy(to, from, n);
}

static const STATE* loading;

/* a page as it was: the parts of it that the state has */
static void put_page(char* page, const char* was) {
    int i, no = pages_find(page);
    for (i = 0; i < nparts; i++) {
        if (part[i].page == no && holds(loading, part[i].piece)) {
            memcpy(part[i].at, was + (part[i].at - page), part[i].n);
        }
    }
}

static void forget(void) {
    while (last != NULL) {
        ENTRY* e = last;
        last = e->before;
        nl_tex_let_go(&e->tex);
        free(e);
    }
    journal = 0;
}

void state_end(void) {
    forget();
    pages_open();
    npieces = 0;
    sure = 0;
}

void state_sure(int now) {
    sure = now;
    pages_sure(sure);
    if (sure) {
        forget();
    }
}

STATE* state_new(void) {
    STATE* s = calloc(1, sizeof *s + total + MAX_STACKS * STACK_ROOM);
    if (s == NULL) {
        host_log("state: no memory");
        exit(2);
    }
    return s;
}

/* the journal forgets what no state kept goes back to */
static void trim(void) {
    ENTRY** p = &last;
    pages_trim(naomi_frames() - KEPT);
    while (*p != NULL && (*p)->frame + KEPT > naomi_frames()) {
        p = &(*p)->before;
    }
    while (*p != NULL) {
        ENTRY* e = *p;
        *p = e->before;
        journal -= e->n;
        nl_tex_let_go(&e->tex);
        free(e);
    }
}

void state_save(STATE* s) {
    char* to = s->data;
    char* at;
    size_t n;
    coro* co[MAX_STACKS];
    int i;
    s->cloth = 0;
    s->stages = state_stages();
    for (i = 0; i < state_sway_slots; i++) {
        s->cloth |= (unsigned)(!state_no_sway || state_sway_needs(i)) << i;
    }
    pages_save(&s->pages);
    for (i = 0; (at = next_part(s, &i, &n)) != NULL; to += n) {
        copy(to, at, n);
    }
    s->stacks = (size_t)(to - s->data);
    co[0] = board_stack();
    s->nstacks = 1 + task_stacks(co + 1, MAX_STACKS - 1);
    for (i = 0; i < s->nstacks; i++) {
        s->stack[i].co = co[i];
        s->stack[i].n = coro_used(co[i], &s->stack[i].sp);
        if (s->stack[i].n > STACK_ROOM) {
            host_log("state: a stack of %u bytes", (unsigned)s->stack[i].n);
            exit(2);
        }
        memcpy(to, s->stack[i].sp, s->stack[i].n);
        to += s->stack[i].n;
    }
    s->bytes = (size_t)(to - s->data);
    s->stacks = s->bytes - s->stacks;
    s->frame = naomi_frames();
    s->kept = 1;
    trim();
}

static void undo(ENTRY* e) {
    if (e->list != NULL) {
        const VERTEX* v = (const VERTEX*)e->bytes;
        size_t i;
        nl_late_touch(e->at, 1);
        for (i = e->n / sizeof *v; i-- > 0;) {
            memcpy((char*)e->at + v[i].ofs, v[i].place, sizeof v->place);
        }
    } else if (e->at != NULL) {
        nl_late_touch(e->at, e->n);
        memcpy(e->at, e->bytes, e->n);
        if (e->file) {
            nl_groups_loaded(e->at, (uint32_t)e->n);    /* a model there may be another one again */
        }
    } else {
        NL_TEX* t = &nl_tex[e->tex_no];
        nl_tex_let_go(t);
        *t = e->tex;
        nl_tex_back(e->tex_no);
    }
}

/* what was loaded or freed since the state: the game does that only outside a match, where no frame is played on a guess */
static int loads_since(const STATE* s) {
    const ENTRY* e;
    const ENTRY* first = NULL;
    int files = 0, textures = 0;
    for (e = last; e != NULL && e->frame > s->frame; e = e->before) {
        if (e->file || e->at == NULL) {
            files += e->at != NULL;
            textures += e->at == NULL;
            first = e;
        }
    }
    if (first != NULL) {
        host_log("state: not back from frame %u to %u: %d files and %d textures were loaded or freed since, first in frame %u",
                 naomi_frames(), s->frame, files, textures, first->frame);
    }
    return first != NULL;
}

int state_load(const STATE* s) {
    const char* from = s->data;
    char* at;
    size_t n;
    int i;
    if (!s->kept || naomi_frames() - s->frame >= KEPT || (!state_over_loads && loads_since(s))) {
        return 0;
    }
    nl_late_back();
    loading = s;
    if (!pages_load(&s->pages, put_page)) {
        return 0;
    }
    while (last != NULL && last->frame > s->frame) {
        ENTRY* e = last;
        undo(e);
        last = e->before;
        journal -= e->n;
        free(e);
    }
    for (i = 0; (at = next_part(s, &i, &n)) != NULL; from += n) {
        copy(at, from, n);
    }
    rd_palette_old = rd_fog_old = 1;
    state_loaded = 1;
    for (i = 0; i < s->nstacks; i++) {
        coro_set(s->stack[i].co, s->stack[i].sp);
        memcpy(s->stack[i].sp, from, s->stack[i].n);
        from += s->stack[i].n;
    }
    return 1;
}

size_t state_size(const STATE* s) {
    return s->bytes;
}

size_t state_stack_size(const STATE* s) {
    return s->stacks;
}

static ENTRY* entry(size_t n) {
    ENTRY* e = malloc(sizeof *e + n);
    if (e == NULL) {
        host_log("state: no memory for the journal");
        exit(2);
    }
    memset(e, 0, sizeof *e);
    e->before = last;
    e->frame = naomi_frames();
    e->n = n;
    last = e;
    journal += n;
    journal_most = journal > journal_most ? journal : journal_most;
    return e;
}

static void keep_ram(void* at, size_t n);

static void ram(void* at, size_t n, int file) {
    ENTRY* e;
    if (npieces == 0 || sure || n == 0 || (uintptr_t)at < NAOMI_RAM_BASE) {      /* 0 is the boot ROM: no write there */
        return;
    }
    e = entry(n);
    e->at = at;
    e->file = file;
    memcpy(e->bytes, e->at, n);
}

void state_file(void* at, size_t n) {
    uintptr_t a = (uintptr_t)at;
    int i;
    nl_vertices_put();          /* before their model goes */
    a = a - NAOMI_RAM_P2 < NAOMI_RAM_SIZE ? a - NAOMI_RAM_P2 + NAOMI_RAM_BASE : a;
    nl_late_touch_by(at, n, __builtin_return_address(0));
    ram((void*)a, n, 1);
    if (a >= PASSING) {
        return;
    }
    for (i = 0; i < fresh.n && fresh.file[i].at != (void*)a; i++) {
    }
    if (i < FILE_MAX_) {
        fresh.file[i].at = (void*)a;
        fresh.file[i].n = n;
        fresh.n = i == fresh.n ? i + 1 : fresh.n;
    } else {
        host_log("state: more than %d files at once", FILE_MAX_);
    }
}

void state_files(void) {
    int i;
    for (i = 0; i < fresh.n; i++) {
        nl_late_touch(fresh.file[i].at, fresh.file[i].n);
        ram(fresh.file[i].at, fresh.file[i].n, 1);
    }
    fresh.n = 0;
}

/* each of these three waits first until the drawing is past the model (nl_late.h), a state kept or not */
void state_ram(void* at, size_t n) {
    nl_late_touch_by(at, n, __builtin_return_address(0));
    keep_ram(at, n);
}

static void keep_ram(void* at, size_t n) {
    const ENTRY* e;
    for (e = last; e != NULL && e->frame == naomi_frames(); e = e->before) {
        if (e->at == at && e->n >= n && e->list == NULL) {
            return;     /* the frame has it already */
        }
    }
    ram(at, n, 0);
}

/* a model as the game walks it: a head of 6 words, then strips' heads (their first word below 0) and runs of vertices,
   to a 0 */
void state_model(int32_t* obj) {
    enum { HEAD = 6, STRIP = 20, RUN = 2, WHOLE = 8, REF = 2, TRI = 8 };
    int32_t *p = obj + HEAD, n;
    nl_late_touch_by(obj, 1, __builtin_return_address(0));
    if (npieces == 0 || sure) {
        return;
    }
    while (*p != 0) {
        if (*p < 0) {
            p += STRIP;
            continue;
        }
        n = *p & TRI ? p[1] * 3 : p[1];
        for (p += RUN; n > 0; n--) {
            p += *p & 1 ? WHOLE : REF;
        }
    }
    keep_ram(obj, (size_t)((char*)p - (char*)obj));
}

void state_skin(int slot, int32_t* obj) {
    if (state_shines(slot) || state_all_drawn) {
        state_model(obj);
    } else {
        nl_late_touch_by(obj, 1, __builtin_return_address(0));
    }
}

void state_vertices(const int32_t* ofs, uint8_t* model) {
    ENTRY* e;
    VERTEX* v;
    size_t i, n;
    if (*ofs == -1) {
        return;
    }
    nl_late_touch_by(model, 1, __builtin_return_address(0));
    if (npieces == 0 || sure) {
        return;
    }
    for (e = last; e != NULL && e->frame == naomi_frames(); e = e->before) {
        if (e->list == ofs && e->at == (char*)model) {
            return;     /* the frame has them already */
        }
    }
    for (n = 0; ofs[n] != -1; n++) {
    }
    e = entry(n * sizeof *v);
    e->at = (char*)model;
    e->list = ofs;
    v = (VERTEX*)e->bytes;
    for (i = 0; i < n; i++) {
        v[i].ofs = ofs[i];
        memcpy(v[i].place, model + ofs[i], sizeof v->place);
    }
}

/* with no journal the texels just go */
void state_tex(int no) {
    ENTRY* e;
    size_t n = nl_tex[no].used ? (size_t)nl_tex[no].bytes : 0;
    if (npieces == 0 || sure) {
        nl_tex_let_go(&nl_tex[no]);
        return;
    }
    nl_tex_keep(no);
    e = entry(0);
    e->n = n;
    journal += n;
    e->tex_no = no;
    e->tex = nl_tex[no];
    nl_tex[no].tex.texels = nl_tex[no].sent = NULL;
}

size_t state_journal_most(void) {
    return journal_most;
}
