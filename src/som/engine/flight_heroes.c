/* The flight without the creature: the heroes thrown through the air. */
#include "som.h"

/* Which picture, in bytes from the first hero's. */
enum { FIRST = 0x00, SECOND = 0x10, THIRD = 0x20 };

/* True if a hero with this byte at the start of his record is with the party. */
static bool takes_part(u32 record)
{
    u8 state = rd8(record);
    return state != 0 && !(state & 0x80);
}

/*
 * @routine C0:9DFC FlightDrawHeroes
 * WHAT IT DOES: Draws the heroes tumbling through the air.
 * HOW: Four sets of pictures at $7E:E700 follow each other, a new one every fourth
 * frame; $9C is the pointer to the set. The heroes are the only sprites.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightDrawHeroes(void)
{
    if (!(rd8(frame_counter) & 3)) {
        u8 set = (u8)(rd8(layer_1_tiles_x) + 0x30);
        if (set >= 0xC0) {
            set = 0;
        }
        wr8(layer_1_tiles_x, set);
    }
    wr8(layer_1_tiles_y, 0xE7);
    wr8(sprite_next, 0);
    wr8(sprite_next + 1, 0);
    FlightDrawHeroesPresent();
}

/*
 * @routine C0:9E25 FlightDrawHeroesPresent
 * WHAT IT DOES: Draws one, two or three heroes, as many as are with the party.
 * HOW: A hero alone is drawn in the middle, two one under the other, three in a
 * triangle. If none is there the third one is drawn all the same.
 * WAITS: no.
 * Entry: the set of pictures at $9C. Exit: nothing.
 */
void FlightDrawHeroesPresent(void)
{
    u8 upper, lower;

    if (takes_part(object_state)) {
        if (takes_part(girl_state)) {
            if (takes_part(sprite_child_state)) {
                FlightDrawHeroesThree();
                return;
            }
            upper = FIRST;
            lower = SECOND;
        } else {
            if (!takes_part(sprite_child_state)) {
                FlightDrawHeroMiddle(FIRST);
                return;
            }
            upper = FIRST;
            lower = THIRD;
        }
    } else {
        if (!takes_part(girl_state)) {
            FlightDrawHeroMiddle(THIRD);
            return;
        }
        if (!takes_part(sprite_child_state)) {
            FlightDrawHeroMiddle(SECOND);
            return;
        }
        upper = SECOND;
        lower = THIRD;
    }
    FlightDrawHeroMiddle(upper);
    FlightPutHero((u16)(lower + rd16(layer_1_tiles_x)), 0x80, 0x90);
    set8(sprite_high_table + 1, 0xAA);
}

/*
 * @routine C0:9E9C FlightDrawHeroMiddle
 * WHAT IT DOES: Draws one hero in the middle of the screen.
 * HOW: Four sprites at 128 across and 112 down, made large in the table of high bits.
 * WAITS: no.
 * Entry: a which hero's picture, 0, $10 or $20. Exit: nothing.
 */
void FlightDrawHeroMiddle(u8 a)
{
    FlightPutHero((u16)(a + rd16(layer_1_tiles_x)), 0x80, 0x70);
    set8(sprite_high_table, 0xAA);
}

/*
 * @routine C0:9EB8 FlightDrawHeroesThree
 * WHAT IT DOES: Draws all three heroes in a triangle.
 * HOW: The first in the middle, the others 16 dots lower and 32 to the left and right.
 * WAITS: no.
 * Entry: the set of pictures at $9C. Exit: nothing.
 */
void FlightDrawHeroesThree(void)
{
    FlightDrawHeroMiddle(FIRST);
    FlightPutHero((u16)(rd16(layer_1_tiles_x) + SECOND), 0x60, 0x80);
    FlightPutHero((u16)(rd16(layer_1_tiles_x) + THIRD), 0xA0, 0x80);
    set8(sprite_high_table + 1, 0xAA);
    set8(sprite_high_table + 2, 0xAA);
}

/*
 * @routine C0:9EF5 FlightPutHero
 * WHAT IT DOES: Adds the four sprites of a hero to the table of sprites.
 * HOW: Leaves the place and the number of sprites where the common routine wants
 * them and goes on there.
 * WAITS: no.
 * Entry: a the picture in bank $7E, x and y the place on the screen. Exit: nothing.
 */
void FlightPutHero(u16 a, u16 x, u16 y)
{
    wr16(scratch_e, x);
    wr16(scratch_g, y);
    wr16(scratch_c, 4);
    (void)SpritePutPieces(4, a);
}
