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
    { 2, "!?ー‥「」" },
    { 10, "あいうえおかきくけこさしすせそたちつてとなにぬねのはひふへほまみむめもやゆよらりるれろわんをっゃゅょぁぃぅぇ" },
    { 64, "ぉがぎぐげござじずぜぞだぢづでどばびぶべぼぱぴぷぺぽABCDEFGHIJKLMNOPQRSTUVWXYZ・:;～/()" },
    { 127, " 0123456789アイウエオカキクケコサシスセソタチツテトナニヌネノハヒフヘホマミムメモヤユヨラリルレロワンヲッャュョァィゥェ" },
    { 192, "ォガギグゲゴザジズゼゾダヂヅデドバビブベボパピプペポ" },
    { 248, "入手用" }, { 261, "間" }, { 320, "向" }, { 323, "動" }, { 336, "本" }, { 344, "話" }, { 360, "切仲" }, { 378, "当" }, { 380, "↑↓←→" },
    { 384, "押" }, { 393, "左右" }, { 396, "次戻" }, { 408, "攻" }, { 410, "撃" }, { 413, "終" }, { 419, "最初" }, { 422, "上下" },
    { 436, "中" }, { 439, "前" }, { 444, "続" }, { 482, "出" }
};
#else
static const Run runs[] = {
    { 0, " abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,/'“”:-%!&?()" }, { 79, "←→↑↓" }
};
#endif

/* Its number in the font; -1: not there. */
static int place_of(u32 sign)
{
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
