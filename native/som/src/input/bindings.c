/* bindings.c: the keys and the controllers' buttons that stand for the game's buttons, and their names. */
#include "input/bindings.h"

#include <stdio.h>
#include <string.h>

#include "nshvc/nshvc.h"
#include "pause/letters.h"

const u16 all_buttons[BUTTONS] = {
    BUTTON_B, BUTTON_Y, BUTTON_SELECT, BUTTON_START, BUTTON_UP, BUTTON_DOWN, BUTTON_LEFT, BUTTON_RIGHT, BUTTON_A, BUTTON_X,
    BUTTON_L, BUTTON_R
};

/* On a controller the console's buttons by their places. Start is on the right trigger: the menu button pauses, and lets a
   player in who does not play yet (pause/pause.c). */
#define ON_CONTROLLER \
    { NSHVC_CTL_SOUTH, NSHVC_CTL_WEST, NSHVC_CTL_BACK, NSHVC_CTL_RT, NSHVC_CTL_UP, NSHVC_CTL_DOWN, NSHVC_CTL_LEFT, \
      NSHVC_CTL_RIGHT, NSHVC_CTL_EAST, NSHVC_CTL_NORTH, NSHVC_CTL_LB, NSHVC_CTL_RB }
enum { KEY_SHIFT = 0x10, KEY_RETURN = 0x0D, KEY_LEFT = 0x25, KEY_UP, KEY_RIGHT, KEY_DOWN };
static const Bindings defaults = {
    .keys = { 'Z', 'A', KEY_SHIFT, KEY_RETURN, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, 'X', 'S', 'Q', 'W' },
    .on_controller = { ON_CONTROLLER, ON_CONTROLLER, ON_CONTROLLER }
};
static Bindings bound = {
    .keys = { 'Z', 'A', KEY_SHIFT, KEY_RETURN, KEY_UP, KEY_DOWN, KEY_LEFT, KEY_RIGHT, 'X', 'S', 'Q', 'W' },
    .on_controller = { ON_CONTROLLER, ON_CONTROLLER, ON_CONTROLLER }
};

static int place_of(u16 button)
{
    int i = 0;

    while (all_buttons[i] != button)
        i++;
    return i;
}

u8 binding_key(u16 button) { return bound.keys[place_of(button)]; }
u16 binding_on_controller(int player, u16 button) { return bound.on_controller[player][place_of(button)]; }

void binding_take_key(u16 button, int key)
{
    u8 *own = &bound.keys[place_of(button)];

    for (int i = 0; i < BUTTONS; i++)
        if (bound.keys[i] == key)
            bound.keys[i] = *own;
    *own = (u8)key;
}

void binding_take_on_controller(int player, u16 button, u16 on_controller)
{
    u16 *own = &bound.on_controller[player][place_of(button)];

    for (int i = 0; i < BUTTONS; i++)
        if (bound.on_controller[player][i] == on_controller)
            bound.on_controller[player][i] = *own;
    *own = on_controller;
}

void bindings_set_defaults(int player)
{
    if (player == 0)
        memcpy(bound.keys, defaults.keys, sizeof bound.keys);
    memcpy(bound.on_controller[player], defaults.on_controller[player], sizeof bound.on_controller[player]);
}

/* Escape pauses, F11 and F12 are the engine's, and the system's own keys and Caps Lock do not simply go down and up. */
bool binding_key_allowed(int key)
{
    enum { ESCAPE = 0x1B, CAPS_LOCK = 0x14, SYSTEM_LEFT = 0x5B, SYSTEM_RIGHT = 0x5C, F11 = 0x7A, F12 = 0x7B };

    return key > 0 && key < 256 && key != ESCAPE && key != CAPS_LOCK && key != SYSTEM_LEFT && key != SYSTEM_RIGHT && key != F11
        && key != F12;
}

bool binding_on_controller_allowed(u16 on_controller)
{
    return on_controller != 0 && (on_controller & (on_controller - 1)) == 0 && on_controller != NSHVC_CTL_MENU;
}

const Bindings *bindings_now(void) { return &bound; }

bool bindings_take(const Bindings *b)
{
    for (int i = 0; i < BUTTONS; i++) {
        if (!binding_key_allowed(b->keys[i]))
            return false;
        for (int other = 0; other < i; other++)
            if (b->keys[other] == b->keys[i])
                return false;
        for (int player = 0; player < PLAYERS; player++) {
            if (!binding_on_controller_allowed(b->on_controller[player][i]))
                return false;
            for (int other = 0; other < i; other++)
                if (b->on_controller[player][other] == b->on_controller[player][i])
                    return false;
        }
    }
    bound = *b;
    return true;
}

/* ---- names ---- */

/* In capitals, with nothing but the letters the game has; false when none is left. */
static bool in_capitals(char *name, size_t size, const char *from)
{
    size_t length = 0;

    for (; *from != 0 && length + 1 < size; from++) {
        char letter = *from >= 'a' && *from <= 'z' ? (char)(*from - 'a' + 'A') : *from;

        if (letter >= ' ' && letter <= '~' && letter_is_there(&letter))
            name[length++] = letter;
    }
    name[length] = 0;
    return strspn(name, " ") != length;
}

/* The font has arrows. */
static const char *const arrows[] = { "←", "↑", "→", "↓" };

void binding_name_key(u16 button, char *name, size_t size)
{
    /* the keys the engine has no name for */
    static const struct { u8 key; const char *name; } others[] = {
        { 0x21, "PAGE UP" }, { 0x22, "PAGE DOWN" }, { 0x23, "END" }, { 0x24, "HOME" }, { 0x2D, "INSERT" }, { 0x2E, "DELETE" },
        { 0x6A, "PAD X" }, { 0x6B, "PAD PLUS" }, { 0x6D, "PAD MINUS" }, { 0x6E, "PAD DOT" }, { 0x6F, "PAD /" }, { 0x90, "NUM LOCK" },
        { 0xBA, "SEMICOLON" }, { 0xBB, "EQUALS" }, { 0xBC, "COMMA" }, { 0xBD, "MINUS" }, { 0xBE, "PERIOD" }, { 0xC0, "BACKQUOTE" },
        { 0xDB, "L BRACKET" }, { 0xDC, "BACKSLASH" }, { 0xDD, "R BRACKET" }, { 0xDE, "QUOTE" }
    };
    u8 key = binding_key(button);

    if (key >= KEY_LEFT && key <= KEY_DOWN) {
        snprintf(name, size, "%s", arrows[key - KEY_LEFT]);
        return;
    }
    if (in_capitals(name, size, nshvc_key_name(key)))
        return;
    for (int i = 0; i < COUNT(others); i++) {
        if (others[i].key == key) {
            snprintf(name, size, "%s", others[i].name);
            return;
        }
    }
    if (key >= 0x60 && key <= 0x69)
        snprintf(name, size, "PAD %d", key - 0x60);
    else
        snprintf(name, size, "KEY %d", key);
}

void on_controller_name(int player, u16 on_controller, char *name, size_t size)
{
    static const char *const xbox[16] = {
        "A", "B", "X", "Y", "LB", "RB", "VIEW", "MENU", "LS", "RS", "LT", "RT", "↑", "→", "↓", "←"
    };
    enum { CROSS = NSHVC_CTL_UP | NSHVC_CTL_DOWN | NSHVC_CTL_LEFT | NSHVC_CTL_RIGHT };
    int controller = controls_controller(player);
    int bit = 0;

    if (controller >= 0 && !(on_controller & CROSS) && in_capitals(name, size, nshvc_controller_label((uint32_t)controller, on_controller)))
        return;
    while (on_controller >> bit != 1)
        bit++;
    snprintf(name, size, "%s", xbox[bit]);
}

void binding_name_on_controller(int player, u16 button, char *name, size_t size)
{
    on_controller_name(player, binding_on_controller(player, button), name, size);
}
