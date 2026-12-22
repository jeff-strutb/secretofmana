/* controls.c: keyboard and controllers as the pads of three players. The first has the keyboard and a controller, the other two a
   controller each. */
#include "input/controls.h"

#include "nshvc/nshvc.h"

enum { CONTROLLERS = 8, KEY_RIGHT_SHIFT = 0xA1 };

/* The console's buttons on the keyboard, and on a controller by their places. */
static const struct { u16 button; u8 key; u16 on_controller; } bindings[] = {
    { BUTTON_B, 'Z', NSHVC_CTL_SOUTH },
    { BUTTON_Y, 'A', NSHVC_CTL_WEST },
    { BUTTON_SELECT, 0x10 /* shift */, NSHVC_CTL_BACK },
    { BUTTON_START, 0x0D /* return */, NSHVC_CTL_MENU },
    { BUTTON_UP, 0x26, NSHVC_CTL_UP },
    { BUTTON_DOWN, 0x28, NSHVC_CTL_DOWN },
    { BUTTON_LEFT, 0x25, NSHVC_CTL_LEFT },
    { BUTTON_RIGHT, 0x27, NSHVC_CTL_RIGHT },
    { BUTTON_A, 'X', NSHVC_CTL_EAST },
    { BUTTON_X, 'S', NSHVC_CTL_NORTH },
    { BUTTON_L, 'Q', NSHVC_CTL_LB },
    { BUTTON_R, 'W', NSHVC_CTL_RB }
};

/* What every_press() remembers of one device from one update to the next. */
typedef struct Presses {
    u16 before;                 /* the buttons as it gave them last */
    u16 owed;                   /* let go and pressed again within an update: down in the next */
} Presses;

/* A controller in a player's hands. */
typedef struct Seat {
    int controller;             /* -1: none */
    u32 connection;             /* the engine's count of what was connected there */
    u16 stick;                  /* the directions the stick is held in */
    u16 at_rest;                /* what it held when it was connected; counts for nothing until it is let go */
    Presses presses;
} Seat;
static Seat seats[PLAYERS] = { { .controller = -1 }, { .controller = -1 }, { .controller = -1 } };
static u16 held[PLAYERS];
static u16 both_held[PLAYERS];      /* the directions held before one of two opposites was left out */
static bool returns[PLAYERS];

static bool still_there(const nshvc_input *in, const Seat *seat)
{
    return in->controller[seat->controller].on && in->controller[seat->controller].seq == seat->connection;
}

static bool has_seat(int controller)
{
    for (int player = 0; player < PLAYERS; player++)
        if (seats[player].controller == controller)
            return true;
    return false;
}

/* A direction of the stick begins half way over and ends a third of the way back, so that it does not flicker there. */
static bool stick_goes(float value, bool before) { return value > (before ? 0.35f : 0.5f); }

static u16 stick_directions(float x, float y, u16 before)
{
    u16 now = 0;

    if (stick_goes(-x, before & BUTTON_LEFT))
        now |= BUTTON_LEFT;
    if (stick_goes(x, before & BUTTON_RIGHT))
        now |= BUTTON_RIGHT;
    if (stick_goes(-y, before & BUTTON_UP))
        now |= BUTTON_UP;
    if (stick_goes(y, before & BUTTON_DOWN))
        now |= BUTTON_DOWN;
    return now;
}

/*
 * A device's buttons, so that every press can be seen, however short: a button counts when it is down, and also when it was
 * pressed since the last update and is up again already. One that was let go and pressed again between two updates is up for
 * this one, and the press counts in the next.
 */
static u16 every_press(u16 down, u16 pressed, Presses *presses)
{
    u16 again = pressed & presses->before;

    presses->before = (u16)((down | pressed | presses->owed) & ~again);
    presses->owed = again;
    return presses->before;
}

static u16 on_controller(u16 buttons)
{
    u16 now = 0;

    for (int i = 0; i < COUNT(bindings); i++)
        if (buttons & bindings[i].on_controller)
            now |= bindings[i].button;
    return now;
}

static u16 controller_buttons(const nshvc_input *in, Seat *seat)
{
    u16 now = on_controller(in->controller[seat->controller].buttons);

    seat->stick = stick_directions(in->controller[seat->controller].lx, in->controller[seat->controller].ly, seat->stick);
    return now | seat->stick;
}

/* Who has let go of his controller loses it; one that is new goes to the first player without any. */
static void seat_controllers(const nshvc_input *in)
{
    for (int player = 0; player < PLAYERS; player++)
        if (seats[player].controller >= 0 && !still_there(in, &seats[player]))
            seats[player].controller = -1;

    for (int player = 0; player < PLAYERS; player++) {
        Seat *seat = &seats[player];

        for (int c = 0; c < CONTROLLERS && seat->controller < 0; c++) {
            if (in->controller[c].on && !has_seat(c)) {
                *seat = (Seat){ .controller = c, .connection = in->controller[c].seq };
                if (seat->connection != 0)      /* 0: it was there from the start of a recorded run */
                    seat->at_rest = controller_buttons(in, seat);
            }
        }
    }
}

static u16 keyboard_buttons(const nshvc_input *in)
{
    static Presses presses;
    u16 down = 0, pressed = 0;

    for (int i = 0; i < COUNT(bindings); i++) {
        if (NSHVC_KEY_HELD(in, bindings[i].key))
            down |= bindings[i].button;
        if (NSHVC_KEY_PRESSED(in, bindings[i].key))
            pressed |= bindings[i].button;
    }
    if (NSHVC_KEY_HELD(in, KEY_RIGHT_SHIFT))
        down |= BUTTON_SELECT;
    if (NSHVC_KEY_PRESSED(in, KEY_RIGHT_SHIFT))
        pressed |= BUTTON_SELECT;
    return every_press(down, pressed, &presses);
}

/* Of two opposite directions the one pressed last; the other counts again when that is let go. */
static u16 without_opposites(u16 buttons, u16 both, u16 buttons_before, u16 both_before)
{
    if ((buttons & both) != both)
        return buttons;

    u16 fresh = both & (u16)~both_before;
    u16 stays = fresh != 0 && fresh != both ? fresh : both & buttons_before;

    return (u16)((buttons & ~both) | (stays != both ? stays : 0));
}

void controls_read(const nshvc_input *in)
{
    seat_controllers(in);
    for (int player = 0; player < PLAYERS; player++) {
        Seat *seat = &seats[player];
        u16 now = player == 0 ? keyboard_buttons(in) : 0;

        if (seat->controller >= 0) {
            u16 buttons = controller_buttons(in, seat);
            u16 pressed = on_controller(in->controller[seat->controller].pressed);

            seat->at_rest &= buttons & (u16)~pressed;
            now |= every_press(buttons & (u16)~seat->at_rest, pressed, &seat->presses);
        }

        u16 before = held[player], both_before = both_held[player];

        both_held[player] = now;
        now = without_opposites(now, BUTTON_LEFT | BUTTON_RIGHT, before, both_before);
        held[player] = without_opposites(now, BUTTON_UP | BUTTON_DOWN, before, both_before);
        returns[player] = (held[player] & (u16)~before & both_before) != 0;
    }
}

u16 controls_held(int player) { return held[player]; }

bool controls_direction_returns(int player) { return returns[player]; }

/* The first player always has the keyboard. */
bool controls_connected(int player) { return player == 0 || seats[player].controller >= 0; }
