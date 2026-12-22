/* Fading colors: an actor without a picture that turns a set of colors, or a single one, into another.
 *
 * Its record: $94 the state, $9A steps still to go, $9C the number of the colors to reach, $9E which
 * set (low four bits) and, when bit 15 is set, which single color of it (bits 8 to 11); $29 where the
 * colors are in work RAM, $A0 where the colors as they are now stand and $A3 where what each step adds,
 * both split into blue, green and red with 8 bits of fraction, in the record itself.
 */
#include "som.h"

enum {
    WORK_RAM = 0x7E, COLOR_BANK = 0xC2,
    COLOR_SETS = 0x0600,
    SET_SIZE = 0x20, COLOR_SIZE = 0x02,          /* bytes of colors as the screen has them */
    SPLIT_SET_SIZE = 0x60, SPLIT_COLOR_SIZE = 0x06,
    SPLIT_QUARTER = 0x18,                        /* four split colors */
    TOP_BITS = 0x1F00
};

static u16 swap_bytes(u16 word)
{
    return (u16)(word << 8 | word >> 8);
}

/* Which color of its set a single fade is for, as an offset. */
static u16 color_offset(u16 target)
{
    return (u16)((target & 0x0F00) >> 8 << 1);
}

/* Where a set lies in work RAM. */
static u16 set_place(u16 target)
{
    return (u16)(((target & 0x000F) << 5) + COLOR_SETS);
}

/* The words two pointers in work RAM lead to. */
static u16 word_at(u32 pointer, u16 at)
{
    return rd16(AT(WORK_RAM, rd16(pointer)) + at);
}

/* Works out what each step adds, for some of the split colors. */
static void divide_part(u16 actor, u16 from, u16 end)
{
    u16 now = rd16(actor_picture + actor);
    u16 change;

    wr16(actor_script, (u16)(now + from));
    change = rd16(actor_tile_and_palette + actor);
    wr16(actor_source, (u16)(change + from));
    wr16(actor_count_scratch, end);
    EffectFadeDivide(actor);
}

/* One of the four quarters of a whole set; the next frame does the next. */
static void divide_quarter(u16 from)
{
    u16 actor = rd16(actor_now);

    inc16(actor_state + actor);
    divide_part(actor, from, SPLIT_QUARTER);
}

/* One step nearer: adds, puts the colors together again, counts the step. */
static void fade_step(u16 split_size)
{
    u16 actor = rd16(actor_now);

    wr16(actor_script, rd16(actor_picture + actor));
    wr16(actor_source, rd16(actor_tile_and_palette + actor));
    wr16(actor_count_scratch, split_size);
    EffectColorsAdd();
    wr16(actor_source, rd16(actor_x_part + actor));
    wr16(actor_count_scratch, split_size);
    EffectColorsJoin();
    actor = rd16(actor_now);
    if (dec16(actor_animation + actor) == 0) {
        inc16(actor_state + actor);
    }
}

/*
 * @routine C2:272D EffectFadeStart
 * WHAT IT DOES: Starts a fade of a set of colors, or of one color, to others.
 * HOW: Brings an actor into play whose state routine is EffectFadeUpdate and gives it the three numbers.
 * WAITS: no.
 * Entry: steps, frames it takes, 0 for at once; colors, the number of the list to reach; target, the set,
 * with bit 15 and a color's number in bits 8 to 11 for a single color.
 * Exit: the new record's address, or colors as it came when all records are taken.
 */
u16 EffectFadeStart(u16 steps, u16 colors, u16 target)
{
    struct r_x16_c made = ActorMake(at_EffectFadeUpdate, 0x6000);

    if (made.c) {
        return colors;
    }
    wr16(actor_animation_runs + made.x, target);
    wr16(actor_animation_at + made.x, colors);
    wr16(actor_animation + made.x, steps);
    return made.x;
}

/*
 * @routine C2:274C EffectFadeUpdate
 * WHAT IT DOES: State routine of a fade: carries it on by one frame.
 * HOW: With no steps to go the colors are copied at once and the actor is done. Otherwise the state
 * number picks the routine, from one table for a whole set and another for a single color.
 * WAITS: no.
 * Entry: actor, its record. Exit: true when the fade is over.
 */
bool EffectFadeUpdate(u16 actor)
{
    u16 target, list;

    if (rd16(actor_animation + actor) != 0) {
        bool single = (rd16(actor_animation_runs + actor) & 0x8000) != 0;
        u16 state = (u16)(rd16(actor_state + actor) << 1);

        return single ? EffectFadeColorStateTable(state) : EffectFadeSetStateTable(state);
    }

    target = rd16(actor_animation_runs + actor);
    if (target & 0x8000) {
        u16 place, color;

        wr16(actor_count_scratch, color_offset(target));
        list = (u16)(rd16(actor_animation_at + actor) << 1);
        place = rd16(actor_count_scratch);
        wr16(actor_script, (u16)(place + rd16(color_lists + list)));
        place = set_place(rd16(actor_animation_runs + rd16(actor_now)));
        wr16(actor_source, (u16)(place + rd16(actor_count_scratch)));
        wr8(actor_script + 2, COLOR_BANK);
        color = rd16(rd24(actor_script));
        wr16(AT(WORK_RAM, rd16(actor_source)), color);
        return true;
    }
    wr16(actor_script, set_place(target));
    list = (u16)(rd16(actor_animation_at + actor) << 1);
    wr16(actor_source + 1, COLOR_BANK << 8);
    wr16(actor_source, rd16(color_lists + list));
    for (u16 at = 0; at != SET_SIZE; at += 2) {
        u16 color = rd16(rd24(actor_source) + at);

        wr16(AT(WORK_RAM, rd16(actor_script)) + at, color);
    }
    return true;
}

/*
 * @routine C2:27F2 EffectFadeSetSplit
 * WHAT IT DOES: State 0 of a set's fade: splits the 16 colors of now and the 16 to reach.
 * HOW: The first go to $100 of the record, the second, by way of a copy at $0295, to $160.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool EffectFadeSetSplit(void)
{
    u16 actor = rd16(actor_now);
    u16 place, at;

    wr16(actor_state + actor, 0x0001);
    place = (u16)((swap_bytes(rd16(actor_animation_runs + actor)) >> 3) + COLOR_SETS);
    wr16(actor_script, place);
    wr16(actor_x_part + actor, place);
    place = (u16)(rd16(actor_now) + 0x0100);
    wr16(actor_source, place);
    wr16(actor_picture + actor, place);
    wr16(actor_count_scratch, SET_SIZE);
    EffectColorsSplit();

    actor = rd16(actor_now);
    wr16(actor_script + 1, COLOR_BANK << 8);
    wr16(actor_script, rd16(color_lists + (u16)(rd16(actor_animation_at + actor) << 1)));
    at = rd16(word_zero);
    do {
        u16 color = rd16(rd24(actor_script) + at);

        wr16(DP(actor_scratch_1, at), color);
        at += 2;
    } while (at < SET_SIZE);

    actor = rd16(actor_now);
    wr16(actor_script, PTR(actor_scratch_1));
    place = (u16)(rd16(actor_now) + 0x0160);
    wr16(actor_source, place);
    wr16(actor_tile_and_palette + actor, place);
    wr16(actor_count_scratch, SET_SIZE);
    EffectColorsSplit();
    return false;
}

/*
 * @routine C2:285B EffectFadeColorSplit
 * WHAT IT DOES: State 0 of a single color's fade: splits the color of now and the one to reach.
 * HOW: The first goes to $30 of the record, the second, by way of a copy at $0295, to $36.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool EffectFadeColorSplit(void)
{
    u16 actor = rd16(actor_now);
    u16 place, list;

    inc16(actor_state + actor);
    wr16(picture_scratch_1, color_offset(rd16(actor_animation_runs + actor)));
    place = set_place(rd16(actor_animation_runs + actor));
    place = (u16)(place + rd16(picture_scratch_1));
    wr16(actor_script, place);
    wr16(actor_x_part + actor, place);
    place = (u16)(rd16(actor_now) + 0x0030);
    wr16(actor_source, place);
    wr16(actor_picture + actor, place);
    wr16(actor_count_scratch, COLOR_SIZE);
    EffectColorsSplit();

    actor = rd16(actor_now);
    list = (u16)(rd16(actor_animation_at + actor) << 1);
    place = rd16(picture_scratch_1);
    place = (u16)(place + rd16(color_lists + list));
    move_up(actor_scratch_1, AT(COLOR_BANK, place), COLOR_SIZE);

    actor = rd16(actor_now);
    wr16(actor_script, PTR(actor_scratch_1));
    place = (u16)(rd16(actor_now) + 0x0036);
    wr16(actor_source, place);
    wr16(actor_tile_and_palette + actor, place);
    wr16(actor_count_scratch, COLOR_SIZE);
    EffectColorsSplit();
    return false;
}

/*
 * @routine C2:28C6 EffectColorsSplit
 * WHAT IT DOES: Splits colors into blue, green and red, a word each, the five bits at the bottom of the
 * high byte.
 * HOW: From where $0276 points to where $0279 points, which moves on; the count of bytes is in $0266.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void EffectColorsSplit(void)
{
    u8 at = rd8(word_zero);

    do {
        u16 part = word_at(actor_script, at) & 0x7C00;

        wr16(AT(WORK_RAM, rd16(actor_source)), part >> 2);
        inc16(actor_source);
        inc16(actor_source);
        part = word_at(actor_script, at) & 0x03E0;
        wr16(AT(WORK_RAM, rd16(actor_source)), (u16)(part << 3));
        inc16(actor_source);
        inc16(actor_source);
        part = word_at(actor_script, at) & 0x001F;
        wr16(AT(WORK_RAM, rd16(actor_source)), (u16)(part << 8));
        inc16(actor_source);
        inc16(actor_source);
        at += 2;
    } while (at != rd8(actor_count_scratch));
}

/*
 * @routine C2:28FA EffectFadeSetDivideFirst
 * WHAT IT DOES: State 1 of a set's fade: works out the steps of colors 0 to 3.
 * HOW: A quarter of the set each frame, as every part needs a division.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool EffectFadeSetDivideFirst(void)
{
    divide_quarter(0);
    return false;
}

/*
 * @routine C2:2913 EffectFadeSetDivideSecond
 * WHAT IT DOES: State 2 of a set's fade: works out the steps of colors 4 to 7.
 * HOW: As state 1, $18 bytes further.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool EffectFadeSetDivideSecond(void)
{
    divide_quarter(SPLIT_QUARTER);
    return false;
}

/*
 * @routine C2:2934 EffectFadeSetDivideThird
 * WHAT IT DOES: State 3 of a set's fade: works out the steps of colors 8 to 11.
 * HOW: As state 1, $30 bytes further.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool EffectFadeSetDivideThird(void)
{
    divide_quarter(2 * SPLIT_QUARTER);
    return false;
}

/*
 * @routine C2:2955 EffectFadeSetDivideFourth
 * WHAT IT DOES: State 4 of a set's fade: works out the steps of colors 12 to 15.
 * HOW: As state 1, $48 bytes further.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool EffectFadeSetDivideFourth(void)
{
    divide_quarter(3 * SPLIT_QUARTER);
    return false;
}

/*
 * @routine C2:2976 EffectFadeColorDivide
 * WHAT IT DOES: State 1 of a single color's fade: works out the step of its three parts.
 * HOW: As the states of a whole set do.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool EffectFadeColorDivide(void)
{
    u16 actor = rd16(actor_now);

    wr16(actor_state + actor, 0x0002);
    divide_part(actor, 0, SPLIT_COLOR_SIZE);
    return false;
}

/*
 * @routine C2:2992 EffectFadeColorWait
 * WHAT IT DOES: States 2 to 4 of a single color's fade: nothing, for three frames.
 * HOW: Goes to the next state, so that it keeps time with a fade of a whole set.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool EffectFadeColorWait(void)
{
    u16 actor = rd16(actor_now);

    inc16(actor_state + actor);
    return false;
}

/*
 * @routine C2:2999 EffectFadeDivide
 * WHAT IT DOES: Turns split colors to reach into what each step has to add.
 * HOW: (To reach less now) divided by the steps, with sign, for the words where $0279 and $0276 point.
 * WAITS: no.
 * Entry: actor, its record; the count of bytes in $0266. Exit: nothing.
 */
void EffectFadeDivide(u16 actor)
{
    u8 at;

    wr16(picture_scratch_1, rd16(actor_animation + actor));
    at = rd8(word_zero);
    do {
        u16 goal = word_at(actor_source, at);
        u16 now = word_at(actor_script, at);

        wr16(multiply_a, (u16)(goal - now));
        wr16(multiply_b, rd16(picture_scratch_1));
        ActorDivideSignedWords();
        goal = rd16(product_low);
        wr16(AT(WORK_RAM, rd16(actor_source)) + at, goal);
        at += 2;
    } while (at != rd8(actor_count_scratch));
}

/*
 * @routine C2:29BD EffectFadeSetStep
 * WHAT IT DOES: State 5 of a set's fade: one step nearer.
 * HOW: Adds the steps, puts the colors together, and goes to the last state when no steps are left.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool EffectFadeSetStep(void)
{
    fade_step(SPLIT_SET_SIZE);
    return false;
}

/*
 * @routine C2:29EA EffectFadeColorStep
 * WHAT IT DOES: State 5 of a single color's fade: one step nearer.
 * HOW: As for a whole set, with six bytes of split color.
 * WAITS: no.
 * Entry: nothing. Exit: false.
 */
bool EffectFadeColorStep(void)
{
    fade_step(SPLIT_COLOR_SIZE);
    return false;
}

/*
 * @routine C2:2A17 EffectColorsAdd
 * WHAT IT DOES: Adds one step to split colors.
 * HOW: Word by word, those at $0279 to those at $0276; the count of bytes is in $0266.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void EffectColorsAdd(void)
{
    u16 at = rd16(word_zero);

    do {
        u16 now = word_at(actor_script, at);
        u16 change = word_at(actor_source, at);

        wr16(AT(WORK_RAM, rd16(actor_script)) + at, (u16)(now + change));
        at += 2;
    } while (at != rd16(actor_count_scratch));
}

/*
 * @routine C2:2A27 EffectColorsJoin
 * WHAT IT DOES: Puts split colors together again as the screen wants them.
 * HOW: Takes the five bits at the bottom of each high byte; from where $0276 points to where $0279
 * points, which moves on. The count of bytes read is in $0266.
 * WAITS: no.
 * Entry: nothing in registers. Exit: nothing.
 */
void EffectColorsJoin(void)
{
    u16 at = rd16(word_zero);

    do {
        u16 part = word_at(actor_script, at) & TOP_BITS;

        at += 2;
        wr16(picture_scratch_1, (u16)(part << 2));
        part = word_at(actor_script, at) & TOP_BITS;
        at += 2;
        wr16(picture_scratch_1, part >> 3 | rd16(picture_scratch_1));
        part = word_at(actor_script, at) & TOP_BITS;
        at += 2;
        part = part >> 8 | rd16(picture_scratch_1);
        wr16(AT(WORK_RAM, rd16(actor_source)), part);
        inc16(actor_source);
        inc16(actor_source);
    } while (at != rd16(actor_count_scratch));
}

/*
 * @routine C2:2A57 EffectFadeEnd
 * WHAT IT DOES: Last state of both kinds of fade: the actor is done.
 * HOW: Says so to the routine that runs the actors.
 * WAITS: no.
 * Entry: nothing. Exit: true.
 */
bool EffectFadeEnd(void)
{
    return true;
}
