/* menu_choice.c: the choice of a menu screen that is lit up. */
#include "menu/menu_choice.h"

#include "data/data.h"
#include "menu/menu_screens.h"
#include "menu/text_choice.h"
#include "system/state.h"
#include "video/video.h"

enum { PALETTE_BITS = 0x1C00, LIT_PALETTE = 0x1800, PLAIN_PALETTE = 0 };
enum { MAP_COLUMNS = 32 };

/* Gives the box round the choice, frame and all, another palette. */
static void colour_choice(u16 palette)
{
    int cell = g.choice_windows[g.menu_choice].cell;
    int rows = g.choice_windows[g.menu_choice].rows + 2;
    int columns = g.choice_windows[g.menu_choice].columns + 2;

    for (int row = 0; row < rows; row++) {
        u16 *word = &g.menu_tilemap[cell + row * MAP_COLUMNS];

        for (int column = 0; column < columns; column++)
            word[column] = (u16)((word[column] & ~PALETTE_BITS) | palette);
    }
    g.menu_map_changed = true;
}

/*
 * @routine C7:57E1 MenuColorChoice
 * WHAT IT DOES: Changes the colours of the box round the choice, with the cursor's sound except on the
 * controller screen.
 */
static void colour_choice_aloud(u16 palette)
{
    colour_choice(palette);
    if (g.menu_screen != MENU_SCREEN_CONTROLLER_EDIT)
        MenuSoundCursor();
}

/*
 * @routine C7:57D5 MenuUnmarkChoice
 * WHAT IT DOES: Gives the choice on the screen its plain colours back.
 */
void MenuUnmarkChoice(void)
{
    colour_choice_aloud(PLAIN_PALETTE);
}

/*
 * @routine C7:57DC MenuMarkChoice
 * WHAT IT DOES: Lights up the choice on the screen.
 */
void MenuMarkChoice(void)
{
    colour_choice_aloud(LIT_PALETTE);
}

void MenuGoToChoice(int choice)
{
    MenuUnmarkChoice();
    g.menu_choice = (u8)choice;
    MenuMarkChoice();
}

/* The same without a sound. The original changed the screen's number for a moment to have it so. */
void MenuMarkChoiceQuietly(void)
{
    colour_choice(LIT_PALETTE);
}

/*
 * @routine C7:595C MenuSetLitColors
 * WHAT IT DOES: Sets the three colours of the choice that is lit up.
 */
void MenuSetLitColors(void)
{
    enum { LIT_COLOUR = 0x19, LIT_ENTRY = 8 };      /* the ninth palette of the table */
    u16 colours[3];

    for (int i = 0; i < 3; i++)
        colours[i] = data.menu_colors[LIT_ENTRY * 3 + i];
    video_colours(LIT_COLOUR, 3, colours);
}
