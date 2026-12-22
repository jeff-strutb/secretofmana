/* What the setup scripts do in one go: placing a new actor, its colors, and clearing screen and tables. */
#include "som.h"

enum {
    FIRST_SETUP_ENEMY = 0x54,      /* number of the first enemy that is set up by a script */
    LIST_END = 0xFF,
    ZERO_BYTE = VER(0x0D52, 0x0D27), ZERO_BANK = 0xC2,  /* a byte 0 in ROM, read again and again to clear */
    DMA_CHANNEL_7 = 0x80,
    DMA_FIXED_ONE = 0x08, DMA_FIXED_TWO = 0x09,         /* source stands still; one or two registers */
    DMA_TO_WORK_RAM = 0x80, DMA_TO_VRAM = 0x18,
    BLANK_TILE = 0x0300
};

/*
 * @routine C2:2293 ActorPlaceFromMap
 * WHAT IT DOES: Makes a new actor ready: its place from the map's list, no movement, its enemy data
 * and its colors.
 * HOW: The list's entry (offset in $0FA6) gives the place in steps of 16 dots and 12 bits for $72,
 * the event started when it is beaten. Fractions, height and other fields are cleared.
 * WAITS: as the routine that loads the enemy's data does.
 * Entry: actor, its record. Exit: the low byte of X.
 */
u8 ActorPlaceFromMap(u16 actor)
{
    u16 entry, place;

    wr16(actor_now, actor);
    entry = rd16(setup_enemy_entry);
    place = rd16(place_tile_x + entry) & 0x007F;
    wr16(actor_map_x + actor, (u16)(place << 4));
    place = rd16(place_tile_y + entry) & 0x007F;
    wr16(actor_map_y + actor, (u16)(place << 4));
    wr16(actor_end_event + actor, rd16(place_event + entry) & 0x0FFF);
    wr16(actor_variant + actor, rd16(setup_variant));
    wr16(actor_in_use + actor, 0x0001);
    wr16(actor_x_part + actor, 0);
    wr16(actor_y_part + actor, 0);
    wr16(actor_feet + actor, 0);
    wr16(actor_screen_y + actor, rd16(actor_map_y + actor));
    wr16(actor_struck_marks + actor, 0);
    wr16(actor_first_piece_look + actor, 0x3000);
    wr16(actor_effect + actor, 0);
    wr8(actor_height + 1 + actor, 0);
    wr8(actor_colour_pace + actor, 0);
    wr8(actor_object_height + actor, 0);
    wr8(actor_facing + actor, 0x01);
    EnemyDoorLoadValues((u8)rd16(setup_enemy), actor);
    ActorLoadColors(rd16(setup_enemy));
    return (u8)ActorTouchesWall(rd16(actor_now)).x;
}

/*
 * @routine C2:2309 ActorLoadColors
 * WHAT IT DOES: Loads the color sets of a new enemy and notes in its record where they went.
 * HOW: The table at CA:BE00 gives a list in bank C1: pairs of a set and the number of its colors, ended
 * by $FF. Each set is moved up by how many enemies are already in play ($0FA4), and its number goes
 * into the record from $18 on.
 * WAITS: no.
 * Entry: enemy, the enemy's number, $54 and up. Exit: nothing.
 */
void ActorLoadColors(u16 enemy)
{
    u16 index = (u16)((enemy - FIRST_SETUP_ENEMY) << 1);
    u16 field, moved_by;

    wr16(command_pointer + 1, 0xC100);
    wr16(command_pointer, rd16(enemy_color_lists + index));
    field = rd16(actor_now);
    moved_by = rd16(setup_enemies_before);
    wr16(actor_tile_and_palette + field, moved_by);
    wr16(strike_hero, moved_by);
    for (;; field++) {
        u8 set = (u8)rd16(rd24(command_pointer));
        u16 colors;

        inc16(command_pointer);
        if (set == LIST_END) {
            return;
        }
        set = (u8)(set + rd8(strike_hero));
        wr8(actor_palettes + field, set);
        colors = rd16(rd24(command_pointer)) & 0x00FF;
        inc16(command_pointer);
        (void)EffectColorsLoad(colors, set);
    }
}

/*
 * @routine C2:234B ActorSetupBlankLayer
 * WHAT IT DOES: Command 23 of the setup scripts: empties a background map, in work RAM and in video RAM.
 * HOW: 512 times the tile word $0300 at 7F:BC00, 2048 times the same at VRAM $3800.
 * WAITS: no.
 * Entry: nothing. Exit: the low byte of the last count, 0.
 */
u8 ActorSetupBlankLayer(void)
{
    u16 count;

    wr16(WMADDL, 0xBC00);
    wr8(WMADDH, 0x01);
    for (count = 0; count != 0x0200; count++) {
        wr8(WMDATA, LO(BLANK_TILE));
        wr8(WMDATA, HI(BLANK_TILE));
    }
    wr16(VMADDL, 0x3800);
    for (count = 0; count != 0x0800; count++) {
        wr16(VMDATAL, BLANK_TILE);
    }
    return (u8)count;
}

/*
 * @routine C2:238A ActorSetupClearRecords
 * WHAT IT DOES: Command 24 of the setup scripts: clears the actors' records from 7E:EC00 on, 4224 bytes,
 * and the 512 bytes at 7E:0E60.
 * HOW: Transfers a 0 from ROM again and again.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorSetupClearRecords(void)
{
    wr16(WMADDL, 0xEC00);
    wr16(A1T7L, ZERO_BYTE);
    wr16(DAS7L, 0x1080);
    wr8(WMADDH, 0x00);
    wr8(DMAP7, DMA_FIXED_ONE);
    wr8(BBAD7, DMA_TO_WORK_RAM);
    wr8(A1B7, ZERO_BANK);
    wr8(MDMAEN, DMA_CHANNEL_7);
    wr16(WMADDL, 0x0E60);
    wr16(DAS7L, 0x0200);
    wr8(MDMAEN, DMA_CHANNEL_7);
}

/*
 * @routine C2:23F0 ActorSetupClearTurnLayer
 * WHAT IT DOES: Command 27 of the setup scripts: clears the 1024 bytes at 7F:BC00 and the first half of
 * video RAM, where a mode 7 picture goes.
 * HOW: Transfers a 0 from ROM again and again, 32768 bytes to VRAM $0000.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorSetupClearTurnLayer(void)
{
    wr16(WMADDL, 0xBC00);
    wr16(A1T7L, ZERO_BYTE);
    wr16(DAS7L, 0x0400);
    wr8(WMADDH, 0x01);
    wr8(DMAP7, DMA_FIXED_ONE);
    wr8(BBAD7, DMA_TO_WORK_RAM);
    wr8(A1B7, ZERO_BANK);
    wr8(MDMAEN, DMA_CHANNEL_7);
    wr16(VMADDL, 0x0000);
    wr16(A1T7L, ZERO_BYTE);
    wr16(DAS7L, 0x8000);
    wr8(DMAP7, DMA_FIXED_TWO);
    wr8(BBAD7, DMA_TO_VRAM);
    wr8(A1B7, ZERO_BANK);
    wr8(MDMAEN, DMA_CHANNEL_7);
}
