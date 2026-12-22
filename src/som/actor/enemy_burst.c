/* The burst of dots when a great enemy is beaten: drawn dot by dot into a picture in bank 7F. */
#include "som.h"

/*
 * The dots: 256 records of 8 bytes in bank 7F, the place across and down and the speed across and down, each
 * a whole number in the upper byte and its fraction in the lower. The picture is 16 tiles wide and 8 high.
 */
enum { DOTS = 0x2000, DOTS_END = 0x2800, DOT_SIZE = 8, PICTURE_BYTES = 0x2000 };
enum { ACROSS_END = 0x8000, DOWN_END = 0x4000 };

/* The 16-bit product of a number and another, less its last byte. */
static u16 multiplied(u16 by)
{
    wr16(multiply_b, by);
    ActorMultiplyWords();
    return rd16(product_low + 1);
}

/* Sets the dot's bit in one byte of the tile; `place` is where the byte lies from the row's first. */
static void set_bit(u16 place)
{
    u8 bits = rd8(actor_scratch_3);
    u32 at = AT(0x7F, rd16(actor_scratch_pointer)) + place;

    bits |= rd8(at);
    wr8(at, bits);
}

/*
 * @routine C2:3A9A EnemyBurstMake
 * WHAT IT DOES: Turns a beaten enemy into the burst of dots.
 * HOW: The enemy itself gets the empty animation 0, or $133 if bit 3 of its flags is set. Two actors are
 * made: the one that shows the dots, at the enemy's place moved down by its $62, and the one that wipes the
 * picture each frame.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: nothing.
 */
void EnemyBurstMake(u16 self)
{
    u16 down;
    u16 made;

    ActorSetAnimation((rd16(actor_look + self) & 0x0008) ? 0x0133 : 0x0000, self);
    wr16(actor_scratch_1, rd16(actor_map_x + self));
    down = rd16(actor_map_y + self);
    wr16(actor_scratch_2, (u16)(down + rd16(actor_burst_offset + self)));
    made = ActorMake(at_EnemyBurstUpdate, 0x2A21).x;
    wr16(actor_map_x + made, rd16(actor_scratch_1));
    wr16(actor_map_y + made, rd16(actor_scratch_2));
    (void)ActorMake(at_EnemyBurstWipeUpdate, 0x2100);
}

/*
 * @routine C2:3ADB EnemyBurstUpdate
 * WHAT IT DOES: The state routine of the actor that shows the dots.
 * HOW: The state in $94 picks one of two routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the burst is over.
 */
bool EnemyBurstUpdate(u16 self)
{
    return EnemyBurstStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:3AE7 EnemyBurstStart
 * WHAT IT DOES: First frame of the burst: its colours, its picture, its dots and its sound.
 * HOW: The last two colours of the sprites' palettes become red and white. The word 1 at $0351 asks for the
 * picture to be sent to video memory.
 * WAITS: as the sound's handing over does.
 * Entry: nothing. Exit: false, it goes on.
 */
bool EnemyBurstStart(void)
{
    u16 self;

    wr16(sprite_palette_last_row + 28, 0x001F);
    wr16(sprite_palette_last_row + 30, 0x7FFF);
    self = rd16(actor_now);
    wr16(actor_colour_order + self, 0xEFB4);
    wr16(actor_palettes + self, 0x000F);
    wr16(actor_in_use + self, 1);
    wr16(actor_screen_y + self, 0x07FF);
    ActorSetAnimation(0x0001, self);
    (void)inc16(actor_state + self);
    EnemyBurstMakeDots();
    wr16(burst_copy_wanted, 1);
    SoundActorEffect(0x15, 0x000F);
    return false;
}

/*
 * @routine C2:3B2A EnemyBurstFly
 * WHAT IT DOES: One frame of the burst: moves every dot and draws it.
 * HOW: Three dots fewer each frame, over 75 frames. A dot whose place across reaches 128 or whose place down
 * reaches 64 is not drawn, and the place that went over is not written back.
 * WAITS: no.
 * Entry: nothing. Exit: true when the burst is over.
 */
bool EnemyBurstFly(void)
{
    u16 frames = rd16(actor_frames + rd16(actor_now));
    u16 gone;

    if (frames >= 75) {
        return true;
    }
    wr16(setup_progress_low, (u16)(frames << 3));
    gone = (u16)(frames << 4);
    wr16(setup_progress_low, (u16)(gone + rd16(setup_progress_low)));
    wr16(setup_progress_low, (u16)(DOTS_END - rd16(setup_progress_low)));
    wr16(setup_progress, DOTS);
    do {
        u16 dot = rd16(setup_progress);
        u16 across = rd16(burst_dot_speed_x + dot);

        across = (u16)(across + rd16(burst_dot_x + dot));
        if (across < ACROSS_END) {
            u16 down;

            wr16(burst_dot_x + dot, across);
            down = rd16(burst_dot_speed_y + dot);
            down = (u16)(down + rd16(burst_dot_y + dot));
            if (down < DOWN_END) {
                wr16(burst_dot_y + dot, down);
                EnemyBurstDrawDot(W(HI(down), rd8(burst_dot_x + 1 + dot)));
            }
        }
        wr16(setup_progress, (u16)(rd16(setup_progress) + DOT_SIZE));
    } while (rd16(setup_progress) < rd16(setup_progress_low));
    wr16(burst_copy_wanted, 1);
    return false;
}

/*
 * @routine C2:3B98 EnemyBurstMakeDots
 * WHAT IT DOES: Puts the 256 dots at place 0, 0 and gives each a speed.
 * HOW: A random angle gives a direction as two numbers, a second one a random length, which is made greater
 * by $2C0; the direction times the length is the speed.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyBurstMakeDots(void)
{
    wr16(setup_progress, DOTS);
    do {
        u16 number;
        u16 dot;
        u16 zero;

        number = ActorRandom((u8)rd16(word_zero)).a;
        wr16(actor_scratch_1, number);
        wr16(actor_scratch_2, ActorCosine(number).a);
        wr16(actor_scratch_3, ActorSine(rd16(actor_scratch_1)).a);
        number = ActorRandom((u8)rd16(word_zero)).a;
        wr16(multiply_a, ActorCosine(number).a);
        number = multiplied(0x02C0);
        wr16(actor_scratch_1, number);
        wr16(multiply_a, number);
        wr16(actor_scratch_2, multiplied(rd16(actor_scratch_2)));
        wr16(multiply_a, rd16(actor_scratch_1));
        wr16(actor_scratch_3, multiplied(rd16(actor_scratch_3)));

        dot = rd16(setup_progress);
        zero = rd16(word_zero);
        wr16(burst_dot_x + dot, zero);
        wr16(burst_dot_y + dot, zero);
        wr16(burst_dot_speed_x + dot, rd16(actor_scratch_2));
        wr16(burst_dot_speed_y + dot, rd16(actor_scratch_3));
        wr16(setup_progress, (u16)(rd16(setup_progress) + DOT_SIZE));
    } while (rd16(setup_progress) < DOTS_END);
}

/*
 * @routine C2:3C0E EnemyBurstDrawDot
 * WHAT IT DOES: Draws one dot into the picture.
 * HOW: Works out the tile and the row in it (32 bytes a tile, 16 tiles a row, two bytes for each half of the
 * colour number) and sets the dot's bit in three of the row's four bytes; in the first one only for every
 * other dot, so that half of the dots have colour 15 and half colour 14.
 * WAITS: no.
 * Entry: place, down in the upper byte and across in the lower; the dot's record in $021A. Exit: nothing.
 */
void EnemyBurstDrawDot(u16 place)
{
    u16 at;
    u8 column;

    wr16(actor_scratch_1, place);
    wr16(actor_scratch_2, (u16)((place >> 11) << 9));
    at = (u16)((u16)((rd16(actor_scratch_1) & 0x00FF) >> 3) << 5);
    wr16(actor_scratch_2, (u16)(at + rd16(actor_scratch_2)));
    at = (u16)((rd16(actor_scratch_1 + 1) & 0x0007) << 1);
    at = (u16)(at + rd16(actor_scratch_2));
    wr16(actor_scratch_pointer, (u16)(at + PTR(burst_picture)));

    column = rd8(actor_scratch_1) & 0x07;
    wr8(actor_scratch_3, rd8(dot_bits + column));
    if (rd8(setup_progress) & DOT_SIZE) {
        set_bit(0x00);
    }
    set_bit(0x01);
    set_bit(0x10);
    set_bit(0x11);
}

/*
 * @routine C2:3C78 EnemyBurstWipeUpdate
 * WHAT IT DOES: The state routine of the actor that wipes the burst's picture.
 * HOW: The state in $94 picks one of two routines.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when it is over.
 */
bool EnemyBurstWipeUpdate(u16 self)
{
    return EnemyBurstWipeStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:3C84 EnemyBurstWipeStart
 * WHAT IT DOES: First frame of the wiping.
 * HOW: Goes on to the next state and wipes at once.
 * WAITS: no.
 * Entry: nothing. Exit: true when it is over.
 */
bool EnemyBurstWipeStart(void)
{
    (void)inc16(actor_state + rd16(actor_now));
    return EnemyBurstWipe();
}

/*
 * @routine C2:3C89 EnemyBurstWipe
 * WHAT IT DOES: Clears the burst's picture each frame, so that the dots leave no trail.
 * HOW: 8 KB of zeros at $7F:6000, from the last word to the first; after 84 frames it is over, 9 later than
 * the burst.
 * WAITS: no.
 * Entry: nothing. Exit: true when it is over.
 */
bool EnemyBurstWipe(void)
{
    u16 self = rd16(actor_now);
    u16 at;

    if (rd16(actor_frames + self) >= 84) {
        return true;
    }
    for (at = PICTURE_BYTES; at != 0; at = (u16)(at - 2)) {
        wr16(burst_picture + (at - 2u), 0);
    }
    return false;
}
