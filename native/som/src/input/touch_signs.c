/* touch_signs.c: see touch_signs.h. */
#include "input/touch_signs.h"

#include <string.h>

typedef struct Drawing { int rows; const char *row[20]; } Drawing;

/* A letter is a colour of the list below, a point is clear. */
static const Drawing drawings[TOUCH_SIGNS] = {
    [SIGN_BOOT] = { 16, {
        "................",
        "......kkkkkkk...",
        "......kwwwwwk...",
        ".sss..kwggggk...",
        "......kkkkkkk...",
        "..ssss.kyoobk...",
        ".......kyoobk...",
        ".sss...kyoobk...",
        ".......kyooobk..",
        "..sss.kyyoooobk.",
        "......kyyyoooobk",
        ".ssss.kooooooobk",
        "......kbbkkbbbbk",
        "......kggkkggggk",
        "......kkk..kkkk.",
        "................" } },
    [SIGN_SHIELD] = { 16, {
        "................",
        ".kkkkkkkkkkkkkk.",
        ".kwwwwwwwwwwwgk.",
        ".kwssssyoddddgk.",
        ".kwssssyoddddgk.",
        ".kwssssyoddddgk.",
        ".kwyyyyyoooobgk.",
        ".kwyyyyyoooobgk.",
        ".kwssssyoddddgk.",
        ".kwssssyoddddgk.",
        ".kkwsssyodddgkk.",
        "..kwsssyodddgk..",
        "..kkwssyoddgkk..",
        "...kkwsyodgkk...",
        ".....kwyogk.....",
        "......kkkk......" } },
    [SIGN_TALK] = { 20, {
        "...kkkkkkkkkkkkkkkkkk...",
        ".kkwwwwwwwwwwwwwwwwwwkk.",
        ".kwwwwwwwwwwwwwwwwwwwwk.",
        "kwwwwwwwwwwwwwwwwwwwwwgk",
        "kwwwwwwwwwwwwwwwwwwwwwgk",
        "kwwwwwwwwwwwwwwwwwwwwwgk",
        "kwwwwkkwwwwkkwwwwkkwwwgk",
        "kwwwkkkkwwkkkkwwkkkkwwgk",
        "kwwwkkkkwwkkkkwwkkkkwwgk",
        "kwwwwkkwwwwkkwwwwkkwwwgk",
        "kwwwwwwwwwwwwwwwwwwwwwgk",
        "kwwwwwwwwwwwwwwwwwwwwwgk",
        ".kwwwwwwwwwwwwwwwwwwwgk.",
        ".kkgggggwwwwwwwggggggkk.",
        "...kkkkkkwwwwwgkkkkkk...",
        "........kwwwwgk.........",
        "........kwwwgk..........",
        "........kwwgk...........",
        "........kwgk............",
        ".........kk............." } },
    [SIGN_LOOK] = { 20, {
        "...kkkkkkkkkkkkkkkkkk...",
        ".kkwwwwwwwwwwwwwwwwwwkk.",
        ".kwwwwwwwwrrrrwwwwwwwwk.",
        "kwwwwwwwwwrrrrwwwwwwwwgk",
        "kwwwwwwwwwrrrrwwwwwwwwgk",
        "kwwwwwwwwwrrrrwwwwwwwwgk",
        "kwwwwwwwwwwrrwwwwwwwwwgk",
        "kwwwwwwwwwwrrwwwwwwwwwgk",
        "kwwwwwwwwwwrrwwwwwwwwwgk",
        "kwwwwwwwwwwwwwwwwwwwwwgk",
        "kwwwwwwwwwwrrwwwwwwwwwgk",
        "kwwwwwwwwwrrrrwwwwwwwwgk",
        ".kwwwwwwwwwrrwwwwwwwwgk.",
        ".kkgggggwwwwwwwggggggkk.",
        "...kkkkkkwwwwwgkkkkkk...",
        "........kwwwwgk.........",
        "........kwwwgk..........",
        "........kwwgk...........",
        "........kwgk............",
        ".........kk............." } },
    [SIGN_SHOP] = { 20, {
        "...kkkkkkkkkkkkkkkkkk...",
        ".kkwwwwwwwwwwwwwwwwwwkk.",
        ".kwwwwwwwkkkkkkwwwwwwwk.",
        "kwwwwwwwkyyyyyokwwwwwwgk",
        "kwwwwwwkyywwyyyokwwwwwgk",
        "kwwwwwwkywyyyyyokwwwwwgk",
        "kwwwwwwkywyyooyokwwwwwgk",
        "kwwwwwwkywyyooyokwwwwwgk",
        "kwwwwwwkyyyyooyokwwwwwgk",
        "kwwwwwwkyyyyyyyokwwwwwgk",
        "kwwwwwwwkyyyyyokwwwwwwgk",
        "kwwwwwwwwkkkkkkwwwwwwwgk",
        ".kwwwwwwwwwwwwwwwwwwwgk.",
        ".kkgggggwwwwwwwggggggkk.",
        "...kkkkkkwwwwwgkkkkkk...",
        "........kwwwwgk.........",
        "........kwwwgk..........",
        "........kwwgk...........",
        "........kwgk............",
        ".........kk............." } },
    [SIGN_NEXT] = { 10, {
        "kkkkkkkkkkkkkkkk",
        "kwwwwwwwwwwwwwwk",
        ".kwwwwwwwwwwwgk.",
        "..kwwwwwwwwwgk..",
        "...kwwwwwwwgk...",
        "....kwwwwwgk....",
        ".....kwwwgk.....",
        "......kwgk......",
        ".......kk.......",
        "................" } },
    [SIGN_CHOOSE] = { 14, {
        "............kkk.",
        "...........kwwgk",
        "..........kwwwgk",
        ".........kwwwgk.",
        ".kkk.....kwwgk..",
        "kwwgk...kwwwgk..",
        "kwwwgk.kwwwgk...",
        ".kwwwgkkwwwgk...",
        "..kwwwwwwwgk....",
        "...kwwwwwwgk....",
        "....kwwwwgk.....",
        ".....kwwgk......",
        "......kkk.......",
        "................" } }
};

/* 15 bits, as the game's. */
static u16 colour_for(char letter)
{
    static const struct { char letter; u16 colour; } colours[] = {
        { 'k', 0x0000 }, { 'w', 0x7FFF }, { 'g', 0x5AD6 }, { 's', 0x7F54 }, { 'y', 0x23BF }, { 'o', 0x11F9 }, { 'b', 0x0CCF },
        { 'r', 0x18DD }, { 'd', 0x6D47 }
    };
    int i = 0;

    while (i < COUNT(colours) - 1 && colours[i].letter != letter)
        i++;
    return colours[i].colour;
}

void touch_sign(Canvas *c, TouchSign sign, int x, int y, bool grey)
{
    const Drawing *d = &drawings[sign];

    for (int row = 0; row < d->rows; row++) {
        const int wide = (int)strlen(d->row[row]);

        for (int column = 0; column < wide; column++) {
            u32 colour = canvas_colour(colour_for(d->row[row][column]));

            if (d->row[row][column] != '.')
                canvas_dot(c, x - wide / 2 + column, y - d->rows / 2 + row, grey ? canvas_grey(colour) : colour);
        }
    }
}
