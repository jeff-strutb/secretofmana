/* What the buttons do on each menu screen. */
#include "som.h"

enum {
    /* menu flags, $A20A */
    LEAVE_SCREEN = 0x01, SEND_TILE_MAP = 0x02, GRID_ACTIVE = 0x40,
    /* menu state, $A212 */
    SKILLS_STARTED = 0x08, CHARGE_CHOICE = 0x20, COLOR_CHANGED = 0x80,
    /* screens */
    GAME_SELECT = 0, CONTROLLER_EDIT = 6, MAGIC_SKILL = 8, WEAPON_SKILL = 9, SAVE_CONFIRM = 10,
    /* the pad's first byte: A, X, L, R; its second: B, Y, Select, Start, the directions */
    HELD_A_X = 0xC0, HELD_Y = 0x40, HELD_BUTTONS = 0xF0, HELD_LEFT = 0x02, HELD_RIGHT = 0x01,
    FILES_ALL_EMPTY = 0xFF
};

/* Whether B, Y, Select, Start or a direction has changed since the last look. */
static bool pad_changed(void)
{
    u16 pad = MenuPadOffset();
    u8 held = rd8(DP(pads_held + 1, pad));
    return held != rd8(menu_pads_held_before + 1 + pad);
}

/* Whether A, X or Y is held, which on the window edit screen means a color is being mixed. */
static bool mixing_color(void)
{
    u16 pad = MenuPadOffset();
    if (rd8(DP(pads_held, pad)) & HELD_A_X) {
        return true;
    }
    return (rd8(DP(pads_held + 1, pad)) & HELD_Y) != 0;
}

/*
 * @routine C0:2B06 MenuButtons
 * WHAT IT DOES: Goes through the twelve buttons of the pad and does what each held one
 * is for on this screen, then keeps the pads to compare with next time.
 * HOW: The buttons are numbered at $A209 in the pad's own order: A, X, L, R, then B, Y,
 * Select, Start, up, down, left, right. If none is held at the end, the screen's routine
 * for that case runs. All three pads' six bytes are kept.
 * WAITS: as the button's routine does.
 * Entry: Y of the main loop. Exit: Y as the routines leave it.
 */
u16 MenuButtons(u16 kept)
{
    u16 pad = MenuPadOffset();
    wr8(menu_button, 0);
    for (u8 button = 0x80; button != 0x08; button >>= 1) {
        kept = MenuButtonDo(kept, (rd8(DP(pads_held, pad)) & button) == 0);
        inc8(menu_button);
    }
    for (u8 button = 0x80; button != 0; button >>= 1) {
        kept = MenuButtonDo(kept, (rd8(DP(pads_held + 1, pad)) & button) == 0);
        inc8(menu_button);
    }
    kept = MenuNoButton(pad, kept);
    for (u16 i = 0; i != 6; i++) {
        wr8(menu_pads_held_before + i, rd8(DP(pads_held, i)));
    }
    return kept;
}

/*
 * @routine C0:2B9A MenuButtonDo
 * WHAT IT DOES: Runs a held button's routine for this screen.
 * HOW: The table has eleven entries, one a screen, for each button.
 * WAITS: as the button's routine does.
 * Entry: Y of the main loop; whether the button is up. Exit: Y as the routine leaves it.
 */
u16 MenuButtonDo(u16 kept, bool is_up)
{
    if (is_up) {
        return kept;
    }
    return MenuButtonTable(MenuButtonTablePlace(), kept);
}

/*
 * @routine C0:2BA5 MenuNoButton
 * WHAT IT DOES: Runs the screen's routine for a pad with nothing held.
 * HOW: A table with an entry a screen.
 * WAITS: as that routine does.
 * Entry: X the pad's offset, Y of the main loop. Exit: Y as the routine leaves it.
 */
u16 MenuNoButton(u16 pad, u16 kept)
{
    u8 held = rd8(DP(pads_held, pad));
    held |= rd8(DP(pads_held + 1, pad));
    if (held != 0) {
        return kept;
    }
    return MenuNoButtonTable((u8)(rd8(menu_screen) << 1), kept);
}

/*
 * @routine C0:2BBA MenuColorMix
 * WHAT IT DOES: Window edit: makes one part of the color weaker with left, stronger with right.
 * HOW: The parts are three bytes. Only right marks the color as changed.
 * WAITS: as the sound program's door does.
 * Entry: Y the part, 0 to 2. Exit: Y as the last step leaves it.
 */
u16 MenuColorMix(u16 part)
{
    u16 pad = MenuPadOffset();
    if (rd8(DP(pads_held + 1, pad)) & HELD_LEFT) {
        part = MenuColorPartDown(part);
    }
    if (rd8(DP(pads_held + 1, pad)) & HELD_RIGHT) {
        part = MenuColorPartUp(part);
        set8(menu_state, COLOR_CHANGED);
    }
    return part;
}

/*
 * @routine C0:2BD9 MenuReadPads
 * WHAT IT DOES: Reads the pads.
 * HOW: Waits for the hardware to finish, then uses the game's own pad routine, which
 * works with 8-bit indexes.
 * WAITS: for the pads' automatic reading to end.
 * Entry: Y's low byte. Exit: Y as the pad routine leaves it.
 */
u16 MenuReadPads(u8 kept)
{
    while (rd8(HVBJOY) & 0x01) { }
    return MenuReadPadsDoor(kept).y;
}

/*
 * @routine C0:2BEA MenuWindowEditA
 * WHAT IT DOES: A held on the window edit screen: the first part of the color is mixed.
 * HOW: Names the part to the shared routine.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: Y as the mixing leaves it.
 */
u16 MenuWindowEditA(void)
{
    return MenuWindowEditPart(0);
}

/*
 * @routine C0:2BEF MenuWindowEditX
 * WHAT IT DOES: X held on the window edit screen: the third part of the color is mixed.
 * HOW: Names the part to the shared routine.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: Y as the mixing leaves it.
 */
u16 MenuWindowEditX(void)
{
    return MenuWindowEditPart(2);
}

/*
 * @routine C0:2BF4 MenuWindowEditY
 * WHAT IT DOES: Y held on the window edit screen: the second part of the color is mixed.
 * HOW: Names the part to the shared routine.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: Y as the mixing leaves it.
 */
u16 MenuWindowEditY(void)
{
    return MenuWindowEditPart(1);
}

/*
 * @routine C0:2BF7 MenuWindowEditPart
 * WHAT IT DOES: Mixes one part of the color; the end the three buttons share.
 * HOW: A call.
 * WAITS: as the sound program's door does.
 * Entry: Y the part. Exit: Y as the mixing leaves it.
 */
u16 MenuWindowEditPart(u16 part)
{
    return MenuColorMix(part);
}

/*
 * @routine C0:2BFB MenuWindowEditSet
 * WHAT IT DOES: B or Start on the window edit screen: closes it.
 * HOW: Acts once a press. The pads' settings are put back in place on the way out.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuWindowEditSet(void)
{
    if (pad_changed()) {
        MenuKeepSetups();
        set8(menu_flags, LEAVE_SCREEN);
    }
}

/*
 * @routine C0:2C0F MenuWindowEditCancel
 * WHAT IT DOES: Select on the window edit screen: takes the old pattern and colors back.
 * HOW: Acts once a press. If a color had been made stronger the screen stays open and
 * shows the old ones, with a sound; otherwise it closes.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the last step leaves it.
 */
u16 MenuWindowEditCancel(u16 kept)
{
    if (!pad_changed()) {
        return kept;
    }
    kept = MenuRestoreWindowSettings();
    if (rd8(menu_state) & COLOR_CHANGED) {
        (void)MenuSoundCancel();
        kept = MenuRedrawWindowSample();
        clear8(menu_state, COLOR_CHANGED);
    } else {
        set8(menu_flags, LEAVE_SCREEN);
        MenuKeepSetups();
    }
    return kept;
}

/*
 * @routine C0:2C3C MenuWindowPatternNext
 * WHAT IT DOES: Up on the window edit screen: the next of the eight window patterns.
 * HOW: Not while A, X or Y is held. The sample is drawn again.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the last step leaves it.
 */
u16 MenuWindowPatternNext(u16 kept)
{
    if (mixing_color()) {
        return kept;
    }
    wr8(window_skin, (rd8(window_skin) + 1) & 7);
    return MenuRedrawWindowSample();
}

/*
 * @routine C0:2C59 MenuWindowPatternBack
 * WHAT IT DOES: Down on the window edit screen: the pattern before.
 * HOW: Not while A, X or Y is held. The sample is drawn again.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the last step leaves it.
 */
u16 MenuWindowPatternBack(u16 kept)
{
    if (mixing_color()) {
        return kept;
    }
    wr8(window_skin, (rd8(window_skin) - 1) & 7);
    return MenuRedrawWindowSample();
}

/*
 * @routine C0:2C76 MenuWindowColorsBack
 * WHAT IT DOES: Left on the window edit screen: the pattern's color choice before.
 * HOW: Each pattern has a choice of its own, 0 to 7. Not while A, X or Y is held.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the last step leaves it.
 */
u16 MenuWindowColorsBack(u16 kept)
{
    if (mixing_color()) {
        return kept;
    }
    u8 pattern = rd8(window_skin);
    wr8(skin_backgrounds + pattern, (rd8(skin_backgrounds + pattern) - 1) & 7);
    return MenuRedrawWindowSample();
}

/*
 * @routine C0:2C9A MenuWindowColorsNext
 * WHAT IT DOES: Right on the window edit screen: the pattern's next color choice.
 * HOW: Each pattern has a choice of its own, 0 to 7. Not while A, X or Y is held.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the last step leaves it.
 */
u16 MenuWindowColorsNext(u16 kept)
{
    if (mixing_color()) {
        return kept;
    }
    u8 pattern = rd8(window_skin);
    wr8(skin_backgrounds + pattern, (rd8(skin_backgrounds + pattern) + 1) & 7);
    return MenuRedrawWindowSample();
}

/*
 * @routine C0:2CBE MenuFileCursorUp
 * WHAT IT DOES: Up on the game select and file screens, or Select on the first: the
 * cursor goes one choice up, from the first to the last.
 * HOW: Acts once a press and not with B, Y, Select or Start held, which rules Select
 * itself out. On the game select screen it stays put when no file has been saved. The
 * old choice is darkened and the new one lit.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the last step leaves it.
 */
u16 MenuFileCursorUp(u16 kept)
{
    u16 pad = MenuPadOffset();
    u8 held = rd8(DP(pads_held + 1, pad));
    bool moves = held != rd8(menu_pads_held_before + 1 + pad) && !(held & HELD_BUTTONS);
    if (moves && rd8(menu_screen) == GAME_SELECT) {
        moves = rd8(save_bad_copies) != FILES_ALL_EMPTY;
    }
    if (moves) {
        kept = MenuUnmarkChoice(kept);
        u8 choice = (u8)(rd8(menu_choice) - 1);
        if (choice == 0xFF) {
            choice = (u8)(rd8(menu_choice_count) - 1);
        }
        wr8(menu_choice, choice);
        kept = MenuMarkChoice(kept);
    }
    MenuFileCursorNothing();
    return kept;
}

/*
 * @routine C0:2CF2 MenuFileCursorNothing
 * WHAT IT DOES: Nothing; the return the two cursor routines around it share.
 * HOW: An empty routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFileCursorNothing(void)
{
}

/*
 * @routine C0:2CF3 MenuFileCursorDown
 * WHAT IT DOES: Down on the game select and file screens: the cursor goes one choice
 * down, from the last to the first.
 * HOW: As MenuFileCursorUp.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the last step leaves it.
 */
u16 MenuFileCursorDown(u16 kept)
{
    u16 pad = MenuPadOffset();
    u8 held = rd8(DP(pads_held + 1, pad));
    if (held == rd8(menu_pads_held_before + 1 + pad)) {
        return kept;
    }
    if (held & HELD_BUTTONS) {
        MenuFileCursorNothing();
        return kept;
    }
    if (rd8(menu_screen) == GAME_SELECT && rd8(save_bad_copies) == FILES_ALL_EMPTY) {
        return kept;
    }
    kept = MenuUnmarkChoice(kept);
    u8 choice = (u8)(rd8(menu_choice) + 1);
    if (choice == rd8(menu_choice_count)) {
        choice = 0;
    }
    wr8(menu_choice, choice);
    return MenuMarkChoice(kept);
}

/*
 * @routine C0:2D27 MenuGameSelectTake
 * WHAT IT DOES: B or Start on the game select screen: takes the choice, new game or file.
 * HOW: Acts once a press, of the first pad only. Makes the sound and leaves the rest to
 * the routine that knows the two.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the last step leaves it.
 */
u16 MenuGameSelectTake(u16 kept)
{
    u8 held = rd8(pads_held + 1);
    if (held == rd8(menu_pads_held_before + 1)) {
        return kept;
    }
    (void)MenuSoundConfirm();
    return SaveStartNewGame();
}

/*
 * @routine C0:2D36 MenuSkillsToMagic
 * WHAT IT DOES: R on the weapon skill screen: goes over to the magic skills.
 * HOW: The hero, character 0, has none. Each screen's cursor is kept and put back.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the sound routine leaves it.
 */
u16 MenuSkillsToMagic(u16 kept)
{
    if (rd8(menu_character) == 0) {
        return kept;
    }
    wr8(menu_next_screen, MAGIC_SKILL);
    wr8(weapon_skill_cursor, rd8(menu_choice));
    wr8(menu_choice, rd8(magic_skill_cursor));
    return MenuSkillsSwitch();
}

/*
 * @routine C0:2D50 MenuSkillsToWeapons
 * WHAT IT DOES: L on the magic skill screen: goes over to the weapon skills.
 * HOW: Each screen's cursor is kept and put back.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: Y as the sound routine leaves it.
 */
u16 MenuSkillsToWeapons(void)
{
    wr8(menu_next_screen, WEAPON_SKILL);
    wr8(magic_skill_cursor, rd8(menu_choice));
    wr8(menu_choice, rd8(weapon_skill_cursor));
    return MenuSkillsSwitch();
}

/*
 * @routine C0:2D61 MenuSkillsSwitch
 * WHAT IT DOES: Leaves one skill screen for the other; the end both ways share.
 * HOW: Makes the sound, lets the grid go and leaves the screen.
 * WAITS: as the sound program's door does.
 * Entry: nothing. Exit: Y as the sound routine leaves it.
 */
u16 MenuSkillsSwitch(void)
{
    u16 left_by_sound = MenuSoundConfirm().y;
    clear8(menu_flags, GRID_ACTIVE);
    set8(menu_flags, LEAVE_SCREEN);
    return left_by_sound;
}

/*
 * @routine C0:2D6F MenuSkillsTake
 * WHAT IT DOES: B or Start on a skill screen: the first press lights the grid's cursor,
 * the ones after it show the chosen skill's data.
 * HOW: Acts once a press. For the first one the screen's number is 6 for a moment, which
 * keeps the lighting routine from making its own sound.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the last step leaves it.
 */
u16 MenuSkillsTake(u16 kept)
{
    if (!pad_changed()) {
        return kept;
    }
    if (rd8(menu_state) & SKILLS_STARTED) {
        (void)MenuSoundConfirm();
        return MenuShowSkillData();
    }
    set8(menu_state, SKILLS_STARTED);
    if (rd8(menu_flags) & GRID_ACTIVE) {
        return kept;
    }
    u8 screen = rd8(menu_screen);
    wr8(menu_screen, CONTROLLER_EDIT);
    (void)MenuMarkChoice(kept);
    kept = MenuSoundConfirm().y;
    wr8(menu_screen, screen);
    set8(menu_flags, GRID_ACTIVE);
    return kept;
}

/*
 * @routine C0:2DAD MenuSkillsUp
 * WHAT IT DOES: Up on a skill screen: the cursor goes one row up in the grid of two columns.
 * HOW: Only once the grid is lit, and once a press. From the top it goes to the bottom of
 * the other column.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the last step leaves it.
 */
u16 MenuSkillsUp(u16 kept)
{
    if (!(rd8(menu_flags) & GRID_ACTIVE) || !pad_changed()) {
        return kept;
    }
    kept = MenuUnmarkChoice(kept);
    u8 choice = rd8(menu_choice);
    if (choice == 0) {
        choice = (u8)(rd8(menu_choice_count) - 1);
    } else if (choice == 1) {
        choice = (u8)(rd8(menu_choice_count) - 2);
    } else {
        choice -= 2;
    }
    wr8(menu_choice, choice);
    return MenuMarkChoice(kept);
}

/*
 * @routine C0:2DE2 MenuSkillsDown
 * WHAT IT DOES: Down on a skill screen: the cursor goes one row down in the grid.
 * HOW: As MenuSkillsUp, with the grid's eight places as fixed numbers.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the last step leaves it.
 */
u16 MenuSkillsDown(u16 kept)
{
    if (!(rd8(menu_flags) & GRID_ACTIVE)) {
        return kept;
    }
    if (!pad_changed()) {
        MenuSkillsNothing();
        return kept;
    }
    kept = MenuUnmarkChoice(kept);
    u8 choice = rd8(menu_choice);
    if (choice == 6) {
        choice = 1;
    } else if (choice == 7) {
        choice = 0;
    } else {
        choice += 2;
    }
    wr8(menu_choice, choice);
    return MenuMarkChoice(kept);
}

/*
 * @routine C0:2E14 MenuSkillsLeft
 * WHAT IT DOES: Left on a skill screen: the cursor goes to the place before, from the
 * first to the last.
 * HOW: Only once the grid is lit, and once a press.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the last step leaves it.
 */
u16 MenuSkillsLeft(u16 kept)
{
    if ((rd8(menu_flags) & GRID_ACTIVE) && pad_changed()) {
        kept = MenuUnmarkChoice(kept);
        u8 choice = (u8)(rd8(menu_choice) - 1);
        if (choice == 0xFF) {
            choice = (u8)(rd8(menu_choice_count) - 1);
        }
        wr8(menu_choice, choice);
        kept = MenuMarkChoice(kept);
    }
    MenuSkillsNothing();
    return kept;
}

/*
 * @routine C0:2E3C MenuSkillsNothing
 * WHAT IT DOES: Nothing; the return two of the cursor routines share.
 * HOW: An empty routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSkillsNothing(void)
{
}

/*
 * @routine C0:2E3D MenuSkillsRight
 * WHAT IT DOES: Right on a skill screen: the cursor goes to the next place, from the
 * last to the first.
 * HOW: Only once the grid is lit, and once a press.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the last step leaves it.
 */
u16 MenuSkillsRight(u16 kept)
{
    if (!(rd8(menu_flags) & GRID_ACTIVE) || !pad_changed()) {
        return kept;
    }
    kept = MenuUnmarkChoice(kept);
    u8 choice = (u8)(rd8(menu_choice) + 1);
    if (choice == rd8(menu_choice_count)) {
        choice = 0;
    }
    wr8(menu_choice, choice);
    return MenuMarkChoice(kept);
}

/*
 * @routine C0:2E65 SaveFileTake
 * WHAT IT DOES: B or Start on the screen for saving: goes on to show the chosen file.
 * HOW: Acts once a press. Screen 10 is the next.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the sound routine leaves it.
 */
u16 SaveFileTake(u16 kept)
{
    bool same = MenuPadSameAsBefore();
    if (same) {
        return kept;
    }
    wr8(menu_next_screen, SAVE_CONFIRM);
    set8(menu_flags, LEAVE_SCREEN);
    clear8(menu_state, CHARGE_CHOICE);
    return MenuSoundConfirm().y;
}

/*
 * @routine C0:2E7D SaveFileWrite
 * WHAT IT DOES: B or Start on the screen that shows the file: saves the game in it.
 * HOW: Waits until B has been let go since the last screen. The file's number is kept
 * in the last byte of the cartridge RAM, for the cursor to start on.
 * WAITS: as the sound program's door does.
 * Entry: Y of the main loop. Exit: Y as the sound routine leaves it.
 */
u16 SaveFileWrite(u16 kept)
{
    u16 pad = MenuPadOffset();
    if (rd8(menu_pads_held_before + 1 + pad) & 0x80) {
        return kept;
    }
    SaveWriteSlot();
    wr8(saved_last_file, rd8(menu_choice));
    set8(menu_flags, LEAVE_SCREEN);
    clear8(menu_state, CHARGE_CHOICE);
    return MenuSound(2).y;
}
