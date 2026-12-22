/* The screens that list the save slots and show what is in one. */
#include "som.h"

enum {
    SLOTS = 4,
    SCREEN_ROW = 0x40,
    REDRAW_MAP = 0x02,
    LIST_WANTED = 0x02          /* in $7E:A212: the slots' texts are to be drawn */
};

/* The slot shown has no good copy. */
static bool slot_is_empty(void)
{
    return (rd8(save_bad_copies_shifted) & 3) == 3;
}

/*
 * @routine C7:5229 SaveOpenStartList
 * WHAT IT DOES: Opens the list of what the game can be started from.
 * HOW: Checks the save slots. If none is good the remembered choice is cleared and the first
 * line stays chosen, else the choice goes to the second line. While the choice is lit up
 * the screen kind is set to 6, which leaves out the sound.
 * WAITS: in the common menu code.
 * Entry: nothing. Exit: Y, passed on from the routine that lights up the choice.
 */
u16 SaveOpenStartList(void)
{
    enum { ALL_BAD = 0xFF };
    u16 y;

    MenuSoundFar(8);
    wr8(menu_player, 0);
    wr8(help_text, 0);
    MenuDrawScreenFar();
    y = MenuSpritesHideAllFar();
    MenuSendSpritesFar();
    MenuSetLitColors();
    wr8(menu_choice, 0);
    y = SaveCheckSlots(y);
    if (rd8(save_bad_copies) == ALL_BAD) {
        wr8(saved_last_file, 0);
    } else {
        inc8(menu_choice);
    }
    wr8(menu_screen, 6);
    y = MenuMarkChoice(y);
    wr8(menu_screen, 0);
    MenuFinishOpenFar();
    return y;
}

/*
 * @routine C7:5273 SaveOpenListInGame
 * WHAT IT DOES: Opens the list of save slots from within the game.
 * HOW: Finds the player who leads first, so that the menu listens to his controller.
 * WAITS: in the common menu code.
 * Entry: nothing. Exit: Y, passed on.
 */
u16 SaveOpenListInGame(void)
{
    MenuFindLeadingPlayer();
    return SaveOpenList();
}

/*
 * @routine C7:5278 SaveOpenListAtStart
 * WHAT IT DOES: Opens the list of save slots before a game runs.
 * HOW: Takes the first player for the one who leads.
 * WAITS: in the common menu code.
 * Entry: nothing. Exit: Y, passed on.
 */
u16 SaveOpenListAtStart(void)
{
    wr8(menu_player, 0);
    return SaveOpenList();
}

/*
 * @routine C7:527B SaveOpenList
 * WHAT IT DOES: Opens the list of the four save slots.
 * HOW: Asks for the slots' texts, has the common code build the screen, and starts on the slot
 * used last, which the last byte of save memory remembers; anything above 3 there becomes 0.
 * WAITS: in the common menu code.
 * Entry: nothing. Exit: Y, passed on from the routine that lights up the choice.
 */
u16 SaveOpenList(void)
{
    u8 last_used;
    u16 y;

    wr8(help_text, 0xFF);
    set8(menu_state, LIST_WANTED);
    MenuDrawScreenFar();
    y = MenuSpritesHideAllFar();
    MenuSendSpritesFar();
    MenuSetLitColors();
    last_used = rd8(saved_last_file);
    if (last_used >= SLOTS) {
        last_used = 0;
    }
    wr8(saved_last_file, last_used);
    wr8(menu_choice, last_used);
    y = MenuMarkChoice(y);
    MenuFinishOpenFar();
    return y;
}

/*
 * @routine C7:52AF SaveOpenSlot
 * WHAT IT DOES: Opens the screen that shows what is in the slot chosen.
 * HOW: Moves the slots' marks down so that this slot's are the lowest two bits, puts together and
 * draws the lines of the three characters, and, unless the slot is empty, the texts at the
 * side. Then the characters are shown.
 * WAITS: in the common menu code.
 * Entry: nothing. Exit: Y, passed on from the routine that shows the characters.
 */
u16 SaveOpenSlot(void)
{
    u8 slot;
    u16 text;
    u16 y;

    MenuFindLeadingPlayer();
    wr8(help_text, 1);
    MenuDrawScreenFar();
    SaveLayMemberTiles();
    MenuLoadSpriteGraphics();
    wr8(save_bad_copies_shifted, rd8(save_bad_copies));
    slot = rd8(menu_choice);
    wr8(window_kind, slot);
    for (; slot != 0; slot--) {
        wr8(save_bad_copies_shifted, rd8(save_bad_copies_shifted) >> 1);
        wr8(save_bad_copies_shifted, rd8(save_bad_copies_shifted) >> 1);
    }
    wr8(save_member_shown, 0);
    text = 0;
    do {
        text = SaveTextMember(text);
        inc8(save_member_shown);
    } while (rd8(save_member_shown) != 3);
    SaveDrawMembers(text);
    if (!slot_is_empty()) {
        SaveDrawSideTexts();
    }
    y = MenuSpritesHideAllFar();
    y = SaveShowParty(y);
    MenuSendSpritesFar();
    MenuFinishOpenFar();
    return y;
}

/*
 * @routine C7:5369 SaveDrawMembers
 * WHAT IT DOES: Draws the nine lines about the three characters.
 * HOW: To video memory from $70C0 on, $300 bytes a line, $180 words apart.
 * WAITS: in the drawing.
 * Entry: where the text ends. Exit: nothing.
 */
void SaveDrawMembers(u16 text_end)
{
    wr16(text_vram_next, 0x70C0);
    wr16(menu_dma_bytes, 0x0300);
    wr16(text_draw_step, 0x0180);
    wr8(menu_count_inner, 9);
    TextDrawLines(text_end);
}

/*
 * @routine C7:541E SaveDrawSideTexts
 * WHAT IT DOES: Draws the four short texts about a slot: place, money, save number and
 * Mana power.
 * HOW: A table gives the routine that makes each text, two more where it goes in video memory
 * and how many bytes. The first eight bytes of the text are set to line ends before.
 * WAITS: in the drawing.
 * Entry: nothing. Exit: nothing.
 */
void SaveDrawSideTexts(void)
{
    enum { LINE_END = 0x7F, TEXTS_END = 4 * 2 };
    u16 at;
    u8 next;

    for (at = 0; at < 8; at++) {
        wr8(window_map + at, LINE_END);
    }
    wr8(weapon_skill_cursor, 0);
    wr8(magic_skill_cursor, 0);
    do {
        u16 which = rd16(weapon_skill_cursor);
        u16 text_end = SaveSideTextTable(which, which);

        wr16(text_vram_next, rd16(save_side_text_vram + which));
        wr16(menu_dma_bytes, rd16(save_side_text_bytes + which));
        wr8(menu_count_inner, 1);
        TextDrawLines(text_end);
        next = (u8)(rd8(weapon_skill_cursor) + 2);
        wr8(weapon_skill_cursor, next);
    } while (next != TEXTS_END);
}

/*
 * @routine C7:553F SaveLayMemberTiles
 * WHAT IT DOES: Puts the tiles for the characters' lines on the screen map.
 * HOW: Nine lines of twelve cells. A cell is two tiles, the upper one in its row and the lower
 * one in the row below; the numbers count up from $2218.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SaveLayMemberTiles(void)
{
    u16 at = VER(0x008E, 0x008A);
    u16 tile = 0x2218;

    wr16(menu_count_inner, 9);
    do {
        u16 line = at;

        wr16(menu_scratch, 12);
        do {
            wr16(menu_tilemap + at, tile);
            tile = (u16)(tile + 2);
            wr16(menu_tilemap + 64 + at, tile);
            tile = (u16)(tile + 2);
            at = (u16)(at + 2);
        } while (dec16(menu_scratch) != 0);
        at = (u16)(line + 2 * SCREEN_ROW);
    } while (dec16(menu_count_inner) != 0);
    MenuSendTileMapFar();
}

/*
 * @routine C7:57D5 MenuUnmarkChoice
 * WHAT IT DOES: Gives the choice on the screen its plain colors back.
 * HOW: Color set 0 for its tiles.
 * WAITS: no.
 * Entry: Y, kept for the caller. Exit: Y, passed on.
 */
u16 MenuUnmarkChoice(u16 y)
{
    wr8(pad_setup_bits, 0x00);
    return MenuColorChoice(y);
}

/*
 * @routine C7:57DC MenuMarkChoice
 * WHAT IT DOES: Lights up the choice on the screen.
 * HOW: Color set 6 for its tiles.
 * WAITS: no.
 * Entry: Y, kept for the caller. Exit: Y, passed on.
 */
u16 MenuMarkChoice(u16 y)
{
    wr8(pad_setup_bits, 0x18);
    return MenuColorChoice(y);
}

/*
 * @routine C7:57E1 MenuColorChoice
 * WHAT IT DOES: Changes the colors of the box round a choice.
 * HOW: Four bytes for each choice give the box: its place in the screen map, its height and its
 * width, both two less than the box is. Every tile in it gets the color bits given. Then the
 * choice makes its sound, except on screen kind 6, and the map is to be sent.
 * WAITS: no.
 * Entry: Y, kept for the caller; the color bits at $7E:A1CB. Exit: Y, from the sound routine or as
 * it came.
 */
u16 MenuColorChoice(u16 y)
{
    enum { COLOR_BITS = 0x1C, SILENT_SCREEN = 6 };
    u16 box = (u16)((rd16(menu_choice) & 0x00FF) << 2);
    u16 at = rd16(choice_windows + box);

    wr16(window_rows, rd16(choice_windows + 2 + box));
    wr8(window_rows_left, (u8)(rd8(window_rows) + 2));
    do {
        u16 row = at;

        wr8(window_columns_left, (u8)(rd8(window_columns) + 2));
        do {
            u8 attributes = rd8(menu_tilemap + 1 + at) & (u8)~COLOR_BITS;

            attributes |= rd8(pad_setup_bits);
            wr8(menu_tilemap + 1 + at, attributes);
            at = (u16)(at + 2);
        } while (dec8(window_columns_left) != 0);
        at = (u16)(row + SCREEN_ROW);
    } while (dec8(window_rows_left) != 0);
    if (rd8(menu_screen) != SILENT_SCREEN) {
        y = MenuSoundMoveFar();
    }
    set8(menu_flags, REDRAW_MAP);
    return y;
}

/*
 * @routine C7:595C MenuSetLitColors
 * WHAT IT DOES: Sets the three colors of the choice that is lit up.
 * HOW: Six bytes from the table in bank D2 to colors $19 to $1B.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuSetLitColors(void)
{
    u16 from;

    wr8(CGADD, 0x19);
    for (from = 0x30; from < 0x36; from++) {
        wr8(CGDATA, rd8(menu_colors + from));
    }
}

/*
 * @routine C7:5979 SaveDrawList
 * WHAT IT DOES: Draws the texts of all four slots in the list.
 * HOW: Checks the slots, then makes two texts for each: first the level, the name and the HP of
 * the first character, then the place and the save number. The marks move down two bits for
 * every slot.
 * WAITS: in the drawing.
 * Entry: nothing. Exit: nothing.
 */
void SaveDrawList(void)
{
    u16 text;

    wr8(window_kind, 0);
    (void)SaveCheckSlots(0);                         /* Y means nothing here */
    wr8(save_bad_copies_shifted, rd8(save_bad_copies));
    do {
        wr8(choice_count, 0);
        text = SaveTextStart();
        text = SaveTextFirstName(text);
        text = TextPutLineEnd(text);
#if !JP
        text = TextPutTwoBlanks(text);
        text = TextPutBlank(text);
#endif
        wr8(save_member_shown, 0);
        text = SaveTextHpNumbers(text);
        wr16(text_draw_step, 0x0000);
        SaveDrawSlotText(text);

#if JP
        text = TextPutColumn(5, 0);
#else
        text = TextPutColumnDouble(5, 0);
#endif
        text = SaveTextPlace(text);
        text = TextPutLineEnd(text);
#if JP
        text = TextPutColumn(4, text);
#else
        text = TextPutColumnDouble(3, text);
        text = TextPutBlank(text);
#endif
        text = SaveTextNumber(text);
        wr16(text_draw_step, 0x02A0);
        SaveDrawSlotText(text);

        wr8(save_bad_copies_shifted, rd8(save_bad_copies_shifted) >> 1);
        wr8(save_bad_copies_shifted, rd8(save_bad_copies_shifted) >> 1);
        inc8(window_kind);
    } while (rd8(window_kind) != SLOTS);
    clear8(menu_flags, REDRAW_MAP);
}

/*
 * @routine C7:5D68 SaveDrawSlotText
 * WHAT IT DOES: Draws a text of two lines about a slot in the list.
 * HOW: A table gives the slot's place in video memory, to which the caller's distance is added.
 * $380 bytes a line, $1C0 words apart.
 * WAITS: in the drawing.
 * Entry: where the text ends; the distance at $7E:A199. Exit: nothing.
 */
void SaveDrawSlotText(u16 text_end)
{
    u16 slot = (u16)((rd16(window_kind) & 0x00FF) << 1);
    u16 place = rd16(save_list_vram + slot);

    wr16(text_vram_next, (u16)(place + rd16(text_draw_step)));
    wr16(menu_dma_bytes, 0x0380);
    wr16(text_draw_step, 0x01C0);
    wr8(menu_count_inner, 2);
    TextDrawLines(text_end);
}

/*
 * @routine C7:5D96 TextDrawLinesFar
 * WHAT IT DOES: Draws the text made ready, for callers in other banks.
 * HOW: Calls the drawing.
 * WAITS: in the drawing.
 * Entry: where the text ends. Exit: nothing.
 */
void TextDrawLinesFar(u16 text_end)
{
    TextDrawLines(text_end);
}

/*
 * @routine C7:5D9A TextDrawLines
 * WHAT IT DOES: Draws the text made ready at $7E:9C00, line by line, into video memory.
 * HOW: Ends the text with a 0 and points the text reader at it. For each line it is read, drawn as
 * tiles and sent; then the place in video memory moves on by the step given.
 * WAITS: in the sending of the tiles.
 * Entry: where the text ends; lines at $7E:A171, place at $7E:A18C, step at $7E:A199. Exit: nothing.
 */
void TextDrawLines(u16 text_end)
{
    u16 last_sum = 0x9C00;                      /* the reader is given what A holds */

    wr8(window_map + text_end, 0);
    wr8(text_bank, 0x7E);
    wr16(text_pointer, 0x9C00);
    wr8(text_font_page, 0);
    clear8(menu_state, 0x01);
    wr8(text_state, 0);
    do {
        u16 place;

        TextMakeMenuLineFar(last_sum);
        MenuWaitBlankFar();
        TextSendMenuLineFar();
        place = rd16(text_vram_next);
        last_sum = (u16)(place + rd16(text_draw_step));
        wr16(text_vram_next, last_sum);
    } while (dec8(menu_count_inner) != 0);
}

/*
 * @routine C7:5DDC MenuFindLeadingPlayer
 * WHAT IT DOES: Finds the player whose controller the menu listens to.
 * HOW: The first of the three players' bytes at $7E:00D9 with its top bit set, the mark of the one
 * who leads; the first player when there is none.
 * WAITS: no.
 * Entry: nothing. Exit: nothing; the number is at $7E:A220 and $7E:19FD.
 */
void MenuFindLeadingPlayer(void)
{
    u8 who;

    for (who = 0; who < 3; who++) {
        if (rd8(player_hero_bits + who) & 0x80) {
            break;
        }
    }
    if (who == 3) {
        who = 0;
    }
    wr8(menu_player, who);
    wr8(menu_pad, who);
}
