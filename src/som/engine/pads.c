/* The pads: reading them once a frame, and turning the buttons round to each player's liking. */
#include "som.h"

/* A player's button setup: pairs of buttons that change places. */
enum {
    SWAP_LEFT_RIGHT = 0x01,
    SWAP_UP_DOWN = 0x02,
    SWAP_Y_A = 0x04,
    SWAP_B_X = 0x08,
    SWAP_A_X = 0x10,
    SWAP_B_Y = 0x20,
    SWAP_YX = 0x40,
    SWAP_BA = 0x80
};
/* In the high byte of a pad B is bit 7 and Y bit 6; in the low byte A is bit 7 and X bit 6. */
enum {
    UPPER_BUTTON = 0x80,
    LOWER_BUTTON = 0x40,
    BOTH_BUTTONS = 0xC0,
    LEFT_RIGHT = 0x03,
    UP_DOWN = 0x0C
};
enum { L_R_START_SELECT = 0x3030 };

/* The buttons of one pad in one byte: B, Y, Select and Start of the high byte moved
   down beside A, X, L and R of the low one. The directions fall out. */
static void pack_pad(u32 to, u32 high, u32 low)
{
    u8 buttons = rd8(high) >> 4;
    wr8(to, buttons | rd8(low));
}

/* Adds the buttons that were not down a frame ago to those waiting to be looked at. */
static void add_new_buttons(u32 waiting, u32 now, u32 before)
{
    u8 held = rd8(now);
    u8 changed = held ^ rd8(before);
    u8 pressed = changed & rd8(now);
    wr8(waiting, pressed | rd8(waiting));
}

/*
 * @routine C0:939F ScreenReadPadsFar
 * WHAT IT DOES: Reads the pads for code in other banks.
 * HOW: Sets the direct page and the data bank to 0 for the time of the call.
 * WAITS: as reading the pads does.
 * Entry: y only handed on. Exit: as from reading the pads.
 */
struct r_a16_y8 ScreenReadPadsFar(u8 y)
{
    return ScreenReadPads(y);
}

/*
 * @routine C0:93B3 BootRestartFromPads
 * WHAT IT DOES: Starts the game again after L, R, Start and Select were held together.
 * HOW: Goes to the program's start and does not come back.
 * WAITS: no.
 * Entry: nothing. Exit: does not return.
 */
void BootRestartFromPads(void)
{
    SpriteDoorRestartFirst();
}

/*
 * @routine C0:93B9 ScreenReadPads
 * WHAT IT DOES: Reads the three pads and notes which buttons have newly been pressed.
 * HOW: The words are at $42, $44 and $46. One with any of its four lowest bits
 * set comes from no pad and is emptied. L, R, Start and Select held on any of
 * them start the game again. The buttons are turned round to each player's
 * setup, packed to a byte a pad, compared with the frame before at $E9, and
 * the new ones added to $CC, where they stay until somebody takes them.
 * WAITS: no, except where taking a third player out of the game does.
 * Entry: y only handed back. Exit: a the packed third pad with the high byte of
 * its word as it was read; y as it was left by the steps before.
 */
struct r_a16_y8 ScreenReadPads(u8 y)
{
    y = ScreenFetchPads(y);

    u16 held = rd16(pads_held);
    if (held & 0x000F) {
        wr16(pads_held, 0);
    }
    if (held != L_R_START_SELECT) {
        held = rd16(pads_held + 2);
        if (held & 0x000F) {
            wr16(pads_held + 2, 0);
        }
    }
    if (held != L_R_START_SELECT) {
        held = rd16(pads_held + 4);
        if (held & 0x000F) {
            wr16(pads_held + 4, 0);
        }
    }
    if (held == L_R_START_SELECT) {
        BootRestartFromPads();
        return (struct r_a16_y8){held, y};
    }
    y = ScreenTurnPads(y);

    pack_pad(scratch_c, pads_held + 5, pads_held + 4);
    pack_pad(scratch_b, pads_held + 3, pads_held + 2);
    pack_pad(scratch_a, pads_held + 1, pads_held);
    add_new_buttons(pads_pressed, scratch_a, pads_held_before);
    add_new_buttons(pads_pressed + 1, scratch_b, pads_held_before + 1);
    add_new_buttons(pads_pressed + 2, scratch_c, pads_held_before + 2);

    wr8(pads_held_before, rd8(scratch_a));
    wr8(pads_held_before + 1, rd8(scratch_b));
    u8 third = rd8(scratch_c);
    wr8(pads_held_before + 2, third);
    return (struct r_a16_y8){W(HI(held), third), y};
}

/* Turns one pad round, if its player has a setup and any button is down. */
static u8 turn_pad(u32 setup_at, u32 high, u32 low, u8 y)
{
    u8 setup = rd8(setup_at);
    if (setup == 0) {
        return y;
    }
    u8 any = rd8(high);
    any |= rd8(low);
    if (any == 0) {
        return y;
    }
    u8 high_buttons = rd8(high);
    u8 low_buttons = rd8(low);
    struct r_a8_y8 turned = ScreenTurnPad(high_buttons, setup, low_buttons);
    wr8(high, turned.a);
    wr8(low, turned.y);
    return turned.y;
}

/*
 * @routine C0:9434 ScreenTurnPads
 * WHAT IT DOES: Turns the buttons of the three pads round to their players' setups.
 * HOW: The setups are at $EE to $F0; 0 leaves a pad as it is, and so does a pad
 * with nothing held.
 * WAITS: no.
 * Entry: y only handed back. Exit: y the low byte of the last pad turned, or as
 * given.
 */
u8 ScreenTurnPads(u8 y)
{
    y = turn_pad(pad_layouts, pads_held + 1, pads_held, y);
    y = turn_pad(pad_layouts + 1, pads_held + 3, pads_held + 2, y);
    return turn_pad(pad_layouts + 2, pads_held + 5, pads_held + 4, y);
}

/* True if exactly one of the two buttons A and X, or B and Y, is held. */
static bool one_of_two(u8 buttons)
{
    buttons &= BOTH_BUTTONS;
    return buttons != 0 && buttons != BOTH_BUTTONS;
}

/*
 * @routine C0:9476 ScreenTurnPad
 * WHAT IT DOES: Exchanges buttons of one pad as a setup asks.
 * HOW: The setup's bits stand for pairs that change places, one after the other:
 * B with A, Y with X, B with Y, A with X, B with X, Y with A, left with right,
 * up with down. A pair is exchanged by turning both bits over, if only one of
 * them is set. The directions are turned over if either is held, so both held
 * at once come out as neither.
 * WAITS: no.
 * Entry: a the pad's high byte, y its low byte, x the setup. Exit: a and y the
 * two bytes turned round.
 */
struct r_a8_y8 ScreenTurnPad(u8 a, u8 x, u8 y)
{
    u8 setup = x;
    u8 low = y;

    wr8(scratch_c, a);
    u8 between = setup & (SWAP_BA | SWAP_YX);
    if (between) {
        wr8(scratch_d, between);
        u8 differ = low ^ rd8(scratch_c);
        differ &= rd8(scratch_d);
        wr8(scratch_d, differ);
        wr8(scratch_c, differ ^ rd8(scratch_c));
        low ^= rd8(scratch_d);
    }
    if (setup & SWAP_B_Y) {
        if (one_of_two(rd8(scratch_c))) {
            wr8(scratch_c, rd8(scratch_c) ^ BOTH_BUTTONS);
        }
    }
    if (setup & SWAP_A_X) {
        if (one_of_two(low)) {
            low ^= BOTH_BUTTONS;
        }
    }
    if (setup & SWAP_B_X) {
        bool b_held = rd8(scratch_c) & UPPER_BUTTON;
        bool x_held = low & LOWER_BUTTON;
        if (b_held != x_held) {
            wr8(scratch_c, rd8(scratch_c) ^ UPPER_BUTTON);
            low ^= LOWER_BUTTON;
        }
    }
    if (setup & SWAP_Y_A) {
        bool y_held = rd8(scratch_c) & LOWER_BUTTON;
        bool a_held = low & UPPER_BUTTON;
        if (y_held != a_held) {
            wr8(scratch_c, rd8(scratch_c) ^ LOWER_BUTTON);
            low ^= UPPER_BUTTON;
        }
    }
    if (setup & SWAP_LEFT_RIGHT) {
        u8 buttons = rd8(scratch_c);
        if (buttons & LEFT_RIGHT) {
            wr8(scratch_c, buttons ^ LEFT_RIGHT);
        }
    }
    if (setup & SWAP_UP_DOWN) {
        u8 buttons = rd8(scratch_c);
        if (buttons & UP_DOWN) {
            wr8(scratch_c, buttons ^ UP_DOWN);
        }
    }
    return (struct r_a8_y8){rd8(scratch_c), low};
}

/*
 * @routine C0:951C ScreenFetchPads
 * WHAT IT DOES: Gets the words of the pads, and takes the third player out of the game
 * when there is no adapter for a third pad.
 * HOW: Without the adapter a third player at $DB is dropped: his place is
 * emptied and two bytes in his hero's record ($2C and $8C) are cleared. If the
 * other two places are empty as well, the same is done as when the first
 * player presses Start.
 * WAITS: only where the call made for the first player does.
 * Entry: y only handed on. Exit: y as the calls left it.
 */
u8 ScreenFetchPads(u8 y)
{
    struct r_a8_y8 fetched = ScreenFetchPadWords(y);
    y = fetched.y;
    if (fetched.a != 0) {
        return y;
    }
    u8 hero = rd8(player_hero_bits + 2);
    if (hero == 0) {
        return y;
    }
    wr8(player_hero_bits + 2, 0);
    hero &= 6;
    u16 record = W(hero, 0);
    wr8(object_player + record, 0);
    wr8(object_player_waits + record, 0);
    u8 others = rd8(player_hero_bits + 1);
    others |= rd8(player_hero_bits);
    if (others != 0) {
        return y;
    }
    return PartyJoinOrLeaveFar(record, 0, y, false).y;
}
