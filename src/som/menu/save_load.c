/* Bringing a save slot back into work RAM, and starting a new game without one. */
#include "som.h"

/* A run of bytes from the slot into work RAM. Gives the next place in the slot. */
static u16 load_bytes(u16 at, u32 to, u8 count)
{
    u8 i;

    for (i = 0; i < count; i++) {
        wr8(AT(BANK(to), to + i), rd8(save_memory + at));
        at = (u16)(at + 1);
    }
    return at;
}

/*
 * @routine C7:51C2 SaveClearGame
 * WHAT IT DOES: Sets the characters' values, the money and the settings to those of a new game.
 * HOW: Clears $180 bytes from the saved part of each character's record on; the two bytes of the
 * record that tell the characters apart get $80, $81 and $82. The word at $7E:A25A starts as $75, and
 * the three grid settings as 15.
 * WAITS: no.
 * Entry: nothing. Exit: Y, the bytes left to clear: 0.
 */
u16 SaveClearGame(void)
{
    u16 at;

    for (at = 0; at < 0x0180; at++) {
        wr8(member_kind + at, 0);
        wr8(girl_body_kind + at, 0);
        wr8(sprite_child_body_kind + at, 0);
    }
    wr8(member_kind, 0x80);
    wr8(actor_name, 0x80);
    wr8(girl_body_kind, 0x81);
    wr8(girl_name_number, 0x81);
    wr8(sprite_child_body_kind, 0x82);
    wr8(sprite_child_name_number, 0x82);
    wr8(party_money, 0);
    wr8(party_money + 1, 0);
    wr8(party_money + 2, 0);
    wr8(unread_after_pad_setups, 0);
    wr8(saved_map, 0x75);
    wr8(saved_map + 1, 0);
    wr8(member_grid_square, 0x0F);
    wr8(member_grid_square + 1, 0x0F);
    wr8(member_grid_square + 2, 0x0F);
    wr8(pad_layouts, 0);
    wr8(pad_layouts + 1, 0);
    wr8(pad_layouts + 2, 0);
    return 0;
}

/*
 * @routine C7:557A SaveLoadSlot
 * WHAT IT DOES: Loads the game from the slot chosen.
 * HOW: Remembers the choice in the last byte of save memory, takes the good copy, and brings
 * everything back in the order the slot keeps it; then the field code goes on with the
 * loaded values, and the checksum is kept. Nothing happens when both copies are bad.
 * WAITS: no.
 * Entry: Y, kept for the caller. Exit: the field code's Y, or as it came for a bad slot.
 */
u16 SaveLoadSlot(u16 y)
{
    u16 slot;

    wr8(saved_last_file, rd8(menu_choice));
    slot = SavePickCopy();
    if ((rd8(menu_state) & 0x04) == 0) {
        u16 sum_at = (u16)(slot + 1);
        u16 at = (u16)(slot + 3);

        at = SaveLoadBlock(at, 0xCC00);
        at = SaveLoadFlags(at, 0xCF00);
        at = SaveLoadBlock(at, 0xE180);
        at = SaveLoadBlock(at, 0xE380);
        at = SaveLoadBlock(at, 0xE580);
        at = SaveLoadHeads(at);
        at = SaveLoadThree(at);
        at = SaveLoadLeader(at);
        at = SaveLoadSeventeen(at);
        at = SaveLoadPair(at);
        at = SaveLoadEight(at);
        at = SaveLoadGrids(at);
        SaveLoadLastWord(at);
        y = StatusDoorPartyClear(sum_at);
        wr8(place_forbids, 0xFE);
        SaveLoadSum(sum_at);
    }
    return y;
}

/*
 * @routine C7:583C SavePickCopy
 * WHAT IT DOES: Finds the good copy of the slot chosen.
 * HOW: Moves a copy of the marks down to this slot's two bits. First copy good: that one. Only the
 * first bad: the second one. Both bad: bit 2 of $7E:A212 says so, and the place is the first one's.
 * WAITS: no.
 * Entry: nothing. Exit: where the copy starts, counted from $30:6000.
 */
u16 SavePickCopy(void)
{
    enum { FIRST_BAD = 1, SECOND_BAD = 2, NO_COPY = 0x04, SECOND_COPY = 0x1000 };
    u8 slot;
    u16 copy;
    u8 marks;

    wr8(save_bad_copies_shifted, rd8(save_bad_copies));
    slot = rd8(menu_choice);
    copy = (u16)(slot << 10);
    for (; slot != 0; slot--) {
        wr8(save_bad_copies_shifted, rd8(save_bad_copies_shifted) >> 1);
        wr8(save_bad_copies_shifted, rd8(save_bad_copies_shifted) >> 1);
    }
    marks = rd8(save_bad_copies_shifted);
    if (marks & FIRST_BAD) {
        if (marks & SECOND_BAD) {
            set8(menu_state, NO_COPY);
        } else {
            copy = (u16)(copy + SECOND_COPY);
        }
    }
    return copy;
}

/*
 * @routine C7:587A SaveLoadBlock
 * WHAT IT DOES: Loads $80 bytes into work RAM.
 * HOW: Byte by byte.
 * WAITS: no.
 * Entry: the place in the slot; the address in bank 7E. Exit: the next place.
 */
u16 SaveLoadBlock(u16 at, u16 to)
{
    return load_bytes(at, at_pointer + to, 0x80);
}

/*
 * @routine C7:588B SaveLoadFlags
 * WHAT IT DOES: Loads the 256 event flags.
 * HOW: One byte holds two flags, the first one on top; each gets a byte of its own again.
 * WAITS: no.
 * Entry: the place in the slot; the flags' address in bank 7E. Exit: the next place.
 */
u16 SaveLoadFlags(u16 at, u16 to)
{
    u8 left;

    for (left = 0x80; left != 0; left--) {
        u8 pair = rd8(save_memory + at);

        wr8(at_pointer + to, pair >> 4);
        to = (u16)(to + 1);
        wr8(at_pointer + to, pair & 0x0F);
        to = (u16)(to + 1);
        at = (u16)(at + 1);
    }
    return at;
}

/*
 * @routine C7:58A8 SaveLoadHeads
 * WHAT IT DOES: Loads the first six bytes of the three characters' records.
 * HOW: The records are $200 bytes apart.
 * WAITS: no.
 * Entry: the place in the slot. Exit: the next place.
 */
u16 SaveLoadHeads(u16 at)
{
    u16 record = 0xE000;

    wr8(menu_count_rows, 3);
    do {
        at = load_bytes(at, at_pointer + record, 6);
        record = (u16)(record + 0x0200);
    } while (dec8(menu_count_rows) != 0);
    return at;
}

/*
 * @routine C7:58D1 SaveLoadThree
 * WHAT IT DOES: Loads the three bytes at $7E:00EE.
 * HOW: Byte by byte.
 * WAITS: no.
 * Entry: the place in the slot. Exit: the next place.
 */
u16 SaveLoadThree(u16 at)
{
    return load_bytes(at, pad_layouts, 3);
}

/*
 * @routine C7:58EB SaveLoadLastWord
 * WHAT IT DOES: Loads the word at $7E:0108.
 * HOW: Steps over the two save numbers first.
 * WAITS: no.
 * Entry: the place in the slot. Exit: nothing.
 */
void SaveLoadLastWord(u16 at)
{
    at = (u16)(at + 2);
    wr16(door_kept, rd16(save_memory + at));
}

/*
 * @routine C7:58FA SaveLoadLeader
 * WHAT IT DOES: Gives the first player the character the leading player had when saving.
 * HOW: The bit of the character goes into the first of the three players' bytes; the other two are
 * cleared.
 * WAITS: no.
 * Entry: the place in the slot. Exit: the next place.
 */
u16 SaveLoadLeader(u16 at)
{
    wr8(player_hero_bits, rd8(save_memory + at));
    wr8(player_hero_bits + 1, 0);
    wr8(player_hero_bits + 2, 0);
    return (u16)(at + 1);
}

/*
 * @routine C7:5906 SaveLoadSeventeen
 * WHAT IT DOES: Loads the 17 bytes at $7E:A23E.
 * HOW: Byte by byte.
 * WAITS: no.
 * Entry: the place in the slot. Exit: the next place.
 */
u16 SaveLoadSeventeen(u16 at)
{
    return load_bytes(at, skin_main_colour, 17);
}

/*
 * @routine C7:591A SaveLoadEight
 * WHAT IT DOES: Loads the eight bytes at $7E:A24F.
 * HOW: Byte by byte.
 * WAITS: no.
 * Entry: the place in the slot. Exit: the next place.
 */
u16 SaveLoadEight(u16 at)
{
    return load_bytes(at, skin_backgrounds, 8);
}

/*
 * @routine C7:592E SaveLoadPair
 * WHAT IT DOES: Loads the word at $7E:A25A.
 * HOW: One word.
 * WAITS: no.
 * Entry: the place in the slot. Exit: the next place.
 */
u16 SaveLoadPair(u16 at)
{
    wr16(saved_map, rd16(save_memory + at));
    return (u16)(at + 2);
}

/*
 * @routine C7:593C SaveLoadSum
 * WHAT IT DOES: Keeps the checksum of the slot loaded.
 * HOW: One word, to $7E:A23C.
 * WAITS: no.
 * Entry: where the sum lies in the slot. Exit: nothing.
 */
void SaveLoadSum(u16 at)
{
    wr16(save_loaded_checksum, rd16(save_memory + at));
}

/*
 * @routine C7:5948 SaveLoadGrids
 * WHAT IT DOES: Loads the three characters' grid settings.
 * HOW: Byte by byte.
 * WAITS: no.
 * Entry: the place in the slot. Exit: the next place.
 */
u16 SaveLoadGrids(u16 at)
{
    return load_bytes(at, member_grid_square, 3);
}

/*
 * @routine C7:5F4A SaveStartNewGame
 * WHAT IT DOES: Starts a new game from the list of save slots.
 * HOW: Sets the characters to their start, puts the remembered choice right if it is no
 * slot's, and with choice 0 also clears the 256 event flags and has the field code set up
 * its part. The result, 3 for that and 2 for any other choice, goes to $7E:A210, the
 * choice goes back to 0 and the menu is told to close.
 * WAITS: no.
 * Entry: nothing. Exit: Y, 0 on both ways.
 */
u16 SaveStartNewGame(void)
{
    u16 y = SaveClearGame();
    u8 result = 2;

    if (rd8(saved_last_file) >= 4) {
        wr8(saved_last_file, 0);
    }
    if (rd8(menu_choice) == 0) {
        u16 flag;

        for (flag = 0x0100; flag != 0; flag--) {
            wr8(event_flags_from_one + flag, 0);
        }
        StatusDoorNewGame();
        y = 0;
        result = 3;
    }
    wr8(menu_next_screen, result);
    wr8(menu_choice, 0);
    set8(menu_flags, 0x01);
    return y;
}
