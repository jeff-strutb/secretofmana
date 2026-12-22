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

/* A controller in a player's hands. */
typedef struct Seat {
    int controller;             /* -1: none */
    u32 connection;             /* the engine's count of what was connected there */
    u16 stick;                  /* the directions the stick is held in */
    u16 at_rest;                /* what it held when it was connected; counts for nothing until it is let go */
} Seat;
static Seat seats[PLAYERS] = { { .controller = -1 }, { .controller = -1 }, { .controller = -1 } };
static u16 held[PLAYERS];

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

static u16 controller_buttons(const nshvc_input *in, Seat *seat)
{
    u16 now = 0;

    for (int i = 0; i < COUNT(bindings); i++)
        if (in->controller[seat->controller].buttons & bindings[i].on_controller)
            now |= bindings[i].button;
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
    u16 now = 0;

    for (int i = 0; i < COUNT(bindings); i++)
        if (NSHVC_KEY_HELD(in, bindings[i].key))
            now |= bindings[i].button;
    if (NSHVC_KEY_HELD(in, KEY_RIGHT_SHIFT))
        now |= BUTTON_SELECT;
    return now;
}

static u16 without_opposites(u16 buttons)
{
    if ((buttons & (BUTTON_LEFT | BUTTON_RIGHT)) == (BUTTON_LEFT | BUTTON_RIGHT))
        buttons &= (u16)~(BUTTON_LEFT | BUTTON_RIGHT);
    if ((buttons & (BUTTON_UP | BUTTON_DOWN)) == (BUTTON_UP | BUTTON_DOWN))
        buttons &= (u16)~(BUTTON_UP | BUTTON_DOWN);
    return buttons;
}

void controls_read(const nshvc_input *in)
{
    seat_controllers(in);
    for (int player = 0; player < PLAYERS; player++) {
        Seat *seat = &seats[player];
        u16 now = player == 0 ? keyboard_buttons(in) : 0;

        if (seat->controller >= 0) {
            u16 buttons = controller_buttons(in, seat);

            seat->at_rest &= buttons;
            now |= buttons & (u16)~seat->at_rest;
        }
        held[player] = without_opposites(now);
    }
}

u16 controls_held(int player) { return held[player]; }

/* The first player always has the keyboard. */
bool controls_connected(int player) { return player == 0 || seats[player].controller >= 0; }
