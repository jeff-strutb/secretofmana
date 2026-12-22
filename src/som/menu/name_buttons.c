/* What the buttons do on the screen where a name is spelled. */
#include "som.h"

enum {
    LEAVE_SCREEN = 0x01,        /* menu flags, $A20A */
    NAME_LETTERS = 6,
    SOUND_REFUSED = 3,
    SOUND_NAME_DONE = 7,
    REPEAT_QUICK = 0x03,        /* values for the count of frames to the next look at the pads: */
    REPEAT_PAUSE = 0xF2,        /* it looks when the count reaches 4 */
    DIRECTIONS = 0x0F,
    CELL = VER(8, 16),          /* dots from one letter to the next, down */
    LEFT_EDGE = VER(0x13, 0x10)
};

/*
 * @routine C0:318E MenuNameAddLetter
 * WHAT IT DOES: B on the name screen: puts the letter in the frame at the end of the name.
 * HOW: Not if B was held at the last look, not past six letters, and not if the frame stands on an empty
 * place. The letter is written on the screen map, the writing place goes on by one tile and the taking
 * sound plays.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y, the sound's if it played.
 */
u16 MenuNameAddLetter(u16 y)
{
    u16 pad = MenuPadOffset();

    if ((rd8(menu_pads_held_before + 1 + pad) & 0x80) || rd8(name_length) == NAME_LETTERS || NameEntryPickLetter()) {
        MenuNameNothing();
        return y;
    }
    NameEntryDrawLetter();
    inc8(window_put_column);
    inc8(window_put_column);
    inc8(name_length);
    y = MenuSoundConfirm().y;
    MenuNameNothing();
    return y;
}

/*
 * @routine C0:31B5 MenuNameNothing
 * WHAT IT DOES: The common return of the letter routines.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuNameNothing(void)
{
}

/*
 * @routine C0:31B6 MenuNameSelect
 * WHAT IT DOES: Select on the name screen: takes the last letter away.
 * HOW: Only if Select was not held at the last look.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y.
 */
u16 MenuNameSelect(u16 y)
{
    u16 pad = MenuPadOffset();

    if (rd8(menu_pads_held_before + 1 + pad) & 0x20) {
        MenuNameRubOutNothing();
        return y;
    }
    return MenuNameRubOut(y);
}

/*
 * @routine C0:31C2 MenuNameY
 * WHAT IT DOES: Y on the name screen: takes the last letter away.
 * HOW: Only if Y was not held at the last look.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y.
 */
u16 MenuNameY(u16 y)
{
    u16 pad = MenuPadOffset();

    if (rd8(menu_pads_held_before + 1 + pad) & 0x40) {
        MenuNameRubOutNothing();
        return y;
    }
    return MenuNameRubOut(y);
}

/*
 * @routine C0:31CC MenuNameRubOut
 * WHAT IT DOES: Takes the last letter of the name away, if there is one.
 * HOW: The writing place goes back by one tile, empty tiles are written there and the cancel sound plays.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y, the sound's if it played.
 */
u16 MenuNameRubOut(u16 y)
{
    if (rd8(name_length) == 0) {
        MenuNameNothing();
        return y;
    }
    dec8(window_put_column);
    dec8(window_put_column);
    NameEntryEraseLetter();
    dec8(name_length);
    y = MenuSoundCancel().y;
    MenuNameRubOutNothing();
    return y;
}

/*
 * @routine C0:31E1 MenuNameRubOutNothing
 * WHAT IT DOES: The common return of the routines that take a letter away.
 * HOW: Returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuNameRubOutNothing(void)
{
}

/*
 * @routine C0:31E2 MenuNameDone
 * WHAT IT DOES: Start on the name screen: takes the name.
 * HOW: Not while Start is still held. With at least one letter the name is stored and compared with the
 * names of the others; if it differs a sound plays and the screen is left. An empty name, or one that is
 * taken, gives the refusing sound.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y, the sound's if one played.
 */
u16 MenuNameDone(u16 y)
{
    u16 pad = MenuPadOffset();

    if (rd8(menu_pads_held_before + 1 + pad) & 0x10) {
        return y;
    }
    if (rd8(name_length) != 0) {
        NameEntryStoreName();
        NameEntryCheckUnique();
        if (rd8(menu_count_inner) != 0) {
            y = MenuSound(SOUND_NAME_DONE).y;
            set8(menu_flags, LEAVE_SCREEN);
            return y;
        }
    }
    return MenuSound(SOUND_REFUSED).y;
}

/*
 * @routine C0:3210 MenuNameLeftOrUp
 * WHAT IT DOES: American version: left on the name screen, the frame goes one letter to the left.
 * Japanese version: up, the frame goes one line up.
 * HOW: Sets the pause before the direction repeats, moves the frame, and from the first place goes round
 * to the last.
 * WAITS: no.
 * Entry: nothing. Exit: Y as the drawing leaves it.
 */
u16 MenuNameLeftOrUp(void)
{
    u8 place;

    MenuNameRepeatPause();
#if JP
    place = (u8)(rd8(menu_sprite_y) - CELL);
    if (place < 0x48) {
        place = 0xC8;
    }
    return MenuNameFrameToLine(place);
#else
    place = (u8)(rd8(menu_sprite_x) - CELL);
    if (place < LEFT_EDGE) {
        place = 0xDB;
    }
    return MenuNameFrameToColumn(place);
#endif
}

#if JP
/*
 * @routine_jp C0:35BD MenuNameDown
 * WHAT IT DOES: Down on the name screen: the frame goes one line down.
 * HOW: Sets the pause before the direction repeats; from the last line it goes round to the first.
 * WAITS: no.
 * Entry: nothing. Exit: Y as the drawing leaves it.
 */
u16 MenuNameDown(void)
{
    u8 line;

    MenuNameRepeatPause();
    line = (u8)(rd8(menu_sprite_y) + CELL);
    if (line >= 0xD0) {
        line = 0x48;
    }
    return MenuNameFrameToLine(line);
}

/*
 * @routine_jp C0:35CC MenuNameFrameToLine
 * WHAT IT DOES: Puts the frame on a line and plays the cursor's sound.
 * HOW: Stores the line and draws the frame.
 * WAITS: no.
 * Entry: the line. Exit: the sound's Y.
 */
u16 MenuNameFrameToLine(u8 line)
{
    wr8(menu_sprite_y, line);
    (void)NameEntryPlaceFrame();
    return MenuSoundCursor();
}

/*
 * @routine_jp C0:35D7 MenuNameLeft
 * WHAT IT DOES: Left on the name screen: the frame goes one letter to the left.
 * HOW: Sets the pause before the direction repeats; from the first column it goes round to the last.
 * WAITS: no.
 * Entry: nothing. Exit: Y as the drawing leaves it.
 */
u16 MenuNameLeft(void)
{
    u8 column;

    MenuNameRepeatPause();
    column = (u8)(rd8(menu_sprite_x) - 8);
    if (column < LEFT_EDGE) {
        column = 0xD8;
    }
    return MenuNameFrameToColumn(column);
}
#endif

/*
 * @routine C0:3221 MenuNameRight
 * WHAT IT DOES: Right on the name screen: the frame goes one letter to the right.
 * HOW: Sets the pause before the direction repeats; from the last column it goes round to the first.
 * WAITS: no.
 * Entry: nothing. Exit: Y as the drawing leaves it.
 */
u16 MenuNameRight(void)
{
    u8 column;

    MenuNameRepeatPause();
    column = (u8)(rd8(menu_sprite_x) + 8);
    if (column >= 0xE0) {
        column = LEFT_EDGE;
    }
    return MenuNameFrameToColumn(column);
}

/*
 * @routine C0:3230 MenuNameFrameToColumn
 * WHAT IT DOES: Puts the frame on a column and plays the cursor's sound.
 * HOW: Stores the column and draws the frame. With up or down held as well there is no sound here.
 * WAITS: no.
 * Entry: the column. Exit: Y as the last routine leaves it.
 */
u16 MenuNameFrameToColumn(u8 column)
{
    u16 pad, y;

    wr8(menu_sprite_x, column);
    y = NameEntryPlaceFrame();
    pad = MenuPadOffset();
    if (!(rd8(DP(pads_held + 1, pad)) & 0x0C)) {
        y = MenuSoundCursor();
    }
    return y;
}

/*
 * @routine C0:3244 MenuNameNoButton
 * WHAT IT DOES: On the name screen with no button held: the next look at the pads is in the next frame.
 * HOW: Sets the count of frames one short of the value at which the pads are looked at.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuNameNoButton(void)
{
    wr8(menu_pad_wait, REPEAT_QUICK);
}

/*
 * @routine C0:324A MenuNameRepeatPause
 * WHAT IT DOES: Makes the first step of a held direction wait longer before the next.
 * HOW: If no direction was held at the last look, the count of frames starts 18 short of the next look.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuNameRepeatPause(void)
{
    u16 pad = MenuPadOffset();

    if (!(rd8(menu_pads_held_before + 1 + pad) & DIRECTIONS)) {
        wr8(menu_pad_wait, REPEAT_PAUSE);
    }
}
