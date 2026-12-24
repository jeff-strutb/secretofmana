/* jpeg.c: a baseline JPEG, as ITU T.81 has it: Huffman codes, 8 bits a dot, one scan. */
#include "video/jpeg.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { BLOCK = 8, DOTS = BLOCK * BLOCK, LONGEST = 16 };

typedef struct Codes {
    int first[LONGEST + 1], count[LONGEST + 1], at[LONGEST + 1];    /* by a code's length */
    const u8 *values;
} Codes;

typedef struct Reader {
    const u8 *at, *end;
    u32 bits;
    int left;                   /* bits at hand */
    u16 steps[4][DOTS];
    Codes codes[2][4];          /* for a block's mean, and for the rest */
    struct { int across, down, steps, mean_codes, other_codes, mean; } part[JPEG_PARTS];
} Reader;

static const u8 zigzag[DOTS] = {
    0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
    35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63
};

/* Behind the end there are zeros. */
static int bit(Reader *r)
{
    if (r->left == 0) {
        r->bits = r->at < r->end ? *r->at++ : 0;
        if (r->bits == 0xFF && r->at < r->end && *r->at == 0)
            r->at++;
        r->left = 8;
    }
    return r->bits >> --r->left & 1;
}

/* A number of so many bits; one that begins with 0 is negative. */
static int number(Reader *r, int bits)
{
    int value = 0;

    for (int i = 0; i < bits; i++)
        value = value << 1 | bit(r);
    return bits > 0 && value < 1 << (bits - 1) ? value - (1 << bits) + 1 : value;
}

static int symbol(Reader *r, const Codes *c)
{
    int code = 0;

    for (int length = 1; length <= LONGEST; length++) {
        code = code << 1 | bit(r);
        if (code - c->first[length] < c->count[length])
            return c->values[c->at[length] + code - c->first[length]];
    }
    return 0;
}

/* The sum of the 64 waves, first along the rows and then down the columns. */
static void put_block(const float waves[DOTS], u8 *to, int across)
{
    static float wave[BLOCK][BLOCK];            /* by dot and wave */
    float rows[DOTS];

    if (wave[0][0] == 0)
        for (int dot = 0; dot < BLOCK; dot++)
            for (int i = 0; i < BLOCK; i++)
                wave[dot][i] = (i == 0 ? 0.35355339f : 0.5f) * cosf((float)((2 * dot + 1) * i) * 3.14159265f / 16);
    for (int y = 0; y < BLOCK; y++)
        for (int x = 0; x < BLOCK; x++) {
            float sum = 0;

            for (int i = 0; i < BLOCK; i++)
                sum += waves[y * BLOCK + i] * wave[x][i];
            rows[y * BLOCK + x] = sum;
        }
    for (int y = 0; y < BLOCK; y++)
        for (int x = 0; x < BLOCK; x++) {
            float sum = 128.5f;

            for (int i = 0; i < BLOCK; i++)
                sum += rows[i * BLOCK + x] * wave[y][i];
            to[y * across + x] = (u8)(sum < 0 ? 0 : sum > 255 ? 255 : sum);
        }
}

static void read_block(Reader *r, int p, u8 *to, int across)
{
    const u16 *steps = r->steps[r->part[p].steps];
    float waves[DOTS] = { 0 };

    r->part[p].mean += number(r, symbol(r, &r->codes[0][r->part[p].mean_codes]) & 15);
    waves[0] = (float)(r->part[p].mean * steps[0]);
    for (int i = 1; i < DOTS; i++) {
        const int what = symbol(r, &r->codes[1][r->part[p].other_codes]), bits = what & 15;

        if (bits == 0 && what >> 4 != 15)
            break;                              /* the rest are 0 */
        i += what >> 4;
        if (i < DOTS)
            waves[zigzag[i]] = (float)(number(r, bits) * steps[i]);
    }
    put_block(waves, to, across);
}

static bool read_steps(Reader *r, const u8 *at, const u8 *end)
{
    for (; at + 1 + DOTS <= end; at += 1 + DOTS) {
        if (at[0] > 3)
            return false;
        for (int i = 0; i < DOTS; i++)
            r->steps[at[0]][i] = at[1 + i];
    }
    return at == end;
}

static bool read_codes(Reader *r, const u8 *at, const u8 *end)
{
    while (at + 1 + LONGEST <= end) {
        Codes *c;
        int code = 0, values = 0;

        if ((at[0] & 0xEC) != 0)
            return false;
        c = &r->codes[at[0] >> 4][at[0] & 3];
        c->values = at + 1 + LONGEST;
        for (int length = 1; length <= LONGEST; length++) {
            c->first[length] = code;
            c->at[length] = values;
            c->count[length] = at[length];
            values += at[length];
            code = (code + at[length]) << 1;
        }
        at = c->values + values;
    }
    return at == end;
}

static bool read_size(Reader *r, Jpeg *j, const u8 *at, const u8 *end)
{
    if (end - at != 6 + 3 * JPEG_PARTS || at[0] != 8 || at[5] != JPEG_PARTS)
        return false;
    j->height = at[1] << 8 | at[2];
    j->width = at[3] << 8 | at[4];
    for (int p = 0; p < JPEG_PARTS; p++) {
        r->part[p].across = at[7 + 3 * p] >> 4;
        r->part[p].down = at[7 + 3 * p] & 15;
        r->part[p].steps = at[8 + 3 * p];
        if (r->part[p].across < 1 || r->part[p].across > 2 || r->part[p].down < 1 || r->part[p].down > 2 || r->part[p].steps > 3)
            return false;
    }
    return j->width > 0 && j->height > 0 && r->part[0].across >= r->part[1].across && r->part[0].down >= r->part[1].down;
}

/* The blocks lie in groups, each with those of all three parts for one place of the picture. */
static bool read_blocks(Reader *r, Jpeg *j)
{
    const int wide = BLOCK * r->part[0].across, high = BLOCK * r->part[0].down;
    const int columns = (j->width + wide - 1) / wide, rows = (j->height + high - 1) / high;

    for (int p = 0; p < JPEG_PARTS; p++) {
        j->part[p].across = columns * r->part[p].across * BLOCK;
        j->part[p].rows = rows * r->part[p].down * BLOCK;
        j->part[p].wide = (float)j->width * (float)r->part[p].across / (float)r->part[0].across;
        j->part[p].high = (float)j->height * (float)r->part[p].down / (float)r->part[0].down;
        j->part[p].dots = malloc((size_t)j->part[p].across * (size_t)j->part[p].rows);
        if (j->part[p].dots == NULL)
            return false;
    }
    for (int group = 0; group < columns * rows; group++)
        for (int p = 0; p < JPEG_PARTS; p++)
            for (int i = 0; i < r->part[p].across * r->part[p].down; i++) {
                const int x = group % columns * r->part[p].across + i % r->part[p].across;
                const int y = group / columns * r->part[p].down + i / r->part[p].across;

                read_block(r, p, j->part[p].dots + (y * j->part[p].across + x) * BLOCK, j->part[p].across);
            }
    return true;
}

bool jpeg_read(Jpeg *j, const u8 *file, u32 bytes)
{
    enum { BASELINE = 0xC0, CODES = 0xC4, SCAN = 0xDA, STEPS = 0xDB, RESTARTS = 0xDD };
    const u8 *at = file + 2, *const end = file + bytes;
    Reader *r = calloc(1, sizeof *r);
    bool good = r != NULL, sized = false, done = false;

    *j = (Jpeg){ 0 };
    while (good && !done && end - at >= 4 && at[0] == 0xFF) {
        const int kind = at[1];
        const u8 *const inside = at + 4, *const next = at + 2 + (at[2] << 8 | at[3]);

        good = next >= inside && next <= end;
        if (!good)
            break;
        if (kind == STEPS)
            good = read_steps(r, inside, next);
        else if (kind == CODES)
            good = read_codes(r, inside, next);
        else if (kind == BASELINE)
            good = sized = read_size(r, j, inside, next);
        else if (kind == SCAN) {
            good = sized && next - inside == 4 + 2 * JPEG_PARTS;
            for (int p = 0; good && p < JPEG_PARTS; p++) {
                r->part[p].mean_codes = inside[2 + 2 * p] >> 4 & 3;
                r->part[p].other_codes = inside[2 + 2 * p] & 3;
            }
            r->at = next;
            r->end = end;
            good = done = good && read_blocks(r, j);
        } else if ((kind > BASELINE && kind < 0xD0) || kind == RESTARTS)
            good = false;                       /* another kind of JPEG */
        at = next;
    }
    free(r);
    if (!done)
        jpeg_free(j);
    return done;
}

void jpeg_free(Jpeg *j)
{
    for (int p = 0; p < JPEG_PARTS; p++)
        free(j->part[p].dots);
    *j = (Jpeg){ 0 };
}
