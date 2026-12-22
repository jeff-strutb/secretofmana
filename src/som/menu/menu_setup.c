/* Opening the menu, fading between its screens, its interrupt and its sounds. */
#include "som.h"

enum {
    /* menu flags, $A20A */
    LEAVE_SCREEN = 0x01, SETTING_UP = 0x80,
    /* menu state, $A212 */
    SCREEN_IS_DARK = 0x10,
    /* screens */
    GAME_SELECT = 0
};

/*
 * @routine C0:1F88 MenuFinishOpen
 * WHAT IT DOES: Marks a screen as set up and starts its counters over.
 * HOW: Clears the setting-up flag, the interrupt's count and the count of frames
 * between two looks at the pad.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuFinishOpen(void)
{
    clear8(menu_flags, SETTING_UP);
    wr8(menu_blank_count, 0);
    wr8(menu_pad_wait, 0);
}

/*
 * @routine C0:20A7 MenuInterrupt
 * WHAT IT DOES: The menu's vertical blank interrupt: lets the background drift.
 * HOW: Every fourth time it moves layer 1 by one dot down and one across, from one
 * count. The jump to it is written to $0100 when the menu opens.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; it ends the interrupt.
 */
void MenuInterrupt(void)
{
    (void)rd8(RDNMI);
    if (inc8(menu_blank_count) & 3) {
        return;
    }
    u8 scroll = inc8(menu_scroll);
    wr8(BG1HOFS, scroll);
    wr8(BG1HOFS, 0);
    wr8(BG1VOFS, scroll);
    wr8(BG1VOFS, 0);
}

/*
 * @routine C0:2781 MenuClearBuffers
 * WHAT IT DOES: Empties the menu's sprite list and tile map.
 * HOW: Zeros $536 bytes from $7E:9C00, the list and the names and texts after it, and
 * $800 from $7E:9000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuClearBuffers(void)
{
    for (u16 i = 0; i != 0x0536; i++) {
        wr8(window_map + i, 0);
    }
    for (u16 i = 0; i != 0x0800; i++) {
        wr8(menu_tilemap + i, 0);
    }
}

/*
 * @routine C0:27E0 MenuSetVideo
 * WHAT IT DOES: Sets the picture chip up for the menu.
 * HOW: Mode 5, 512 dots across. Layer 1 is the background with its map at VRAM $4800,
 * layer 2 the windows with theirs at $5800; both and the sprites show on both screens.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSetVideo(void)
{
    wr8(BGMODE, 0x05);
    wr8(BG1SC, 0x48);
    wr8(BG2SC, 0x58);
    wr8(BG12NBA, 0x64);
    wr8(BG2HOFS, 0);
    wr8(BG2HOFS, 0);
    wr8(MOSAIC, 0);
    wr8(BG2VOFS, 0xFF);
    wr8(BG2VOFS, 0xFF);
    wr8(CGWSEL, 0x30);
    wr8(TM, 0x13);
    wr8(TS, 0x13);
    wr8(OBSEL, 0x02);
}

#if !JP
/*
 * @routine C0:281E MenuStartFor
 * WHAT IT DOES: Starts the menu for the way it was opened.
 * HOW: Hands the number on; in the original it goes over the stack.
 * WAITS: no.
 * Entry: the number the menu was opened with. Exit: nothing.
 */
void MenuStartFor(u8 opened_for)
{
    MenuStart(opened_for);
}
#endif

/*
 * @routine C0:281F MenuStart
 * WHAT IT DOES: Everything the menu needs once: cleared variables, the picture chip,
 * the background, the frame tiles, the colors and its own interrupt.
 * HOW: The screen is turned off for it. The four bytes at $0100, where the interrupt
 * jumps, are kept at $A21B and a jump to MenuInterrupt is put there.
 * WAITS: no.
 * Entry: the number the menu was opened with, for the colors. Exit: nothing.
 */
void MenuStart(u8 opened_for)
{
    enum { JUMP_FAR = 0x5C };

    wr8(NMITIMEN, 0x01);
    wr8(HDMAEN, 0);
    wr8(menu_scroll, 0);
    wr8(menu_flags, 0);
    wr8(menu_choice, 0);
    wr8(magic_skill_cursor, 0);
    wr8(text_mode, 5);
    wr8(text_status, 0);
    wr8(text_send_wanted, 0);
    wr8(text_state, 0);
    set8(menu_state, SCREEN_IS_DARK);
    wr8(INIDISP, 0x80);
    wr8(VMAIN, 0x80);
    MenuSendBackground();
    MenuSetVideo();
    TextLoadFrameTiles();
    TextWidenFrameTiles();
    wr16(menu_dma_bytes, 0x0420);
    wr16(text_vram_next, 0x6000);
    (void)TextSendMenuLine();
    MenuSendCursorTiles();
#if JP
    MenuSendColors(opened_for);
#else
    MenuSendColorsFor(opened_for);
#endif
    wr16(nmi_jump_kept + 2, rd16(vertical_blank_jump + 2));
    wr16(nmi_jump_kept, rd16(vertical_blank_jump));
    wr16(vertical_blank_jump + 1, VER(0x20A7, 0x2404));        /* MenuInterrupt */
    wr8(vertical_blank_jump + 3, 0xC0);
    wr8(vertical_blank_jump, JUMP_FAR);
}

/*
 * @routine C0:28A6 MenuBeginScreen
 * WHAT IT DOES: Gets ready for the next menu screen.
 * HOW: Interrupt and picture off, no choices yet, no screen to follow. $A20D is set to
 * the screen's record in bank C7, six bytes a screen: text, windows, labels.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuBeginScreen(void)
{
    enum { NO_SCREEN = 0xFF, RECORDS = VER(0x780A, 0x7749) };

    wr8(NMITIMEN, 0x01);
    wr8(INIDISP, 0x80);
    wr8(menu_choice_count, 0);
    wr8(menu_next_screen, NO_SCREEN);
    wr8(menu_flags, SETTING_UP);
    u16 twice = (u16)((rd16(menu_screen) & 0x00FF) * 2);
    wr16(menu_scratch, twice);
    wr16(menu_record, (u16)(twice * 2 + rd16(menu_scratch) + RECORDS));
}

/*
 * @routine C0:28D9 MenuIdleCount
 * WHAT IT DOES: Leaves the game select screen when nobody has touched the pad for 1,800 frames.
 * HOW: Counts frames while the first pad's buttons of the last look are all up; a
 * button starts the count over.
 * WAITS: no.
 * Entry: Y of the main loop. Exit: the count, or Y as it came on any other screen.
 */
u16 MenuIdleCount(u16 kept)
{
    if (rd8(menu_screen) != GAME_SELECT) {
        return kept;
    }
    u8 held = rd8(menu_pads_held_before);
    held |= rd8(menu_pads_held_before + 1);
    u16 idle = 0;
    if (held == 0) {
        idle = (u16)(rd16(menu_idle_frames) + 1);
        if (idle == 1800) {
            set8(menu_flags, LEAVE_SCREEN);
            return idle;
        }
    }
    wr16(menu_idle_frames, idle);
    return idle;
}

/*
 * @routine C0:28FF MenuWaitBlank
 * WHAT IT DOES: Waits for a vertical blank to start.
 * HOW: Lets one that is running end first.
 * WAITS: for the start of the next vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void MenuWaitBlank(void)
{
    while (rd8(HVBJOY) & 0x80) { }
    while (!(rd8(HVBJOY) & 0x80)) { }
}

/*
 * @routine C0:2910 MenuFadeOut
 * WHAT IT DOES: Fades the picture to black, unless it is dark already.
 * HOW: Brightness 15 down to 1 by twos, a step a frame, then 0.
 * WAITS: eight vertical blanks.
 * Entry: nothing. Exit: nothing.
 */
void MenuFadeOut(void)
{
    if (rd8(menu_state) & SCREEN_IS_DARK) {
        return;
    }
    u8 brightness = 15;
    do {
        MenuWaitBlank();
        wr8(INIDISP, brightness);
        brightness -= 2;
    } while (brightness != 0xFF);
    wr8(INIDISP, 0);
}

/*
 * @routine C0:2930 MenuFadeIn
 * WHAT IT DOES: Fades a new screen in, with a sound on every screen but the first.
 * HOW: Brightness 0 to 14 by twos, a step a frame, then 15.
 * WAITS: nine vertical blanks.
 * Entry: Y of the main loop. Exit: the same, or what the sound routine leaves.
 */
u16 MenuFadeIn(u16 kept)
{
    if (rd8(menu_screen) != GAME_SELECT) {
        kept = MenuSound(0).y;
    }
    for (u8 brightness = 0; brightness < 15; brightness += 2) {
        MenuWaitBlank();
        wr8(INIDISP, brightness);
    }
    MenuWaitBlank();
    wr8(INIDISP, 15);
    return kept;
}

/*
 * @routine C0:2955 MenuFindMember
 * WHAT IT DOES: Finds the party member the menu is opened for.
 * HOW: Makes the bit of the character's number, 1, 2 or 4, and looks for it among the
 * three members' bits at $D9. The first member stands in when nobody has it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the member's number goes to $A220 as a word.
 */
void MenuFindMember(void)
{
    u8 bit = (u8)(rd8(menu_character) << 1);
    if (bit == 0) {
        bit = 1;
    }
    wr8(menu_scratch, bit);
    u16 member = 0;
    for (;;) {
        u8 has = rd8(DP(player_hero_bits, member)) & 0x7F;
        if (has == rd8(menu_scratch)) {
            break;
        }
        member++;
        if (member == 3) {
            member = 0;
            break;
        }
    }
    wr8(menu_player, (u8)member);
    wr8(menu_player + 1, 0);
}

/*
 * @routine C0:29D2 MenuSound
 * WHAT IT DOES: Plays one of the menu's nine sounds.
 * HOW: Copies the sound program's four-byte order from a table to $1E00 and calls its door.
 * WAITS: as the sound program's door does.
 * Entry: the sound's number. Exit: A, whose high byte is the order's last byte; Y, 4.
 */
struct r_a16_y16 MenuSound(u8 number)
{
    u16 from = (u16)(number * 4);
    u8 order = 0;
    for (u16 i = 0; i != 4; i++) {
        order = rd8(menu_sound_orders + from + i);
        wr8(sound_order + i, order);
    }
    SoundOrderDoor();
    return (struct r_a16_y16){ W(order, 0), 4 };
}
