/*
 * naomi_5881.c  The cartridge's security chip, the 315-5881: a stream read through it at an address under a sub-key
 *
 * A stream cipher in counter mode around two Feistel networks of four rounds, whose plain text is a row of blocks,
 * each stored or compressed line by line with fixed prefix codes. After MAME's src/mame/sega/315-5881_crypt.cpp
 * (BSD-3-Clause; copyright-holders: Andreas Naive, Olivier Galibert, David Haywood; see NOTICE.md), whose s-boxes,
 * key schedules and trees these are.
 */

#include <string.h>

#include "naomi_host.h"

/* 64 two-bit answers, the bit of the half each of the six input bits takes (-1: the key's alone), and where the
   answer's two bits go */
typedef struct {
    char out[65];
    int8_t in[6];
    uint8_t to[2];
} SBOX;

static const SBOX fn1_boxes[4][4] = {
    {
        { "0322131232121231322021300323212023112211102330211111303210120313",
          { 3, 4, 5, 7, -1, -1 }, { 0, 4 } },
        { "2220330122323022110332020101231101331331232000220313032203031102",
          { 0, 1, 2, 5, 6, 7 }, { 1, 6 } },
        { "0130311112313023320211211310020113100323203300001233203210002233",
          { 0, 2, 5, 6, 7, -1 }, { 2, 3 } },
        { "3212123203223133023033211120220113300303021321000112010001332033",
          { 1, 2, 3, 4, 6, 7 }, { 5, 7 } },
    },
    {
        { "3312002221213113300303321132321323013201213122333122031221303013",
          { 0, 1, 3, 4, 5, 7 }, { 0, 4 } },
        { "2010032033121302020002313112303030200221023313101330013102032101",
          { 0, 1, 3, 4, 6, -1 }, { 1, 5 } },
        { "2223110133112220032330212230130032032010012233022131111203100232",
          { 1, 2, 5, 6, 7, 6 }, { 2, 7 } },
        { "0133313310202003121312322013033300021123223112020213113311302300",
          { 2, 3, 4, 5, 6, 7 }, { 3, 6 } },
    },
    {
        { "0010100320030102030020322132211200030110021031222031301221110231",
          { 1, 2, 3, 4, 5, 7 }, { 0, 5 } },
        { "1210311200232313203223111103200110013123002330100230120133312021",
          { 0, 2, 4, 5, 6, 7 }, { 1, 6 } },
        { "0302120011003110030023323120023033333333333333333333333333333333",
          { 0, 2, 4, 6, 7, -1 }, { 2, 3 } },
        { "0010010233033230222032031003300022102032003133002112101103120203",
          { 0, 1, 2, 3, 6, -1 }, { 4, 7 } },
    },
    {
        { "0333332001202222110221323201232132231010020121231211221013232031",
          { 0, 1, 3, 4, 5, 6 }, { 0, 5 } },
        { "0300203111222131221322330310320130201021331220233230113302130223",
          { 0, 1, 2, 3, 5, 7 }, { 1, 7 } },
        { "0123333120232101221203201101313131001000012211331233323022133020",
          { 2, 3, 4, 5, 6, 7 }, { 2, 3 } },
        { "0211320310103211220310122233000012102122232301300130011010000201",
          { 0, 1, 2, 4, 6, 7 }, { 4, 6 } },
    },
};

static const SBOX fn2_boxes[4][4] = {
    {
        { "3301010003001312033321011122232221331311001202211231213122013022",
          { 1, 3, 4, 5, 6, 7 }, { 0, 7 } },
        { "0130112320032131330010030332320132322131110332211202011010112030",
          { 0, 3, 5, 6, 5, 0 }, { 1, 2 } },
        { "0221012120123301311212133233210101020113203211132302302213011222",
          { 0, 2, 3, 4, 7, -1 }, { 3, 4 } },
        { "2313201200333331202123020103021023013032312031120300202122321231",
          { 1, 2, 5, 6, -1, -1 }, { 5, 6 } },
    },
    {
        { "2313103332332003230311231122010021012012031123120201301022303230",
          { 0, 1, 4, 5, 6, 7 }, { 0, 7 } },
        { "0220220323213233110030211332320112301030310212032312203230012333",
          { 0, 2, 3, 6, 7, -1 }, { 1, 5 } },
        { "1030012100100023220201302013230112221303011032332003121332102123",
          { 2, 3, 4, 6, 7, 2 }, { 2, 3 } },
        { "2313112331101023210022010222021031231302101001223231321120213310",
          { 1, 2, 3, 4, 5, 6 }, { 4, 6 } },
    },
    {
        { "0301300210132220333022030023032133030233111022113031202000321100",
          { 1, 4, 5, 6, 7, 5 }, { 0, 5 } },
        { "0301303132223032212203220021132323312012210000231203131232103002",
          { 0, 2, 3, 4, 6, 7 }, { 1, 7 } },
        { "2203031011232310003220231320331333333333333333333333333333333333",
          { 1, 2, 4, 7, 2, -1 }, { 2, 4 } },
        { "0231311001302133202112330002023033332332301023320131012330203033",
          { 0, 1, 2, 3, 5, 7 }, { 3, 6 } },
    },
    {
        { "0110010233012302103320300210101303312030132033130233211221212011",
          { 0, 1, 2, 4, 7, -1 }, { 0, 5 } },
        { "2002302331112110021003100330101202020123211033333310300203202201",
          { 0, 1, 3, 5, 6, -1 }, { 1, 3 } },
        { "0112131100311120320112333030020332003231230320122202012231221111",
          { 0, 2, 3, 4, 5, 7 }, { 2, 7 } },
        { "0120330321330311323230003022322322312312030231003212121310233132",
          { 2, 3, 4, 5, 6, 7 }, { 4, 6 } },
    },
};

static const uint8_t fn1_game_key[38][2] = {
    { 1, 29 }, { 1, 71 }, { 2, 4 }, { 2, 54 }, { 3, 8 }, { 4, 56 }, { 4, 73 }, { 5, 11 }, { 6, 51 },
    { 7, 92 }, { 8, 89 }, { 9, 9 }, { 9, 39 }, { 9, 58 }, { 10, 90 }, { 11, 6 }, { 12, 64 }, { 13, 49 },
    { 14, 44 }, { 15, 40 }, { 16, 69 }, { 17, 15 }, { 18, 23 }, { 18, 43 }, { 19, 82 }, { 20, 81 },
    { 21, 32 }, { 22, 5 }, { 23, 66 }, { 24, 13 }, { 24, 45 }, { 25, 12 }, { 25, 35 }, { 26, 61 }, { 27, 10 },
    { 27, 59 }, { 28, 25 }, { 29, 86 },
};

static const uint8_t fn2_game_key[32][2] = {
    { 0, 0 }, { 1, 3 }, { 2, 11 }, { 3, 20 }, { 4, 22 }, { 5, 23 }, { 6, 29 }, { 7, 38 }, { 8, 39 },
    { 9, 55 }, { 9, 86 }, { 9, 87 }, { 10, 50 }, { 11, 57 }, { 12, 59 }, { 13, 61 }, { 14, 63 }, { 15, 67 },
    { 16, 72 }, { 17, 83 }, { 18, 88 }, { 19, 94 }, { 20, 35 }, { 21, 17 }, { 22, 6 }, { 23, 85 }, { 24, 16 },
    { 25, 25 }, { 26, 92 }, { 27, 47 }, { 28, 28 }, { 29, 90 },
};

static const uint8_t fn1_sequence_key[20][2] = {
    { 0, 52 }, { 1, 34 }, { 2, 17 }, { 3, 36 }, { 4, 84 }, { 4, 88 }, { 5, 57 }, { 6, 48 }, { 6, 68 },
    { 7, 76 }, { 8, 83 }, { 9, 30 }, { 10, 22 }, { 10, 41 }, { 11, 38 }, { 12, 55 }, { 13, 74 }, { 14, 19 },
    { 14, 80 }, { 15, 26 },
};

static const uint8_t fn2_sequence_key[16] = { 77, 34, 8, 42, 36, 27, 69, 66, 13, 9, 79, 31, 49, 7, 24, 64 };

static const uint8_t fn2_middle_result[16] = { 1, 10, 44, 68, 74, 78, 81, 95, 2, 4, 30, 40, 41, 51, 53, 58 };

static const uint8_t trees[9][2][32] = {
    {
        { 0x01, 0x10, 0x0f, 0x05, 0xc4, 0x13, 0x87, 0x0a, 0xcc, 0x81, 0xce, 0x0c, 0x86, 0x0e, 0x84, 0xc2,
          0x11, 0xc1, 0xc3, 0xcf, 0x15, 0xc8, 0xcd, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
        { 0xc7, 0x02, 0x03, 0x04, 0x80, 0x06, 0x07, 0x08, 0x09, 0xc9, 0x0b, 0x0d, 0x82, 0x83, 0x85, 0xc0,
          0x12, 0xc6, 0xc5, 0x14, 0x16, 0xca, 0xcb, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
    },
    {
        { 0x02, 0x80, 0x05, 0x04, 0x81, 0x10, 0x15, 0x82, 0x09, 0x83, 0x0b, 0x0c, 0x0d, 0xdc, 0x0f, 0xde,
          0x1c, 0xcf, 0xc5, 0xdd, 0x86, 0x16, 0x87, 0x18, 0x19, 0x1a, 0xda, 0xca, 0xc9, 0x1e, 0xce, 0xff },
        { 0x01, 0x17, 0x03, 0x0a, 0x08, 0x06, 0x07, 0xc2, 0xd9, 0xc4, 0xd8, 0xc8, 0x0e, 0x84, 0xcb, 0x85,
          0x11, 0x12, 0x13, 0x14, 0xcd, 0x1b, 0xdb, 0xc7, 0xc0, 0xc1, 0x1d, 0xdf, 0xc3, 0xc6, 0xcc, 0xff },
    },
    {
        { 0xc6, 0x80, 0x03, 0x0b, 0x05, 0x07, 0x82, 0x08, 0x15, 0xdc, 0xdd, 0x0c, 0xd9, 0xc2, 0x14, 0x10,
          0x85, 0x86, 0x18, 0x16, 0xc5, 0xc4, 0xc8, 0xc9, 0xc0, 0xcc, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
        { 0x01, 0x02, 0x12, 0x04, 0x81, 0x06, 0x83, 0xc3, 0x09, 0x0a, 0x84, 0x11, 0x0d, 0x0e, 0x0f, 0x19,
          0xca, 0xc1, 0x13, 0xd8, 0xda, 0xdb, 0x17, 0xde, 0xcd, 0xcb, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
    },
    {
        { 0x01, 0x80, 0x0d, 0x04, 0x05, 0x15, 0x83, 0x08, 0xd9, 0x10, 0x0b, 0x0c, 0x84, 0x0e, 0xc0, 0x14,
          0x12, 0xcb, 0x13, 0xca, 0xc8, 0xc2, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
        { 0xc5, 0x02, 0x03, 0x07, 0x81, 0x06, 0x82, 0xcc, 0x09, 0x0a, 0xc9, 0x11, 0xc4, 0x0f, 0x85, 0xd8,
          0xda, 0xdb, 0xc3, 0xdc, 0xdd, 0xc1, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
    },
    {
        { 0x01, 0x80, 0x06, 0x0c, 0x05, 0x81, 0xd8, 0x84, 0x09, 0xdc, 0x0b, 0x0f, 0x0d, 0x0e, 0x10, 0xdb,
          0x11, 0xca, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
        { 0xc4, 0x02, 0x03, 0x04, 0xcb, 0x0a, 0x07, 0x08, 0xd9, 0x82, 0xc8, 0x83, 0xc0, 0xc1, 0xda, 0xc2,
          0xc9, 0xc3, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
    },
    {
        { 0x01, 0x02, 0x06, 0x0a, 0x83, 0x0b, 0x07, 0x08, 0x09, 0x82, 0xd8, 0x0c, 0xd9, 0xda, 0xff, 0xff,
          0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
        { 0xc3, 0x80, 0x03, 0x04, 0x05, 0x81, 0xca, 0xc8, 0xdb, 0xc9, 0xc0, 0xc1, 0x0d, 0xc2, 0xff, 0xff,
          0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
    },
    {
        { 0x01, 0x02, 0x03, 0x04, 0x81, 0x07, 0x08, 0xd8, 0xda, 0xd9, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
          0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
        { 0xc2, 0x80, 0x05, 0xc9, 0xc8, 0x06, 0x82, 0xc0, 0x09, 0xc1, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
          0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
    },
    {
        { 0x01, 0x80, 0x04, 0xc8, 0xc0, 0xd9, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
          0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
        { 0xc1, 0x02, 0x03, 0x81, 0x05, 0xd8, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
          0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
    },
    {
        { 0x01, 0xd8, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
          0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
        { 0xc0, 0x80, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
          0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff },
    },
};

typedef struct {
    const uint8_t* rom;
    uint32_t rom_size, at;      /* bytes; the next word's */
    uint32_t fn1[4], fn2[4];    /* the rounds' sub-keys, but for fn2's part from the first network */
    uint32_t held;              /* the cipher's last word, whose top 14 bits are the next plain word's */
    int compressed, left, done;
    uint32_t lines, line, width, pos;
    int bit, bit2, bitpos;
    uint32_t word;
    uint8_t buf[2][512];
    int cur;
} STREAM;

/* bit 15 - k of the answer is x's bit order[k] */
static uint32_t swap16(uint32_t x, const uint8_t order[16]) {
    uint32_t r = 0;
    int k;
    for (k = 0; k < 16; k++) {
        r = r << 1 | (x >> order[k] & 1);
    }
    return r;
}

static uint8_t box_table[2][4][4][256][64];     /* network, round, box, half and key: made at the first use */
static int tables_made;

static void make_tables(void) {
    int n, r, b, h, k, i;
    for (n = 0; n < 2; n++) {
        for (r = 0; r < 4; r++) {
            for (b = 0; b < 4; b++) {
                const SBOX* s = n ? &fn2_boxes[r][b] : &fn1_boxes[r][b];
                for (h = 0; h < 256; h++) {
                    int x = 0;
                    for (i = 0; i < 6; i++) {
                        if (s->in[i] >= 0) {
                            x |= (h >> s->in[i] & 1) << i;
                        }
                    }
                    for (k = 0; k < 64; k++) {
                        int v = s->out[x ^ k] - '0';
                        box_table[n][r][b][h][k] = (uint8_t)((v & 1) << s->to[0] | (v >> 1 & 1) << s->to[1]);
                    }
                }
            }
        }
    }
    tables_made = 1;
}

static uint32_t feistel(int n, int r, uint32_t half, uint32_t key) {
    return box_table[n][r][0][half][key & 63] | box_table[n][r][1][half][key >> 6 & 63] |
           box_table[n][r][2][half][key >> 12 & 63] | box_table[n][r][3][half][key >> 18 & 63];
}

static uint32_t network(int n, const uint32_t key[4], uint32_t x) {
    uint32_t b = x >> 8, a = x & 0xFF;
    a ^= feistel(n, 0, b, key[0]);
    b ^= feistel(n, 1, a, key[1]);
    a ^= feistel(n, 2, b, key[2]);
    b ^= feistel(n, 3, a, key[3]);
    return b << 8 | a;
}

static void schedule(uint32_t key[4], uint32_t bit, uint32_t pos) {
    key[pos / 24] ^= (bit & 1) << pos % 24;
}

static uint32_t cipher_word(STREAM* s) {
    static const uint8_t counter[16] = { 5, 12, 14, 13, 9, 3, 6, 4, 8, 1, 15, 11, 0, 7, 10, 2 };
    static const uint8_t data[16] = { 14, 3, 8, 12, 13, 7, 15, 4, 6, 2, 9, 5, 11, 0, 1, 10 };
    static const uint8_t answer[16] = { 15, 7, 6, 14, 13, 12, 5, 4, 3, 2, 11, 10, 9, 1, 0, 8 };
    uint32_t key[4], middle, enc = 0;
    int i;
    if (s->at + 2 <= s->rom_size) {
        enc = (uint32_t)s->rom[s->at] << 8 | s->rom[s->at + 1];
    }
    middle = network(0, s->fn1, swap16(s->at >> 1 & 0xFFFF, counter));
    memcpy(key, s->fn2, sizeof key);
    for (i = 0; i < 16; i++) {
        schedule(key, middle >> i, fn2_middle_result[i]);
    }
    s->at += 2;
    return swap16(network(1, key, swap16(enc, data)), answer);
}

/* the plain text's words are two bits behind the cipher's */
static uint32_t plain_word(STREAM* s) {
    uint32_t w = cipher_word(s), r = (w & 3) | (s->held & 0xFFFC);
    s->held = w;
    return r;
}

/* a block's head: compressed or not, the lines' width and their number */
static void block(STREAM* s) {
    uint32_t head;
    if (s->bit2 < 14) {
        head = (s->word & 3) << 16;
    } else {
        s->held = 0;
        head = plain_word(s) << 16;
    }
    head |= plain_word(s);
    s->compressed = (head & 0x20000) != 0;
    s->lines = (head & 0xFF) + 1;
    s->width = (head >> 8 & 0x1FF) + 1;
    s->line = 0;
    s->done = 0;
    s->left = (int)(s->lines * s->width);
    if (s->compressed) {
        s->pos = s->width;
        s->bit = 7;
        s->bit2 = 15;
    }
}

static uint32_t next_bit(STREAM* s) {
    uint32_t r;
    if (s->bit2 == 15) {
        s->bit2 = 0;
        s->word = plain_word(s);
        s->bitpos = 0;
    } else {
        s->bit2++;
    }
    r = s->word >> (s->bit + (s->bitpos & 1 ? 0 : 8)) & 1;
    if (--s->bit < 0) {
        s->bit = 7;
        s->bitpos++;
    }
    return r;
}

/* a line: runs of a byte, or of the line before it, moved by -1, 0 or 1. Its start, its body and its last seven
   bytes each have their own code */
static void fill_line(STREAM* s) {
    const uint8_t* prev = s->buf[s->cur];
    uint8_t* out = s->buf[s->cur ^= 1];
    uint32_t n = s->width, i = 0;
    s->pos = 0;
    while (i < n) {
        const uint8_t(*tree)[32] = trees[i == 0 ? 0 : i + 7 < n ? 1 : (i & 7) + 1];
        uint32_t node = 0, count, k;
        while (!(node & 0x80)) {
            node = tree[next_bit(s)][node];
        }
        if (node == 0xFF) {
            continue;
        }
        count = (node & 7) + 1;
        if (node & 0x40) {
            static const int8_t move[4] = { 0, 1, 0, -1 };
            for (k = 0; k < count && i < n; k++, i++) {
                out[i ^ 1] = prev[((i + n + (uint32_t)move[node >> 3 & 3]) % n) ^ 1];
            }
        } else {
            uint32_t v = 0;
            for (k = 0; k < 8; k++) {
                v = v << 1 | next_bit(s);
            }
            for (k = 0; k < count && i < n; k++, i++) {
                out[i ^ 1] = (uint8_t)v;
            }
        }
    }
    if (++s->line == s->lines) {
        s->done = 1;
    }
}

void naomi_5881_read(const uint8_t* rom, uint32_t rom_size, uint32_t at, uint32_t game_key, uint32_t sequence_key,
                     uint8_t* out, uint32_t n) {
    static STREAM s;
    uint32_t i;
    if (!tables_made) {
        make_tables();
    }
    memset(&s, 0, sizeof s);
    s.rom = rom;
    s.rom_size = rom_size;
    s.at = at;
    s.bit = 7;
    s.bit2 = 15;
    for (i = 0; i < sizeof fn1_game_key / 2; i++) {
        schedule(s.fn1, game_key >> fn1_game_key[i][0], fn1_game_key[i][1]);
    }
    for (i = 0; i < sizeof fn2_game_key / 2; i++) {
        schedule(s.fn2, game_key >> fn2_game_key[i][0], fn2_game_key[i][1]);
    }
    for (i = 0; i < sizeof fn1_sequence_key / 2; i++) {
        schedule(s.fn1, sequence_key >> fn1_sequence_key[i][0], fn1_sequence_key[i][1]);
    }
    for (i = 0; i < 16; i++) {
        schedule(s.fn2, sequence_key >> i, fn2_sequence_key[i]);
    }
    block(&s);
    for (i = 0; i + 2 <= n; i += 2) {
        if (s.compressed) {
            if (s.pos == s.width) {
                if (s.done) {
                    block(&s);
                }
                if (s.compressed) {
                    fill_line(&s);
                }
            }
        }
        if (s.compressed) {
            out[i] = s.buf[s.cur][s.pos + 1];
            out[i + 1] = s.buf[s.cur][s.pos];
            s.pos += 2;
        } else {
            uint32_t v = plain_word(&s);
            out[i] = (uint8_t)(v >> 8);
            out[i + 1] = (uint8_t)v;
            s.left -= 2;
            if (s.left <= 0) {
                block(&s);
            }
        }
    }
}
