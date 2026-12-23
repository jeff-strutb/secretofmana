/* The pads: reading them once a frame, and turning the buttons round to each player's liking. */
#include "engine/pads.h"

#include "engine/players.h"
#include "input/told.h"
#include "sprite/unpacker.h"
#include "system/state.h"
#include "system/step.h"

/* A player's layout, g.pad_layouts: pairs of buttons that change places. */
enum {
    SWAP_LEFT_RIGHT = 0x01, SWAP_UP_DOWN = 0x02, SWAP_Y_A = 0x04, SWAP_B_X = 0x08, SWAP_A_X = 0x10, SWAP_B_Y = 0x20,
    SWAP_Y_X = 0x40, SWAP_B_A = 0x80
};
enum { DIRECTIONS_HELD = BUTTON_LEFT | BUTTON_RIGHT | BUTTON_UP | BUTTON_DOWN };
enum { START_AGAIN = BUTTON_L | BUTTON_R | BUTTON_START | BUTTON_SELECT };

/* If just one of the two buttons is held, the other one is instead. */
static u16 change_places(u16 held, u16 one, u16 other)
{
    bool first = held & one;
    bool second = held & other;

    return first != second ? held ^ (one | other) : held;
}

/*
 * @routine C0:9476 ScreenTurnPad
 * @routine C0:9434 ScreenTurnPads
 * WHAT IT DOES: Exchanges the buttons of one player as his layout asks, one pair after the other.
 */
static u16 ScreenTurnPad(u16 held, u8 layout)
{
    static const struct { u8 swap; u16 one, other; } pairs[] = {
        { SWAP_B_A, BUTTON_B, BUTTON_A },
        { SWAP_Y_X, BUTTON_Y, BUTTON_X },
        { SWAP_B_Y, BUTTON_B, BUTTON_Y },
        { SWAP_A_X, BUTTON_A, BUTTON_X },
        { SWAP_B_X, BUTTON_B, BUTTON_X },
        { SWAP_Y_A, BUTTON_Y, BUTTON_A },
        { SWAP_LEFT_RIGHT, BUTTON_LEFT, BUTTON_RIGHT },
        { SWAP_UP_DOWN, BUTTON_UP, BUTTON_DOWN }
    };

    for (int i = 0; i < COUNT(pairs); i++)
        if (layout & pairs[i].swap)
            held = change_places(held, pairs[i].one, pairs[i].other);
    return held;
}

u16 pad_button_for(int player, u16 button)
{
    u16 pressed = 1;

    while (ScreenTurnPad(pressed, g.pad_setups_chosen[player]) != button)
        pressed <<= 1;
    return pressed;
}

/*
 * @routine C0:951C ScreenFetchPads
 * WHAT IT DOES: Takes over what the players hold. A third player whose controller has been taken away is out of the game, and if
 * nobody else plays, the first one joins as if he had pressed Start.
 */
static void ScreenFetchPads(void)
{
    enum { THIRD = 2 };
    u8 hero = g.player_hero_bits[THIRD];

    for (int player = 0; player < PLAYERS; player++)
        g.pads_held[player] = told_held(player);
    if (told_flag(THIRD, TOLD_THERE) || hero == 0)
        return;
    g.player_hero_bits[THIRD] = 0;
    /* the bit of a hero, 1, 2 or 4, and half of it his number */
    Actor *left = &g.actors[(hero & 6) / 2];
    left->player = 0;
    left->player_waits = 0;
    if (g.player_hero_bits[0] == 0 && g.player_hero_bits[1] == 0)
        PartyJoinOrLeave(0);
}

/*
 * @routine C0:93B9 ScreenReadPads
 * @routine C0:939F ScreenReadPadsFar
 * @routine C0:8000 MenuReadPadsDoor
 * @routine C0:93B3 BootRestartFromPads
 * WHAT IT DOES: Reads the three pads and notes which buttons have newly been pressed. Those stay until somebody takes them.
 * L, R, Start and Select held by one player, and nothing else, start the game again. In a network game nobody may take it from the others.
 */
void ScreenReadPads(void)
{
    ScreenFetchPads();
    for (int player = 0; player < PLAYERS; player++) {
        if (g.pads_held[player] == START_AGAIN && !game_in_net()) {
            BootTitleFirst();
            return;
        }
    }
    for (int player = 0; player < PLAYERS; player++) {
        u16 held = ScreenTurnPad(g.pads_held[player], g.pad_layouts[player]);

        g.pads_held[player] = held;
        g.pads_pressed[player] |= held & (u16)~(g.pads_held_before[player] | DIRECTIONS_HELD);
        g.pads_held_before[player] = held;
    }
}

/*
 * @routine C0:87E0 FlightReadPads
 * WHAT IT DOES: Reads the pads while flying, and lets the player who leads the party steer, whichever pad he has.
 * HOW: What he has newly pressed is kept in the first player's place; it goes back to his own before the reading, so that nothing
 * not yet taken is lost.
 */
void FlightReadPads(void)
{
    int leader = g.led_hero->player - 1;        /* 0 to 2; the boy, when nobody leads him, counts as the first player's */

    if (leader > 0)
        g.pads_pressed[leader] = g.pads_pressed[0];
    ScreenReadPads();
    leader = g.led_hero->player - 1;
    if (leader > 0) {
        g.pads_pressed[0] = g.pads_pressed[leader];
        g.pads_held[0] = g.pads_held[leader];
    }
}
