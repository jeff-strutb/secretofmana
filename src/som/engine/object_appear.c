/* The people and monsters of a place: read in with the map, and brought into play near the picture. */
#include "som.h"

enum {
    RECORD = 0x200, HEROES_END = 0x600,
    PLACE = 0x10, PLACES = 0x30, PLACES_END = PLACE * PLACES
};

/*
 * @routine C0:DCDC ObjectPlacesStart
 * WHAT IT DOES: Sets up all objects of a place that is being entered.
 * HOW: The map's object list has its count at $7EE800, its address at $E802 and
 * its bank at $E804. More than 48 objects stop the game in an endless loop, a
 * trap for the people who made the maps. All records are emptied, the list is
 * read, and those near the picture come into play.
 * WAITS: for ever when there are too many objects; else no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectPlacesStart(void)
{
    u8 count = rd8(object_count_or_ground);
    wr8(place_count, count);
    if (count > PLACES) {
        for (;;) {
        }
    }
    wr8(scratch_p, rd8(map_object_list + 2));
    ObjectRecordsClear();
    ObjectPlacesRead();
    ObjectPlacesFill();
}

/*
 * @routine C0:DCFC ObjectPlacesRead
 * WHAT IT DOES: Reads the map's list of objects into the table at $C800.
 * HOW: 8 bytes an object in ROM, 16 in work RAM. When bit 7 of $E8 is set the
 * places the objects had before are put back from the copy at $CD70, three bytes
 * each; the bit is cleared.
 * WAITS: no.
 * Entry: the list's address from $0D, the count in $BC. Exit: nothing.
 */
void ObjectPlacesRead(void)
{
    enum { KEEP_PLACES = 0x80, KEPT = 3 };

    wr8(place_next, 0);
    u8 count = rd8(place_count);
    wr8(scratch_e, count);
    if (count == 0) {
        clear8(map_arrival_kind, KEEP_PLACES);
        return;
    }
    u16 entry = 0;
    do {
        ObjectPlaceRead(entry);
        wr16(scratch_n, (u16)(rd16(scratch_n) + 8));
        entry += PLACE;
    } while (dec8(scratch_e) != 0);

    u8 flags = rd8(map_arrival_kind);
    wr8(map_arrival_kind, (u8)(flags & ~KEEP_PLACES));
    if (!(flags & KEEP_PLACES)) {
        return;
    }
    entry = 0;
    for (u16 kept = 0; kept < KEPT * PLACES; kept += KEPT) {
        wr16(place_table + 10 + entry, rd16(return_places + kept));
        wr8(place_looks + entry, rd8(return_places + 2 + kept));
        entry += PLACE;
    }
}

/*
 * @routine C0:DD55 ObjectPlaceRead
 * WHAT IT DOES: Reads one object of the map's list into its 16 bytes at $C800.
 * HOW: The 8 bytes go to offset 8. The top bits of the two bytes that hold the
 * place are flags; they are gathered at offset 7, that of the second byte in bit
 * 7, that of the first in bit 6. The first byte becomes 1: waiting to appear.
 * WAITS: no.
 * Entry: x the offset in the table, the address in ROM from $0D. Exit: nothing.
 */
void ObjectPlaceRead(u16 x)
{
    u32 from = rd24(scratch_n);

    wr16(place_table + 8 + x, rd16(from));
    u16 place = rd16(from + 2);
    wr16(place_table + 10 + x, place);
    wr16(place_looks + x, rd16(from + 4));
    wr16(place_table + 14 + x, rd16(from + 6));

    u8 low = LO(place) >> 1;
    wr8(scratch_a, low);
    u8 high = HI(place) & 0x80;
    high |= rd8(scratch_a);
    wr8(place_flags + x, high & 0xC0);
    wr8(place_table + x, 1);
}

/*
 * @routine C0:DD8B ObjectPlacesFill
 * WHAT IT DOES: Fills the object records with the objects near the picture when
 * a place is entered.
 * HOW: Nine records behind the heroes', or three when bit 7 of $ED is set. For
 * each the table is searched from its start. Stops when a boss has started (bit
 * 7 of $5C).
 * WAITS: no.
 * Entry: the count of objects in $BC. Exit: nothing.
 */
void ObjectPlacesFill(void)
{
    u16 record = HEROES_END;
    u8 left = rd8(map_has_fights) & 0x80 ? 3 : 9;

    do {
        wr8(scratch_m, rd8(place_count));
        ObjectAreaAtStart();
        record = (u16)(ObjectPlacesSearch(0, record, 0, false).x + RECORD);
        if (rd8(boss_flags) & 0x80) {
            return;
        }
    } while (--left != 0);
}

/*
 * @routine C0:DDBE ObjectPlacesSearch
 * WHAT IT DOES: Looks through the table for an object to bring into play in a
 * free record.
 * HOW: Passes over those already in play (bit 7), up to the number in $0C, the
 * first free entry or the end of the table, and stops at the first that appears.
 * WAITS: no.
 * Entry: x the free record, y the entry to begin with; of a only the high byte
 * is handed on, v too. Exit: a, x, y and v as the last step leaves them.
 */
struct r_a16_x16_y16_v ObjectPlacesSearch(u16 a, u16 x, u16 y, bool v)
{
    u16 last = a;

    for (;;) {
        u8 state = rd8(place_table + y);
        last = W(HI(last), state);
        if (state == 0) {
            break;
        }
        if (!(state & 0x80)) {
            struct r_a16_x16_y16_c_v tried = ObjectAppear(x, y, v);
            last = tried.a;
            x = tried.x;
            y = tried.y;
            v = tried.v;
            if (tried.c) {
                break;
            }
        }
        if (dec8(scratch_m) == 0) {
            break;
        }
        y += PLACE;
        last = y;
        v = false;
        if (y >= PLACES_END) {
            break;
        }
    }
    return (struct r_a16_x16_y16_v){ last, x, y, v };
}

/* The middle of a tile, in dots. */
static u16 tile_middle(u16 tile)
{
    return (u16)((tile & 0x7F) << 4) | 4;
}

/* Which way an object looks at first, from the top two bits of its looks: the
   third is the second turned over, and the fourth is the plain third. */
static u8 first_facing(u8 looks)
{
    u8 facing = looks >> 6;

    if (facing == 3) {
        return 2;
    }
    return facing == 2 ? 0x82 : facing;
}

/*
 * @routine C0:DDE3 ObjectAppear
 * WHAT IT DOES: Brings an object of the map into play if its turn has come.
 * HOW: The story flags must allow it, and unless bit 6 of its flags is set it
 * must lie in the area worked out before. Kinds $57 to $7F are bosses: the boss
 * code gets the place in dots and bit 7 of $5C is set. For all others the record
 * is emptied from $02 to $61 and filled from the table: place in the middle of
 * the tile, kind, plane, facing (0 when bit 5 of $71 says so), one of the
 * palettes. The entry and the record name each other. A map with bit 7 of $ED
 * loads its pictures and colours another way.
 * WAITS: no.
 * Entry: x the free record, y the entry in the table, v only handed on. Exit:
 * carry set when the object came into play; a, x, y and v as the last step
 * leaves them.
 */
struct r_a16_x16_y16_c_v ObjectAppear(u16 x, u16 y, bool v)
{
    enum { BOSS_FIRST = 0x57, BOSS_END = 0x80, CLEAR_FROM = 0x02, CLEAR_BYTES = 0x60 };

    u8 everywhere = rd8(place_flags + y) & 0x40;
    struct r_a16_c allowed = EventFlagInRange(y);
    if (!allowed.c) {
        return (struct r_a16_x16_y16_c_v){ allowed.a, x, y, false, v };
    }
    if (!everywhere) {
        struct r_a8_c_v near = ObjectPlaceInArea(y);
        v = near.v;
        if (!near.c) {
            return (struct r_a16_x16_y16_c_v){ W(HI(allowed.a), near.a), x, y, false, v };
        }
    }

    u8 kind = rd8(place_table + 13 + y);
    if (kind >= BOSS_FIRST && kind < BOSS_END) {
        wr8(boss_flags, 0x80);
        wr16(boss_start_x, (u16)((rd16(place_table + 10 + y) & 0x7F) << 4));
        wr16(boss_start_y, (u16)((rd16(place_table + 11 + y) & 0x7F) << 4));
        struct r_a16_x16_y16 boss = ActorDoorBigSetup(LO(x));
        return (struct r_a16_x16_y16_c_v){ boss.a, boss.x, boss.y, true, v };
    }

    wr8(object_state + x, 1);
    wr8(object_effect_done + x, 0);
    if (rd8(object_asleep + x) != 0) {
        ObjectNotePlace(x);
    }
    for (u16 i = 0; i < CLEAR_BYTES; i += 2) {
        wr16(object_state + CLEAR_FROM + (u16)(x + i), 0);
    }
    wr16(object_event + x, rd16(place_table + 14 + y));
    u16 looks_and_kind = rd16(place_looks + y);
    wr16(object_place_looks + x, looks_and_kind);
    wr8(object_lift + x, 0);
    wr8(object_effect + x, 0);
    wr8(object_missiles_fly + x, 0);
    wr8(object_colours + x, 0);
    wr8(palette_cycle_flags + x, 0);
    wr8(part_cycle_flags + x, 0);
    wr8(object_spell_waits + x, 0);
    kind = HI(looks_and_kind);
    wr8(object_body_kind + x, kind);
    wr8(object_body_bank + x, kind & 0x80 ? 0xD2 : 0xD3);
    wr8(object_body_pieces + x, 0);
    ObjectCopyKindValuesFar(x);

    wr16(object_frame_list + x, rd16(shape_frame_lists + 32));
    wr16(object_x + x, tile_middle(rd16(place_table + 10 + y)));
    wr16(object_y + x, tile_middle(rd16(place_table + 11 + y)));
    wr16(object_place + x, y);
    wr16(place_record + y, x);
    wr8(object_place_flags + x, rd8(place_flags + y));
    wr8(place_table + y, 0x81);

    u8 looks = rd8(object_place_looks + x);
    wr8(object_plane + x, (u8)(looks << 4) & 0x80);
    wr8(object_facing + x, first_facing(looks));
    if (rd8(object_body_traits + x) & 0x20) {
        wr8(object_facing + x, 0);
    }
    wr8(object_animation + x, 0);
    wr8(object_animated + x, 0xFF);

    u8 mode = rd8(map_has_fights);
    v = (mode & 0x40) != 0;
    if (mode & 0x80) {
        (void)ObjectSetPriority(W(HI(x), looks), x);
        return ObjectLoadColoursAndLook(x);
    }

    wr8(scratch_a, (looks & 0x30) >> 3);
    u8 colours = rd8(object_body_tile + 1 + x) & 0xF9;
    colours |= rd8(scratch_a);
    wr8(object_body_tile + 1 + x, colours);
    u16 palette = (u16)(((colours & 0x0E) << 4) + 2);
    wr16(object_colours_at + x, palette);
    u16 last = ObjectSetPriority(palette, x);
    struct r_a16_y16 pictured = ActorDoorScriptStart(W(HI(last), rd8(object_place_kind + x)), x);
    return (struct r_a16_x16_y16_c_v){ pictured.a, x, pictured.y, true, v };
}

/*
 * @routine C0:DF48 ObjectLoadColoursAndLook
 * WHAT IT DOES: Loads an object's colours, then its shape and pictures.
 * HOW: Two calls.
 * WAITS: no.
 * Entry: x the record's offset. Exit: a, x, y and v as the last call leaves
 * them, carry set.
 */
struct r_a16_x16_y16_c_v ObjectLoadColoursAndLook(u16 x)
{
    ObjectLoadColoursFar(x);
    struct r_a16_x16_y16_v loaded = ObjectLoadKind(x);
    return (struct r_a16_x16_y16_c_v){ loaded.a, loaded.x, loaded.y, true, loaded.v };
}

/*
 * @routine C0:DF51 ObjectLoadColoursAndLookFar
 * WHAT IT DOES: Door to the loading of colours and pictures for other banks.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: x the record's offset. Exit: x, y and v as the routine leaves them.
 */
struct r_x16_y16_v ObjectLoadColoursAndLookFar(u16 x)
{
    struct r_a16_x16_y16_c_v loaded = ObjectLoadColoursAndLook(x);
    return (struct r_x16_y16_v){ loaded.x, loaded.y, loaded.v };
}

/*
 * @routine C0:DF55 ObjectSetPriority
 * WHAT IT DOES: Sets whether the layers of the map cover an object that has just
 * appeared.
 * HOW: The low three bits of its looks: 4 to 7 give the priority themselves. For
 * 0 to 3 it is 2 to begin with and then taken from the ground it stands on. The
 * priority is in bits 4 and 5 of $8B of the record.
 * WAITS: no.
 * Entry: x the record's offset; only the high byte of a is handed on. Exit: a,
 * of which only the high byte is wanted.
 */
u16 ObjectSetPriority(u16 a, u16 x)
{
    u8 way = rd8(object_place_looks + x) & 0x07;

    if (way < 4) {
        wr8(object_body_tile + 1 + x, (rd8(object_body_tile + 1 + x) & 0xCF) | 0x20);
        return ObjectLookUpGroundFar(x);
    }
    wr8(scratch_a, (u8)((way & 0x03) << 4));
    u8 look = rd8(object_body_tile + 1 + x) & 0xCF;
    look |= rd8(scratch_a);
    wr8(object_body_tile + 1 + x, look);
    return W(HI(a), look);
}

/* Tiles from an edge of the area to an object, on a map that joins up with
   itself. `v` is the overflow the processor has after the sums. */
static u8 tiles_from_edge(u8 at, u32 edge, u32 map_tiles, bool *v)
{
    u8 from = rd8(edge);
    u8 tiles = (u8)(at - from);

    *v = ((at ^ from) & (at ^ tiles) & 0x80) != 0;
    if (at < from) {
        u8 before = tiles, size = rd8(map_tiles);
        tiles += size;
        *v = (~(before ^ size) & (before ^ tiles) & 0x80) != 0;
    }
    return tiles;
}

/*
 * @routine C0:DF85 ObjectPlaceInArea
 * WHAT IT DOES: Tells whether an object of the map's table lies in the area that
 * is being looked at.
 * HOW: The area has its corner in $04 and $05 on the first plane, in $06 and $07
 * on the second (bit 3 of the object's looks), its width in $08 and its height in
 * $09, all in tiles. Both planes wrap at the size of the first layer.
 * WAITS: no.
 * Entry: y the entry in the table. Exit: carry set when it does; a and v from
 * the last sum.
 */
struct r_a8_c_v ObjectPlaceInArea(u16 y)
{
    bool second_plane = (rd8(place_looks + y) & 0x08) != 0;
    struct r_a8_c_v near = { 0, false, false };

    near.a = tiles_from_edge(rd8(place_table + 10 + y) & 0x7F, second_plane ? scratch_g : scratch_e, layer_1_tiles_x, &near.v);
    if (near.a >= rd8(scratch_i)) {
        return near;
    }
    near.a = tiles_from_edge(rd8(place_table + 11 + y) & 0x7F, second_plane ? scratch_h : scratch_f, layer_1_tiles_y, &near.v);
    near.c = near.a < rd8(scratch_i + 1);
    return near;
}

/*
 * @routine C0:DFD4 ObjectPlacesLookAhead
 * WHAT IT DOES: Looks in play for an object that should appear just outside the
 * picture, for a record that is free.
 * HOW: Only an eighth of the table is gone through each time, from a place that
 * moves on by as much. Nothing while $FF, $52 or bit 2 of $E8 is set.
 * WAITS: no.
 * Entry: x the free record; of a only the high byte is handed on, y and v too.
 * Exit: a, x (its low byte), y and v as the search leaves them.
 */
struct r_a16_x8_y16_v ObjectPlacesLookAhead(u16 a, u16 x, u16 y, bool v)
{
    u8 held = rd8(leave_state);
    held |= rd8(logo_stage);
    if (held == 0) {
        held = rd8(map_arrival_kind) & 0x04;
    }
    if (held != 0) {
        return (struct r_a16_x8_y16_v){ W(HI(a), held), LO(x), y, v };
    }
    if (rd8(place_count) == 0) {
        return (struct r_a16_x8_y16_v){ W(HI(a), 0), LO(x), y, v };
    }
    ObjectAreaAhead();

    u8 some = (u8)((rd8(place_count) >> 3) + 1);
    wr8(scratch_m, some);
    u8 before = rd8(place_next);
    u8 next = (u8)(some + before);
    v = (~(some ^ before) & (some ^ next) & 0x80) != 0;
    u8 count = rd8(place_count);
    if (next >= count) {
        u8 past = next;
        next -= rd8(place_count);
        v = ((past ^ count) & (past ^ next) & 0x80) != 0;
    }
    wr8(place_next, next);
    u16 entry = (u16)(next * PLACE);
    struct r_a16_x16_y16_v found = ObjectPlacesSearch(entry, x, entry, v);
    return (struct r_a16_x8_y16_v){ found.a, LO(found.x), found.y, found.v };
}

/*
 * @routine C0:E00C ObjectReplace
 * WHAT IT DOES: Takes an object out of play and fills its record with the first
 * object of the table that may appear anywhere.
 * HOW: The place of the old one is noted in the table. The area is made as large
 * as it can be, so that only the story flags decide.
 * WAITS: no.
 * Entry: x the record's offset. Exit: nothing.
 */
void ObjectReplace(u16 x)
{
    if (rd8(object_state + x) != 0) {
        wr8(object_state + x, 0);
        ObjectNotePlace(x);
    }
    wr8(object_asleep + x, 0);
    wr8(scratch_m, rd8(place_count));
    wr16(scratch_e, 0);
    wr16(scratch_g, 0);
    wr16(scratch_i, 0xFFFF);
    (void)ObjectPlacesSearch(0xFFFF, x, 0, false);
}

/*
 * @routine C0:E034 ObjectLoadKindFar
 * WHAT IT DOES: Door to the loading of an object's shape and pictures for other
 * banks.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: x the record's offset. Exit: y and v as the routine leaves them.
 */
struct r_y16_v ObjectLoadKindFar(u16 x)
{
    struct r_a16_x16_y16_v loaded = ObjectLoadKind(x);
    return (struct r_y16_v){ loaded.y, loaded.v };
}

/*
 * @routine C0:E038 ObjectLoadKind
 * WHAT IT DOES: Loads what belongs to an object's kind: its values, its shape
 * and colours, its pictures.
 * HOW: Three calls. The second leaves the record's offset in $14, which the
 * third goes by.
 * WAITS: no.
 * Entry: x the record's offset, the kind at $3D of the record. Exit: a and y
 * from the last call, x the offset in $14, v from the second call.
 */
struct r_a16_x16_y16_v ObjectLoadKind(u16 x)
{
    EnemyDoorLoadValues(rd8(object_place_kind + x), x);
    struct r_a16_y16_c_v look = ObjectLoadLook(x);
    u16 who = rd16(object_now);
    struct r_a16_y16 pictured = ActorDoorScriptStart(W(HI(look.a), rd8(object_place_kind + who)), who);
    return (struct r_a16_x16_y16_v){ pictured.a, who, pictured.y, look.v };
}

/*
 * @routine C0:E2E1 ObjectNotePlace
 * WHAT IT DOES: Writes an object's place back into the map's table, so that it
 * appears again where it was, and frees its entry.
 * HOW: The place in tiles, the plane as bit 3 of the looks; bit 7 of the entry's
 * first byte is cleared.
 * WAITS: no.
 * Entry: x the record's offset. Exit: nothing.
 */
void ObjectNotePlace(u16 x)
{
    wr16(scratch_a, (rd16(object_x + x) >> 4) & 0x7F);
    u16 tiles = (u16)((rd16(object_y + x) >> 4 & 0x7F) << 8);
    tiles |= rd16(scratch_a);
    u16 entry = rd16(object_place + x);
    wr16(place_table + 10 + entry, tiles);

    wr8(scratch_a, (rd8(object_plane + x) & 0x80) >> 4);
    u8 looks = rd8(place_looks + entry) & 0xF7;
    looks |= rd8(scratch_a);
    wr8(place_looks + entry, looks);
    clear8(place_table + entry, 0x80);
}
