/* settings.c: the file of the pause menu's choices, and the window. */
#include "system/settings.h"

#include "input/bindings.h"
#include "nshvc/nshvc.h"

/* The file: its form's number, full screen, the keys, and each player's buttons, low byte first, and the touch screen's buttons, which an
   older file does not have. One of another form or length, or with
   bindings that cannot stand, is left alone, and everything is as at first. */
enum { FORM = 1, HEAD = 2, OLDER_SIZE = HEAD + BUTTONS + PLAYERS * BUTTONS * 2, FILE_SIZE = OLDER_SIZE + 1 };
static const char FILE_NAME[] = "options";

static bool full_screen = true;
static bool console_buttons;

void settings_save(void)
{
    const Bindings *b = bindings_now();
    u8 file[FILE_SIZE] = { FORM, full_screen };
    u8 *to = file + HEAD;

    for (int i = 0; i < BUTTONS; i++)
        *to++ = b->keys[i];
    for (int player = 0; player < PLAYERS; player++) {
        for (int i = 0; i < BUTTONS; i++) {
            *to++ = (u8)b->on_controller[player][i];
            *to++ = (u8)(b->on_controller[player][i] >> 8);
        }
    }
    *to = console_buttons;
    nshvc_save_write(FILE_NAME, file, sizeof file);
}

static void load(void)
{
    u8 file[FILE_SIZE + 1];
    const u8 *from = file + HEAD;
    Bindings b;
    int size = (int)nshvc_save_read(FILE_NAME, file, sizeof file);

    if ((size != FILE_SIZE && size != OLDER_SIZE) || file[0] != FORM)
        return;
    for (int i = 0; i < BUTTONS; i++)
        b.keys[i] = *from++;
    for (int player = 0; player < PLAYERS; player++) {
        for (int i = 0; i < BUTTONS; i++, from += 2)
            b.on_controller[player][i] = (u16)(from[0] | from[1] << 8);
    }
    if (!bindings_take(&b))
        return;
    full_screen = file[1] != 0;
    console_buttons = size == FILE_SIZE && *from != 0;
}

void settings_open(void)
{
    load();
    if (full_screen_offered() && full_screen_on() != full_screen)
        nshvc_full_screen(full_screen);
}

bool full_screen_offered(void) { return nshvc_display_info().full_screen_switch; }
bool full_screen_on(void) { return nshvc_display_info().full_screen; }

void full_screen_set(bool on)
{
    if (!full_screen_offered())
        return;
    nshvc_full_screen(on);
    full_screen = on;
    settings_save();
}

void full_screen_update(void)
{
    if (full_screen_offered() && full_screen_on() != full_screen) {
        full_screen = !full_screen;
        settings_save();
    }
}

bool console_buttons_on(void) { return console_buttons; }

void console_buttons_set(bool on)
{
    console_buttons = on;
    settings_save();
}
