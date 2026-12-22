/* Sending the tiles of the actors' pictures to video memory in the vertical blank.
 *
 * Not every actor has its turn in every blank: $56 counts five frames, three for an enemy each, one for the three
 * heroes' bodies and what the first holds, one for what the other two hold.
 *
 * A picture is made of pieces of 16 by 16 dots, and two pieces make a block: 16 bytes of its list, the addresses of
 * eight tiles, four for the upper row (words 0, 1, 4, 5) and four for the lower ($100 words further on in video
 * memory). Channels 4 to 7 carry a tile each and are started together. */
#include "som.h"

enum {
    TILE = 0x20,
    WORK_RAM = 0x7E | TILE << 8,        /* bank for A1B4 and so on, with the length behind it */
    SAME_BANK = 0,
    FOUR_CHANNELS = 0xF0,
    BLOCK = 16,
    HELD_BLOCKS = 5,
    HERO_1 = 0, HERO_2 = 0x200, HERO_3 = 0x400, ENEMY_1 = 0x600, ENEMY_2 = 0x800, ENEMY_3 = 0xA00
};

/* Four tiles side by side to `to`, from the addresses in one half of a block. With a bank the length goes along in
   the same store; without, only the lengths, which every transfer uses up, are set again. */
static void send_row(u32 tiles, u16 to, u16 bank)
{
    wr16(VMADDL, to);
    wr16(A1T4L, rd16(tiles));
    wr16(A1T5L, rd16(tiles + 2));
    wr16(A1T6L, rd16(tiles + 8));
    wr16(A1T7L, rd16(tiles + 10));
    if (bank != SAME_BANK) {
        wr16(A1B4, bank);
        wr16(A1B5, bank);
        wr16(A1B6, bank);
        wr16(A1B7, bank);
    } else {
        wr8(DAS4L, TILE);
        wr8(DAS5L, TILE);
        wr8(DAS6L, TILE);
        wr8(DAS7L, TILE);
    }
    wr8(MDMAEN, FOUR_CHANNELS);
}

/* Two pieces: the upper row of tiles, then the lower. */
static void send_block(u32 block, u16 to, u16 bank)
{
    send_row(block, to, bank);
    send_row(block + 4, (u16)(to + 0x100), SAME_BANK);
}

/* As many blocks as the pieces need; an odd last piece takes a whole one. */
static void send_picture(u8 pieces, u32 list, const u16 *to, u8 most, u16 bank)
{
    for (u8 i = 0; i < most && pieces > 2 * i; i++) {
        send_block(list + (u32)BLOCK * i, to[i], i == 0 ? bank : SAME_BANK);
    }
}

/* An actor's body, straight from the ROM bank its record names. */
static void send_body(u16 who, u32 list, const u16 *to, u8 most)
{
    u8 pieces = LO(rd16(object_body_pieces + who));

    if (pieces != 0) {
        u8 bank = LO(rd16(object_body_tile_bank + who));
        send_picture(pieces, list, to, most, bank | TILE << 8);
    }
}

/* What an actor holds, or the effect it is under, unpacked in work RAM. The byte at $8D of the record asks for the
   last block by itself; it is cleared with a word, which writes the byte behind it back as it was. The bank is
   not set for that block: it is right only if something was sent before. */
static void send_held(u16 who, u32 list, const u16 *to)
{
    send_picture(LO(rd16(object_held_pieces + who)), list, to, HELD_BLOCKS, WORK_RAM);

    u16 last_block = rd16(object_held_last_block + who);
    while (LO(last_block) != 0) {
        wr16(object_held_last_block + who, last_block & 0xFF00);
        send_block(list + BLOCK * (HELD_BLOCKS - 1), to[HELD_BLOCKS - 1], SAME_BANK);
        last_block = rd16(object_held_last_block + who);
    }
}

/*
 * @routine C1:950D ScreenSendObjectTiles
 * WHAT IT DOES: Sends new tiles to video memory for the actors whose turn it is in this vertical blank.
 * HOW: Gets channels 4 to 7 ready for words to the video memory port, then jumps by the count of frames in $56.
 * There are three tables: one while $ED is 0, one while a boss is in play (bit 7 of $5C), whose body bank C2
 * draws, and one for a fight without one.
 * WAITS: no; it must be called in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void ScreenSendObjectTiles(void)
{
    enum { WORDS_TO_VRAM = 0x1801, STEP_AFTER_HIGH = 0x80, BOSS = 0x80 };

    wr8(DAS4H, 0);
    wr8(DAS5H, 0);
    wr8(DAS6H, 0);
    wr8(DAS7H, 0);
    wr16(DMAP4, WORDS_TO_VRAM);
    wr16(DMAP5, WORDS_TO_VRAM);
    wr16(DMAP6, WORDS_TO_VRAM);
    wr16(DMAP7, WORDS_TO_VRAM);
    wr8(VMAIN, STEP_AFTER_HIGH);

    u8 turn = (u8)(rd16(frame_turn) << 1);
    if (rd8(map_has_fights) == 0) {
        ScreenSendTilesPeaceTable(turn);
    } else if (rd8(boss_flags) & BOSS) {
        ScreenSendTilesBossTable(turn);
    } else {
        ScreenSendTilesFightTable(turn);
    }
}

/*
 * @routine C1:9566 ScreenSendBossFirst
 * WHAT IT DOES: The first enemy record's turn while a boss is in play.
 * HOW: ScreenSendBossRecord with its offset.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenSendBossFirst(void)
{
    ScreenSendBossRecord(ENEMY_1);
}

/*
 * @routine C1:956D ScreenSendBossSecond
 * WHAT IT DOES: The second enemy record's turn while a boss is in play.
 * HOW: ScreenSendBossRecord with its offset.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenSendBossSecond(void)
{
    ScreenSendBossRecord(ENEMY_2);
}

/*
 * @routine C1:9574 ScreenSendBossThird
 * WHAT IT DOES: The third enemy record's turn while a boss is in play.
 * HOW: ScreenSendBossRecord with its offset.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenSendBossThird(void)
{
    ScreenSendBossRecord(ENEMY_3);
}

/*
 * @routine C1:9579 ScreenSendBossRecord
 * WHAT IT DOES: Shares a blank between a boss's own pictures and the effect one of its records is under.
 * HOW: Without an effect ($E060 is 0) only what bank C2 has to send goes out. An effect with bit 7 set, a spell, has
 * its tiles sent. One below $80 does so only when $E061 asks for it, which is cleared, and then bank C2's
 * pictures go first.
 * WAITS: no.
 * Entry: x the record, $0600, $0800 or $0A00. Exit: nothing.
 */
void ScreenSendBossRecord(u16 who)
{
    enum { SPELL = 0x80 };
    u8 effect = rd8(object_effect + who);

    if (effect == 0) {
        ActorDoorBlank();
        return;
    }
    if (!(effect & SPELL)) {
        if (rd8(object_missiles_fly + who) == 0) {
            ActorDoorBlank();
            return;
        }
        wr8(object_missiles_fly + who, 0);
        ActorDoorBlank();
    }
    if (who == ENEMY_1) {
        ScreenSendEnemyFirstHeld();
    } else if (who == ENEMY_2) {
        EnemyTilesSendSecondHeld();
    } else {
        EnemyTilesSendThirdHeld();
    }
}

/*
 * @routine C1:95BC ScreenSendHeroBodies
 * WHAT IT DOES: The fourth frame's turn: the bodies of the three heroes and what the first one holds.
 * HOW: A body has at most two blocks, from the list at $0C00 to $7C00 in video memory; what is held has up to five,
 * from the list at $0C60 to $7440. The fifth can be asked for alone in $E08D.
 * WAITS: no; it must be called in the vertical blank.
 * Entry: channels 4 to 7 made ready. Exit: nothing.
 */
void ScreenSendHeroBodies(void)
{
    static const u16 body_1[] = { 0x7C00, 0x7C40 };
    static const u16 body_2[] = { 0x7C80, 0x7CC0 };
    static const u16 body_3[] = { 0x7E00, 0x7E40 };
    static const u16 held[HELD_BLOCKS] = { 0x7440, 0x7480, 0x74C0, 0x7600, 0x7640 };

    send_body(HERO_1, hero_body_tile_lists, body_1, 2);
    send_body(HERO_2, hero_body_tile_lists + 32, body_2, 2);
    send_body(HERO_3, ground_sines_low, body_3, 2);
    send_held(HERO_1, hero_held_tile_lists, held);
}

/*
 * @routine C1:99CB ScreenSendHeroHeld
 * WHAT IT DOES: The fifth frame's turn: what the second and the third hero hold.
 * HOW: Up to five blocks each, from the lists at $0CB0 and $0D00 to $7680 and $78C0 in video memory. The fifth can
 * be asked for alone in $E28D and $E48D.
 * WAITS: no; it must be called in the vertical blank.
 * Entry: channels 4 to 7 made ready. Exit: nothing.
 */
void ScreenSendHeroHeld(void)
{
    static const u16 held_2[HELD_BLOCKS] = { 0x7680, 0x76C0, 0x7800, 0x7840, 0x7880 };
    static const u16 held_3[HELD_BLOCKS] = { 0x78C0, 0x7A00, 0x7A40, 0x7A80, 0x7AC0 };

    send_held(HERO_2, ground_sines_negated_low + 48, held_2);
    send_held(HERO_3, ground_cosines_low_second, held_3);
}

/*
 * @routine C1:9D7F ScreenSendEnemyFirst
 * WHAT IT DOES: The first frame's turn in a fight: the first enemy, its body and what it holds.
 * HOW: An enemy's body has up to six blocks, from the list at $0E60 to $6400 in video memory. ScreenSendEnemyFirstHeld
 * does the rest.
 * WAITS: no; it must be called in the vertical blank.
 * Entry: channels 4 to 7 made ready. Exit: nothing.
 */
void ScreenSendEnemyFirst(void)
{
    static const u16 body[] = { 0x6400, 0x6440, 0x6480, 0x64C0, 0x6600, 0x6640 };

    send_body(ENEMY_1, enemy_tiles_1, body, 6);
    ScreenSendEnemyFirstHeld();
}

/*
 * @routine C1:9FAA ScreenSendEnemyFirstHeld
 * WHAT IT DOES: Sends what the first enemy holds, or the picture of the effect it is under.
 * HOW: Up to five blocks from the list at $0D60 to $6C80 in video memory. The fifth can be asked for alone in $E68D.
 * WAITS: no; it must be called in the vertical blank.
 * Entry: channels 4 to 7 made ready. Exit: nothing.
 */
void ScreenSendEnemyFirstHeld(void)
{
    static const u16 held[HELD_BLOCKS] = { 0x6C80, 0x6CC0, 0x6E00, 0x6E40, 0x6E80 };

    send_held(ENEMY_1, enemy_held_tile_list, held);
}
