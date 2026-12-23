/* controls.c: keyboard, controllers and the touch screen as the pads of three players. The first has the keyboard, the touch screen and a
   controller, the other two a controller each. */
#include "input/controls.h"

#include "input/bindings.h"
#include "input/touch.h"
#include "input/typing.h"
#include "nshvc/nshvc.h"

enum { CONTROLLERS = 8, KEY_SHIFT = 0x10, KEY_FIRST_ARROW = 0x25, KEY_LAST_ARROW = 0x28, KEY_RIGHT_SHIFT = 0xA1 };

/* What every_press() remembers of one device from one update to the next. */
typedef struct Presses {
    u16 before;                 /* the buttons as it gave them last */
    u16 owed;                   /* let go and pressed again within an update: down in the next */
} Presses;

/* A controller in a player's hands. */
typedef struct Seat {
    int controller;             /* -1: none */
    u32 connection;             /* the engine's count of what was connected there */
    /* NSHVC_CTL_ bits, the directions of the stick as those of the cross */
    u16 buttons, pressed, stick;
    u16 buttons_at_rest, stick_at_rest;     /* what it held when it was connected; counts for nothing until it is let go */
    bool menu_is_start;         /* the menu button it holds is Start, until it is let go */
    Presses presses;
} Seat;
static KEEP_HERE Seat seats[PLAYERS] = { { .controller = -1 }, { .controller = -1 }, { .controller = -1 } };
static KEEP_HERE u16 held[PLAYERS];
static KEEP_HERE u16 both_held[PLAYERS]; /* the directions held before one of two opposites was left out */
static KEEP_HERE bool returns[PLAYERS];
static KEEP_HERE u16 let_go_first[PLAYERS];   /* what counts for nothing until it is let go */
static KEEP_HERE bool last_by_keyboard = true;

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

/* As the directions of the controller's cross. */
static u16 stick_directions(float x, float y, u16 before)
{
    u16 now = 0;

    if (stick_goes(-x, before & NSHVC_CTL_LEFT))
        now |= NSHVC_CTL_LEFT;
    if (stick_goes(x, before & NSHVC_CTL_RIGHT))
        now |= NSHVC_CTL_RIGHT;
    if (stick_goes(-y, before & NSHVC_CTL_UP))
        now |= NSHVC_CTL_UP;
    if (stick_goes(y, before & NSHVC_CTL_DOWN))
        now |= NSHVC_CTL_DOWN;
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

static void read_controller(const nshvc_input *in, Seat *seat)
{
    seat->pressed = in->controller[seat->controller].pressed;
    seat->buttons = in->controller[seat->controller].buttons;
    seat->stick = stick_directions(in->controller[seat->controller].lx, in->controller[seat->controller].ly, seat->stick);
    seat->buttons_at_rest &= seat->buttons & (u16)~seat->pressed;
    seat->stick_at_rest &= seat->stick;
}

static u16 buttons_down(const Seat *seat) { return seat->buttons & (u16)~seat->buttons_at_rest; }
static u16 stick_down(const Seat *seat) { return seat->stick & (u16)~seat->stick_at_rest; }

/* What some of the player's buttons on his controller are in the game. */
static u16 bound_to(int player, u16 on_controller)
{
    u16 now = 0;

    for (int i = 0; i < BUTTONS; i++)
        if (on_controller & binding_on_controller(player, all_buttons[i]))
            now |= all_buttons[i];
    return now;
}

/* The stick steers, whatever the cross is bound to. */
static u16 steered(u16 stick)
{
    return (stick & NSHVC_CTL_LEFT ? BUTTON_LEFT : 0) | (stick & NSHVC_CTL_RIGHT ? BUTTON_RIGHT : 0)
        | (stick & NSHVC_CTL_UP ? BUTTON_UP : 0) | (stick & NSHVC_CTL_DOWN ? BUTTON_DOWN : 0);
}

static u16 controller_buttons(int player, Seat *seat)
{
    u16 down = bound_to(player, buttons_down(seat)) | steered(stick_down(seat)) | (seat->menu_is_start ? BUTTON_START : 0);

    if (!(seat->buttons & NSHVC_CTL_MENU))
        seat->menu_is_start = false;        /* only now, so that the shortest tap is seen once */
    return every_press(down, bound_to(player, seat->pressed), &seat->presses);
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
                if (seat->connection != 0) {    /* 0: it was there from the start of a recorded run */
                    read_controller(in, seat);
                    seat->buttons_at_rest = seat->buttons;
                    seat->stick_at_rest = seat->stick;
                }
            }
        }
    }
}

/* While a name is typed only the arrows are buttons. A key held as that ends counts for nothing until it is let go. */
static u16 typed_keys(u16 down, u16 pressed)
{
    static KEEP_HERE u16 typed;

    typed &= down;
    for (int i = 0; typing_now() && i < BUTTONS; i++) {
        const u8 key = binding_key(all_buttons[i]);

        if (key < KEY_FIRST_ARROW || key > KEY_LAST_ARROW)
            typed |= (down | pressed) & all_buttons[i];
    }
    return typed;
}

static u16 keyboard_buttons(const nshvc_input *in)
{
    static KEEP_HERE Presses presses;
    u16 down = 0, pressed = 0;

    for (int i = 0; i < BUTTONS; i++) {
        u8 key = binding_key(all_buttons[i]);

        if (NSHVC_KEY_HELD(in, key) || (key == KEY_SHIFT && NSHVC_KEY_HELD(in, KEY_RIGHT_SHIFT)))
            down |= all_buttons[i];
        if (NSHVC_KEY_PRESSED(in, key) || (key == KEY_SHIFT && NSHVC_KEY_PRESSED(in, KEY_RIGHT_SHIFT)))
            pressed |= all_buttons[i];
    }

    const u16 typed = typed_keys(down, pressed);

    return every_press(down & (u16)~typed, pressed & (u16)~typed, &presses);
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

/* The device the first player uses: a controller only while he has one. */
static void note_device(const nshvc_input *in, u16 on_controller_before)
{
    u32 keys = 0;

    for (int i = 0; i < COUNT(in->keys_pressed); i++)
        keys |= in->keys_pressed[i];
    if ((keys != 0 && nshvc_display_info().keyboard) || controls_on_controller(0) & (u16)~on_controller_before)
        touch_put_away();               /* a screen's own keyboard is touched too */
    if (keys != 0 || seats[0].controller < 0)
        last_by_keyboard = true;
    else if (controls_on_controller(0) & (u16)~on_controller_before)
        last_by_keyboard = false;
}

void controls_read(const nshvc_input *in)
{
    u16 on_controller_before = controls_on_controller(0);

    seat_controllers(in);
    touch_read(in);
    for (int player = 0; player < PLAYERS; player++) {
        Seat *seat = &seats[player];
        u16 now = player == 0 ? keyboard_buttons(in) | touch_held() : 0;

        if (seat->controller >= 0) {
            read_controller(in, seat);
            now |= controller_buttons(player, seat);
        }
        let_go_first[player] &= now;
        now &= (u16)~let_go_first[player];

        u16 before = held[player], both_before = both_held[player];

        both_held[player] = now;
        now = without_opposites(now, BUTTON_LEFT | BUTTON_RIGHT, before, both_before);
        held[player] = without_opposites(now, BUTTON_UP | BUTTON_DOWN, before, both_before);
        returns[player] = (held[player] & (u16)~before & both_before) != 0;
    }
    note_device(in, on_controller_before);
}

u16 controls_held(int player) { return held[player]; }

bool controls_direction_returns(int player) { return returns[player]; }

/* The first player always has the keyboard or the touch screen. */
bool controls_connected(int player) { return player == 0 || seats[player].controller >= 0; }

/* A phone or tablet counts a controller alone, as does any other screen that is touched and has no keys. */
bool controls_can_be_set(int player)
{
    return seats[player].controller >= 0 || !(TOUCH_DEVICE || (touch_shown() && !nshvc_display_info().keyboard));
}

int controls_controller(int player) { return seats[player].controller; }

u16 controls_on_controller(int player)
{
    const Seat *seat = &seats[player];

    return seat->controller < 0 ? 0 : buttons_down(seat) | seat->pressed | stick_down(seat);
}

u16 controls_pressed_on_controller(int player) { return seats[player].controller < 0 ? 0 : seats[player].pressed; }

bool controls_last_by_keyboard(void) { return last_by_keyboard; }

void controls_let_go_first(void)
{
    for (int player = 0; player < PLAYERS; player++) {
        let_go_first[player] |= both_held[player];
        held[player] = both_held[player] = 0;
    }
}

void controls_start_while_held(int player) { seats[player].menu_is_start = true; }
