/* The intro's flyers: each is a thread that moves nine sprites over the scenery, right to left. */
#include "som.h"

/* What a flyer keeps at the start of its thread's own page of the stack. */
enum {
    FLYER_FLIP = 0,        /* bits 6 and 7 turn the sprites over */
    FLYER_FRAME = 1,       /* 0 to 9 */
    FLYER_SPEED_Y = 2,     /* dots a step, in 256ths */
    FLYER_SPEED_X = 4,
    FLYER_Y_PART = 6,      /* the place: a byte of 256ths, then a word of dots */
    FLYER_Y = 7,
    FLYER_X_PART = 9,
    FLYER_X = 10,
    FLYER_SPRITES = 12,    /* addresses of the nine sprites in bank 7F */
    FLYER_STEPS = 30,
    FLYER_COUNT = 32,
    FLYER_SCRATCH = 34
};
enum { SPRITES = 9, FRAMES = 10, STEPS_A_FRAME = 4, WIDTH = 40 };

/* A sprite's record in bank 7F. */
#define SPRITE_FLIP    title_record_head
#define SPRITE_PALETTE (title_record_head + 1)
#define SPRITE_Y       (title_record_head + 2)
#define SPRITE_X       (title_record_head + 4)
#define SPRITE_TILE    (title_record_head + 6)

/* Where the running thread keeps its flyer: TitleThreadOwnDirectPage sets the direct page there. */
static u16 flyer_page(void)
{
    TitleThreadOwnDirectPage();
    return stack_now() & 0x1F00;
}

/*
 * @routine E0:9793 TitleFlyerDraw
 * WHAT IT DOES: Puts a flyer's nine sprites where its place and its frame want them.
 * HOW: A table gives for each of the ten frames where its shape begins; a shape is nine pairs of bytes,
 * how far down and how far right a sprite lies, in six bits. Bits 6 and 7 of the two bytes together, with
 * the flyer's own, turn the sprite over. Each sprite then goes to the list that is sent to the hardware.
 * WAITS: no.
 * Entry: the direct page with the flyer. Exit: nothing.
 */
void TitleFlyerDraw(u16 dp)
{
    u16 frame = rd16(DP(dp, FLYER_FRAME)) & 0x00FF;
    u16 shape = rd16(title_flyer_shapes + (u16)(frame * 2));
    u16 i = 0;

    wr16(DP(dp, FLYER_COUNT), SPRITES);
    do {
        u16 sprite, word;
        u8 down, right, flip;

        wr16(DP(dp, FLYER_SCRATCH), i);
        sprite = rd16(DP(dp, FLYER_SPRITES + i));
        word = rd16(title_flyer_shapes + shape) & 0x3F;
        wr16(SPRITE_Y + sprite, (u16)(word + rd16(DP(dp, FLYER_Y))));

        down = rd8(title_flyer_shapes + shape);
        shape = (u16)(shape + 1);
        right = rd8(title_flyer_shapes + shape);
        flip = rd8(DP(dp, FLYER_FLIP));
        wr8(SPRITE_FLIP + sprite, (down ^ right ^ flip) & 0xC0);

        word = rd16(title_flyer_shapes + shape) & 0x3F;
        shape = (u16)(shape + 1);
        wr16(SPRITE_X + sprite, (u16)(word + rd16(DP(dp, FLYER_X))));
        (void)TitleSpriteDraw(sprite);
        i = (u16)(rd16(DP(dp, FLYER_SCRATCH)) + 2);
    } while (dec16(DP(dp, FLYER_COUNT)) != 0);
}

/*
 * @routine E0:97EF TitleFlyerGiveSprites
 * WHAT IT DOES: Gives a flyer's nine sprites back.
 * HOW: One after the other. The counter is the byte that held the frame.
 * WAITS: no.
 * Entry: the direct page with the flyer. Exit: A as the last call leaves it; only the high byte means
 * anything.
 */
u16 TitleFlyerGiveSprites(u16 dp)
{
    u16 place = FLYER_SPRITES;
    u16 a;

    wr8(DP(dp, FLYER_FRAME), SPRITES);
    do {
        a = TitleSpriteGive(rd16(DP(dp, place)));
        place = (u16)(place + 2);
    } while (dec8(DP(dp, FLYER_FRAME)) != 0);
    return a;
}

/*
 * @routine E0:9808 TitleFlyerInit
 * WHAT IT DOES: Makes a flyer: takes its nine sprites and lets chance choose its place and speed.
 * HOW: The sprites are taken from the last to the first, with tiles counted down from one number and going
 * on from another, all in palette 7. It starts at the right edge, 64 lines from line 32 on (in Japan 96
 * from line 64 on), flies left by 2 to 4 dots a step and rises by up to half a dot. A taking routine that
 * drops its caller ends this one too.
 * WAITS: no.
 * Entry: A, whose high byte goes on; X, which goes on; the direct page for the flyer. Exit: nothing.
 */
void TitleFlyerInit(u16 a, u16 x, u16 dp)
{
    enum { SPRITE_GROUP = 1, PALETTE = 7, RIGHT_EDGE = 0x0100 };
    enum { TILES_END = VER(0xF3, 0xF7), TILE_LAST_HIGH = VER(0xF0, 0xF4), TILE_NEXT = 0xC0 };
    u16 place = FLYER_SPRITES + SPRITES * 2;
    struct r_a16_x16 chance;

    wr8(DP(dp, FLYER_COUNT), SPRITES);
    wr8(DP(dp, FLYER_SCRATCH), TILES_END);
    do {
        struct r_a16_x16_drop taken = TitleSpriteTake(W(HI(a), SPRITE_GROUP), x);
        u8 tile;

        if (taken.drop) {
            return;
        }
        a = taken.a;
        x = taken.x;
        tile = (u8)(rd8(DP(dp, FLYER_SCRATCH)) - 1);
        wr8(SPRITE_TILE + x, tile);
        wr8(DP(dp, FLYER_SCRATCH), tile == TILE_LAST_HIGH ? TILE_NEXT : tile);
        wr8(SPRITE_PALETTE + x, PALETTE);
        place = (u16)(place - 2);
        wr16(DP(dp, place), x);
    } while (dec8(DP(dp, FLYER_COUNT)) != 0);

    wr8(DP(dp, FLYER_Y_PART), 0);
    wr8(DP(dp, FLYER_X_PART), 0);
    wr8(DP(dp, FLYER_FLIP), 0);
    wr8(DP(dp, FLYER_FRAME), 0);
    chance = TitleRandomBelow(0x80, x);
    wr8(DP(dp, FLYER_SPEED_Y), LO(chance.a) | 0x80);
    wr8(DP(dp, FLYER_SPEED_Y + 1), 0xFF);
    chance = TitleRandomBelow(0x00, chance.x);
    wr8(DP(dp, FLYER_SPEED_X), LO(chance.a));
    chance = TitleRandomBelow(0x02, chance.x);
    wr8(DP(dp, FLYER_SPEED_X + 1), (u8)(LO(chance.a) + 0xFC));
    chance = TitleRandomBelow(VER(0x40, 0x60), chance.x);
    wr16(DP(dp, FLYER_Y), (u16)(LO(chance.a) + VER(0x0020, 0x0040)));
    wr16(DP(dp, FLYER_X), RIGHT_EDGE);
}

/* Adds a speed to a place, byte by byte, with the speed's sign carried into the top one. */
static void move_along(u16 dp, u16 speed, u16 place)
{
    bool carry = false;
    u8 step = rd8(DP(dp, speed));
    u8 sign;

    wr8(DP(dp, place), add8(step, rd8(DP(dp, place)), &carry));
    step = rd8(DP(dp, speed + 1));
    wr8(DP(dp, place + 1), add8(step, rd8(DP(dp, place + 1)), &carry));
    sign = (rd8(DP(dp, speed + 1)) & 0x80) != 0 ? 0xFF : 0x00;
    wr8(DP(dp, place + 2), add8(sign, rd8(DP(dp, place + 2)), &carry));
}

/*
 * @routine E0:9875 TitleFlyerStep
 * WHAT IT DOES: Draws a flyer and moves it on by a step.
 * HOW: The place has three bytes each way, the speed two.
 * WAITS: no.
 * Entry: the direct page with the flyer. Exit: nothing.
 */
void TitleFlyerStep(u16 dp)
{
    TitleFlyerDraw(dp);
    move_along(dp, FLYER_SPEED_Y, FLYER_Y_PART);
    move_along(dp, FLYER_SPEED_X, FLYER_X_PART);
}

/*
 * @routine E0:98AF TitleFlyerThread
 * WHAT IT DOES: The thread of one flyer: waits a while, flies across the screen, and says that it is done.
 * The program starts it from its table of threads.
 * HOW: The wait is 0 to 255 frames, and 0 waits for a message instead. Then a step every second frame, and
 * the next of ten frames every fourth step, until the flyer is 40 dots out on the left. The message at the
 * end goes to the thread that started this one.
 * WAITS: for the frames between the steps.
 * Entry: nothing. Exit: nothing.
 */
void TitleFlyerThread(void)
{
    u16 dp = flyer_page();
    struct r_a16_x16 waited = TitleThreadWait(TitleRandomBelow(0x0000, 0).a);
    struct r_a8_x16 parent;
    u16 a, x, right_end;

    TitleFlyerInit(waited.a, waited.x, dp);
    wr16(DP(dp, FLYER_STEPS), 0);
    do {
        u16 steps;

        TitleFlyerStep(dp);
        (void)TitleThreadWait(2);
        steps = (u16)(rd16(DP(dp, FLYER_STEPS)) + 1);
        wr16(DP(dp, FLYER_STEPS), steps);
        if (steps % STEPS_A_FRAME == 0) {
            u8 frame = (u8)(rd8(DP(dp, FLYER_FRAME)) + 1);

            wr8(DP(dp, FLYER_FRAME), frame < FRAMES ? frame : 0);
        }
        right_end = (u16)(rd16(DP(dp, FLYER_X)) + WIDTH);
    } while ((right_end & 0x8000) == 0);

    a = TitleFlyerGiveSprites(dp);
    parent = TitleThreadParent();
    x = TitleMessageTake(parent.x).x;
    (void)TitleMessageSend(W(HI(a), parent.a), x);
}

/*
 * @routine E0:990D TitleFlyerThreadEnd
 * WHAT IT DOES: What a flyer's thread does when it is ended: gives its nine sprites back.
 * HOW: The table of threads names it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleFlyerThreadEnd(void)
{
    (void)TitleFlyerGiveSprites(flyer_page());
}
