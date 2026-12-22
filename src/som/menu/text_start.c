/* Starting and clearing the text engine, the title's choice of a game, and the flight's text actor. */
#include "som.h"

enum {
    MENU_CHOOSE_GAME = 6, MENU_SAVE = 7,
    OP_OPEN_WINDOW = 0x50
};

/*
 * @routine C0:00A5 FlightTextActorStart
 * WHAT IT DOES: Sets up the actor that holds the place of the text during the flight.
 * HOW: The original saves the registers and sets the widths round the call.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightTextActorStart(void)
{
    FlightTextActorSetUp();
}

/*
 * @routine C0:00B9 FlightTextActorFrame
 * WHAT IT DOES: Nothing: the later frames of the actor that holds the place of the text in flight.
 * HOW: A return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightTextActorFrame(void)
{
}

/*
 * @routine C0:00BA SaveMenuOpen
 * WHAT IT DOES: Opens the saving screen.
 * HOW: Keeps the map, which goes into the saved game, and opens menu 7.
 * WAITS: until the player leaves the menu.
 * Entry: the map, X handed through. Exit: nothing.
 */
void SaveMenuOpen(u16 map, u8 x)
{
    wr16(saved_map, map);
    MenuRun(MENU_SAVE, x);
}

/*
 * @routine C0:00C9 MenuTitleChoice
 * WHAT IT DOES: Shows the saved games after the title and starts the chosen one, or a new game.
 * HOW: Clears work RAM, marks the menu as coming from the title and runs menu 6. That leaves $07 in
 * both bytes of the choice for a new game, which the title program then starts. Any other choice is a
 * saved game: the sound program is told, the actors are cleared for its map and the map is started.
 * WAITS: until the player has chosen.
 * Entry: nothing. Exit: does not come back.
 */
void MenuTitleChoice(void)
{
    enum { NEW_GAME = 0x0707 };

    wr8(menu_pad, 0);
    wr8(leftover_call_flag, 0);
    set8(menu_state, 0x10);
    u16 x = MenuClearForTitle();
    wr8(place_forbids, 0xFF);
    MenuRun(MENU_CHOOSE_GAME, x);
    if (rd16(menu_idle_frames) == NEW_GAME) {
        SpriteDoorRestartFirst();
        return;
    }
    SoundLeaveTitleMenu();
    ActorDoorReset(rd16(save_loaded_checksum));
    BootEnterGame(rd16(saved_map));
}

/*
 * @routine C0:0E40 TextInit
 * WHAT IT DOES: Clears everything the text engine and the windows use and gives them their first values.
 * HOW: 256 bytes of flags and requests from $1D00, then $1260 bytes of tiles, window maps and variables
 * from $9000. The eight window skins get the colours of their frames from the palettes in ROM and each
 * the background pattern of its own number.
 * WAITS: no.
 * Entry: an offset added to $1D00, 0 in the game. Exit: nothing.
 */
void TextInit(u16 offset)
{
    for (int i = 0; i < 256; i++) {
        wr8(PTR(text_state) + (u32)offset, 0);
        offset++;
    }
    wr8(window_map_bytes, 1);
    for (u32 i = 0; i < 0x1260; i++) {
        wr8(menu_tilemap + i, 0);
    }
    WindowLoadSkinColours();
    wr16(staff_roll_put_at, PTR(window_map));
    wr8(text_page_run, 1);
    wr8(staff_roll_step, 6);
    for (u8 skin = 8; skin != 0; skin--) {
        wr8(window_skin + skin, (u8)(skin - 1));
    }
}

/*
 * @routine C0:0E8D WindowLoadSkinColours
 * WHAT IT DOES: Takes the main colour of each of the eight window skins from the palettes in ROM.
 * HOW: The skin's palette number times 6, the size of a palette of three colours; the second colour of
 * it is kept.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void WindowLoadSkinColours(void)
{
    u32 skin = 0;

    wr8(menu_count_rows, 8);
    do {
        u8 twice = (u8)(rd8(skin_frame_palette + skin) << 1);
        wr8(menu_scratch, twice);
        u8 palette = (u8)((u8)(twice << 1) + rd8(menu_scratch));
        wr16(skin_main_colour + 2 * skin, rd16(window_palettes + 2 + palette));
        skin++;
    } while (dec8(menu_count_rows) != 0);
}

/*
 * @routine C0:0EBF TextResetSteps
 * WHAT IT DOES: Takes the text engine back to its first step: no window half open, no order half done.
 * HOW: The write position goes to the start of the window's text, the text tile to the first one, and
 * the step counters and the order being worked on to zero.
 * WAITS: no.
 * Entry: nothing. Exit: X, the first text tile.
 */
u16 TextResetSteps(void)
{
    enum { FIRST_TEXT_TILE = 0x0122 };

    wr8(text_row, rd8(text_top_row));
    wr8(text_column, rd8(text_left_column));
    wr16(text_free_tile, FIRST_TEXT_TILE);
    wr8(window_open_step, 0);
    wr8(text_step, 0);
    wr8(window_close_step, 0);
    wr8(window_clear_step, 0);
    wr8(window_work_byte, 0);
    wr8(choice_step, 0);
    wr8(text_command, 0);
    wr8(text_line_shown, 0);
    wr8(text_shown_count, 0);
    wr8(text_line_buffer, 0);
    clear8(message_text_flags, 0x01);
    return FIRST_TEXT_TILE;
}

/*
 * @routine C0:0FAA MenuClearForTitle
 * WHAT IT DOES: Clears work RAM before the menu that chooses a game.
 * HOW: The direct page, $600 bytes of actor records and $80 bytes of party data; then one player and one
 * party member are marked as there.
 * WAITS: no.
 * Entry: nothing. Exit: X, which is 0.
 */
u16 MenuClearForTitle(void)
{
    for (u16 i = 0; i != 0x100; i++) {
        wr8(DP(at_pointer, i), 0);
    }
    for (u32 i = 0x600; i != 0; i--) {
        wr8(actor_records_from_one + i, 0);
    }
    for (u32 i = 0x80; i != 0; i--) {
        wr8(names_and_pack_from_one + i, 0);
    }
    wr8(player_hero_bits, 1);
    wr8(member_in_use, 1);
    return 0;
}

/*
 * @routine C0:0FD5 SoundLeaveTitleMenu
 * WHAT IT DOES: Gives the sound program order $80 with the value $20, when a saved game starts.
 * HOW: The order is a word at $1E00; a far call passes it on.
 * WAITS: as the sound code does.
 * Entry: nothing. Exit: nothing.
 */
void SoundLeaveTitleMenu(void)
{
    wr16(sound_order, 0x2080);
    SoundOrderDoor();
}

/*
 * @routine C0:0FE1 TextRestartAsTalk
 * WHAT IT DOES: Drops the text that is on the screen so that a talk can begin.
 * HOW: The steps go back to the first, the window becomes the talk window, the order to open it is set
 * and every window is cleared at once. The last step takes the order away again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextRestartAsTalk(void)
{
    TextResetSteps();
    wr8(window_kind, 0);
    wr8(text_command, OP_OPEN_WINDOW);
    TextClearAll();
}

/*
 * @routine C0:1024 FlightTextActorSetUp
 * WHAT IT DOES: Fills in the record of the actor that holds the place of the text in the flight, where the
 * window is made of sprites, and keeps its address so that the window code can switch it off.
 * HOW: The current actor's record; its place, shape and counters are fixed numbers.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightTextActorSetUp(void)
{
    u16 record = rd16(actor_now);

    wr8(at_pointer + record, 0);
    wr16(text_owner_flag, record);
    wr16(text_owner_sprites, rd16(actor_pieces_now));
    wr16(actor_screen_y + record, 0x07FF);
    wr16(flight_text_actor_x + record, 0x0068);
    wr16(flight_text_actor_y + record, 0);
    wr16(actor_animation + record, 0x017A);
    wr16(actor_animation_at + record, 0);
    wr16(actor_animation_runs + record, 1);
    wr8(at_pointer + 11 + record, 1);
    wr8(actor_picture + 2 + record, 0xCA);
}

/*
 * @routine C0:1063 TextClearAll
 * WHAT IT DOES: Closes every window at once and clears the text state.
 * HOW: The flags and the requests go to zero, the window map from $9C00 on ($536 bytes, with the first
 * variables behind it) is cleared from the end, and the flags ask for the empty map to be sent.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextClearAll(void)
{
    wr8(text_status, 0);
    wr8(text_state, 0);
    wr8(text_send_wanted, 0);
    for (u32 i = 0x536; i != 0; i--) {
        wr8(window_map_from_one + i, 0);
    }
    set8(text_status, 0x44);
    wr8(money_window_open, 0);
    TextResetSteps();
}
