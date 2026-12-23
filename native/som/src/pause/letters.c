/* letters.c: signs written in UTF-8, looked up in the game's font. */
#include "pause/letters.h"

#include <string.h>

#include "data/data.h"

/* The code point at `s`, and how many bytes it takes. */
static u32 sign_at(const char *s, int *bytes)
{
    const u8 *at = (const u8 *)s;

    if (at[0] < 0x80) {
        *bytes = 1;
        return at[0];
    }
    if (at[0] < 0xE0 && at[1] != 0) {
        *bytes = 2;
        return (at[0] & 0x1Fu) << 6 | (at[1] & 0x3Fu);
    }
    if (at[1] != 0 && at[2] != 0) {
        *bytes = 3;
        return (at[0] & 0x0Fu) << 12 | (at[1] & 0x3Fu) << 6 | (at[2] & 0x3Fu);
    }
    *bytes = (int)strlen(s);
    return 0;
}

/* Signs that follow each other in the font, and the place of the first. */
typedef struct Run { u16 first; const char *signs; } Run;

#if JP
static const Run runs[] = {
    { 0, "、。!?ー‥「」『』" },
    { 10, "あいうえおかきくけこさしすせそたちつてとなにぬねのはひふへほまみむめもやゆよらりるれろわんをっゃゅょぁぃぅぇ" },
    { 64, "ぉがぎぐげござじずぜぞだぢづでどばびぶべぼぱぴぷぺぽABCDEFGHIJKLMNOPQRSTUVWXYZ・:;～/()" },
    { 123, "聖剣伝説 0123456789アイウエオカキクケコサシスセソタチツテトナニヌネノハヒフヘホマミムメモヤユヨラリルレロワンヲッャュョァィゥェ" },
    { 192, "ォガギグゲゴザジズゼゾダヂヅデドバビブベボパピプペポ" },
    { 248, "入手用" }, { 261, "間" }, { 267, "回" }, { 299, "行" }, { 320, "向" }, { 323, "動" }, { 336, "本" }, { 344, "話" }, { 360, "切仲" },
    { 378, "当" }, { 380, "↑↓←→" },
    { 384, "押" }, { 389, "決選定" }, { 393, "左右" }, { 396, "次戻魔見法" }, { 403, "器" }, { 405, "武変" }, { 408, "攻始撃消" }, { 413, "終" },
    { 419, "最初" }, { 422, "上下" }, { 430, "精" }, { 436, "中" }, { 439, "前" }, { 442, "世作続界" }, { 482, "出" }
};
#else
static const Run runs[] = {
    { 0, " abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,/'“”:-%!&?()" }, { 79, "←→↑↓" }
};
#endif

/* Signs that nobody else uses, for the game's own texts: a place in the font each. */
enum { FIRST_PLACE = 0xE000, PLACES = 0x400 };

/* Its number in the font; -1: not there. */
static int place_of(u32 sign)
{
    if (sign >= FIRST_PLACE && sign < FIRST_PLACE + PLACES)
        return (int)(sign - FIRST_PLACE);
    for (int i = 0; i < COUNT(runs); i++) {
        int place = runs[i].first, bytes;

        for (const char *s = runs[i].signs; *s != 0; s += bytes, place++)
            if (sign_at(s, &bytes) == sign)
                return place;
    }
    return -1;
}

bool letter_is_there(const char *s)
{
    int bytes;

    return place_of(sign_at(s, &bytes)) >= 0;
}

int letter_codes(const char **s, u8 codes[2])
{
    enum { FIRST = 0x80, PAGE_LETTERS = 128, ONE_LETTER = 0x60, PAGE_STEP = 4 };        /* page 1 has eight codes of its own */
    int bytes, place = place_of(sign_at(*s, &bytes)), page;

    *s += bytes;
    if (place < 0)
        place = place_of(' ');
    if (!JP || place < PAGE_LETTERS) {
        codes[0] = (u8)(FIRST + place);
        return 1;
    }
    page = place / PAGE_LETTERS;
    codes[0] = (u8)(ONE_LETTER + (page == 1 ? 0 : page * PAGE_STEP));
    codes[1] = (u8)(FIRST + place % PAGE_LETTERS);
    return 2;
}

#if JP
/* Two rows of 12 dots lie in three bytes. */
static void load_rows(int place, u16 rows[LETTER_DOWN])
{
    enum { LETTER_BYTES = 18 };
    const u8 *packed = data_at(SET_FONT, (u16)(place * LETTER_BYTES));

    for (int row = 0; row < LETTER_DOWN; row += 2, packed += 3) {
        rows[row] = (u16)(packed[0] << 4 | packed[1] >> 4);
        rows[row + 1] = (u16)((packed[1] & 0x0F) << 8 | packed[2]);
    }
}
#else
static void load_rows(int place, u16 rows[LETTER_DOWN])
{
    const u8 *letter = data_at(SET_FONT, (u16)(place * LETTER_DOWN));

    for (int row = 0; row < LETTER_DOWN; row++)
        rows[row] = letter[row];
}
#endif

/* The Japanese signs have two dots between them, but capitals, digits and the like have their room within the 12. */
static int step_after(u32 sign)
{
    enum { ROOM = 2 };

    return JP && sign >= 0x80 ? LETTER_ACROSS + ROOM : LETTER_ACROSS;
}

bool letter_next(const char **s, u16 rows[LETTER_DOWN], int *step)
{
    int bytes, place;
    u32 sign;

    if (**s == 0)
        return false;
    sign = sign_at(*s, &bytes);
    *s += bytes;
    *step = step_after(sign);
    memset(rows, 0, LETTER_DOWN * sizeof rows[0]);
    place = place_of(sign);
    if (place >= 0)
        load_rows(place, rows);
    return true;
}

/* ---- the game's own texts ---- */

typedef struct Signs { char *at; int left; } Signs;

static void add_place(Signs *signs, int place)
{
    enum { BYTES = 3 };
    int sign = FIRST_PLACE + place;

    if (signs->left <= BYTES)
        return;
    *signs->at++ = (char)(0xE0 | sign >> 12);
    *signs->at++ = (char)(0x80 | (sign >> 6 & 0x3F));
    *signs->at++ = (char)(0x80 | (sign & 0x3F));
    signs->left -= BYTES;
}

enum { LETTER = 0x80 };                         /* codes from here on are letters, in the order of the font */

#if JP
/* The codes 5F to 7E say that the next few letters are of another page of the font. */
static void add_codes(Signs *signs, const u8 *text, int codes)
{
    enum { PAGE_1 = 0x5F, ANY_PAGE = 0x68, PAGES_END = 0x7F, PAGE_LETTERS = 128 };
    int page = 0, of_page = 0;

    for (int i = 0; i < codes && text[i] != 0; i++) {
        int code = text[i];

        if (of_page > 0 || code >= LETTER) {
            add_place(signs, (of_page > 0 ? page : 0) * PAGE_LETTERS + (code & (PAGE_LETTERS - 1)));
            of_page -= of_page > 0;
        } else if (code >= PAGE_1 && code < PAGES_END) {
            page = code < ANY_PAGE ? 1 : code >> 2 & 7;
            of_page = (code & (code < ANY_PAGE ? 7 : 3)) + 1;
        }
    }
}
#else
/* Codes below 80 and from D3 on stand for two letters. Of data.letter_pairs both have the entries 10 to 1E. */
static void add_codes(Signs *signs, const u8 *text, int codes)
{
    enum { PAIRS_LOW = 0x60, PAIRS_LOW_END = 0x7F, PAIRS_HIGH = 0xD3, HIGH_FROM = 0x10 };

    for (int i = 0; i < codes && text[i] != 0; i++) {
        int code = text[i];

        if (code >= LETTER && code < PAIRS_HIGH) {
            add_place(signs, code - LETTER);
        } else if (code >= PAIRS_HIGH || (code >= PAIRS_LOW && code < PAIRS_LOW_END)) {
            u16 pair = data.letter_pairs[code >= PAIRS_HIGH ? code - PAIRS_HIGH + HIGH_FROM : code - PAIRS_LOW];

            add_place(signs, (pair & 0xFF) - LETTER);
            add_place(signs, (pair >> 8) - LETTER);
        }
    }
}
#endif

void letters_of_game(const u8 *text, int codes, char *signs, int size)
{
    Signs all = { signs, size };

    add_codes(&all, text, codes);
    *all.at = 0;
}
