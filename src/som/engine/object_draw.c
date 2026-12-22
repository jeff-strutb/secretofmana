/* Drawing all objects into the sprite table, in the order in which they cover each other. */
#include "som.h"

enum {
    HEROES_END = 0x600, HELD_PIECES = 0xE0D0,
    MENU_OPEN = 0x40 /* in $ED: the heroes are drawn without what they hold */
};

/*
 * @routine C0:E324 SpritePutPiecesFar
 * WHAT IT DOES: Door for other banks to the routine that puts pieces of a picture
 * into the sprite table.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: x the address of the pieces in bank 7E, their number in $02, the origin
 * in $04 and $06. Exit: nothing.
 */
void SpritePutPiecesFar(u16 x)
{
    (void)SpritePutPieces(0, x);
}

/*
 * @routine C0:E328 ObjectDrawForMenuFar
 * WHAT IT DOES: Door for other banks to the drawing of the objects behind a menu.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectDrawForMenuFar(void)
{
    ObjectDrawForMenu();
}

/*
 * @routine C0:E32C ObjectDrawForMenu
 * WHAT IT DOES: Draws the objects once more, leaving the first 64 sprites free.
 * HOW: Sets $ED to $40 for the time, so that nothing held is drawn, and starts
 * the sprite table at sprite 64.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ObjectDrawForMenu(void)
{
    u8 mode = rd8(map_has_fights);

    wr8(map_has_fights, MENU_OPEN);
    (void)SpriteTableClear();
    wr8(sprite_next + 1, 0x01);
    wr8(sprite_next, 0);
    wr8(sprite_high_byte, 0x10);
    wr8(sprite_high_bit, 0x01);
    (void)ObjectDrawAll();
    wr8(map_has_fights, mode);
}

/*
 * @routine C0:E351 SpriteTableClearFar
 * WHAT IT DOES: Door for other banks to the clearing of the sprite table.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: nothing. Exit: a as the routine leaves it.
 */
u16 SpriteTableClearFar(void)
{
    return SpriteTableClear().a;
}

/*
 * @routine C0:E355 SpriteTableClear
 * WHAT IT DOES: Empties the sprite table and sorts the objects for drawing.
 * HOW: All 128 sprites go to line 224, below the picture. The table of ninth x
 * bits is cleared, and $20 bytes more behind it. The first free sprite is number
 * 0. The bit for the first sprite is stored as 0, although 1 had been loaded for
 * it. The sorting follows.
 * WAITS: no.
 * Entry: nothing. Exit: a and x as the sorting leaves them.
 */
struct r_a16_x16 SpriteTableClear(void)
{
    enum { TABLE_BYTES = 0x200, HIGH_BYTES = 0x40, OUT_OF_SIGHT = 0xE0FF };

    for (u16 i = 0; i < TABLE_BYTES; i += 4) {
        wr16(sprite_table + i, OUT_OF_SIGHT);
    }
    for (u8 i = HIGH_BYTES; i != 0; i--) {
        wr8(sprite_high_table + i - 1, 0);
    }
    wr8(sprite_next, 0);
    wr8(sprite_next + 1, 0);
    wr8(sprite_high_byte, 0);
    wr8(sprite_high_bit, 0);
    return ObjectSortDrawOrder(0xFF);
}

/*
 * @routine C0:E382 ObjectCountHidden
 * WHAT IT DOES: Counts down the time for which an object is hidden.
 * HOW: By two each time; at 0 or below the object is drawn again.
 * WAITS: no.
 * Entry: a the count, x the record's offset. Exit: carry set while it is hidden.
 */
bool ObjectCountHidden(u8 a, u16 x)
{
    u8 left = (u8)(a - 2);

    wr8(object_hidden + x, left);
    return !(left & 0x80) && left != 0;
}

/* Draws the objects of a sorted list from its end. Gives back the place in the
   list where it stopped. */
static u8 draw_list(u32 list, u32 bytes_used)
{
    u16 at = rd16(bytes_used);

    if (at == 0) {
        return 0;
    }
    at -= 2;
    do {
        (void)ObjectDraw(0, rd16(list + at));
        at -= 2;
    } while (!(at & 0x8000));
    return LO(at);
}

/*
 * @routine C0:E38E ObjectDrawAll
 * WHAT IT DOES: Draws the heroes' icons and all objects into the sprite table.
 * HOW: The sprites that come first cover the others, so each list is gone through
 * from its end, where the objects lowest on the screen are; the objects of the
 * upper plane come before the others. A boss in play (bit 7 of $5C) has a
 * routine of its own afterwards.
 * WAITS: no.
 * Entry: the lists sorted. Exit: y as the last loop or the boss's routine leaves
 * it.
 */
u8 ObjectDrawAll(void)
{
    ScreenIconsDrawFar();
    (void)draw_list(draw_list_1, draw_list_1_bytes);
    u8 at = draw_list(draw_list_0, draw_list_0_bytes);
    if (rd8(boss_flags) & 0x80) {
        at = ActorDoorStepBetween();
    }
    return at;
}

/*
 * @routine C0:E3CF ObjectDraw
 * WHAT IT DOES: Draws one object: its body, what it holds and its shadow.
 * HOW: While a boss is in play the records behind the heroes belong to bank C2,
 * which draws them; the first three of them may have a held picture of their own
 * before that. All others are drawn here, unless bit 7 of their state is set.
 * WAITS: no.
 * Entry: a is not used, x the record's offset. Exit: a the last byte worked on.
 */
u8 ObjectDraw(u8 a, u16 x)
{
    enum { BOSS_PARTS_END = 0xC00 };

    (void)a;
    wr16(object_now, x);
    if (x >= HEROES_END && (rd8(boss_flags) & 0x80)) {
        if (rd8(object_state + x) == 0) {
            return 0;
        }
        if (x < BOSS_PARTS_END && rd8(object_effect + x) != 0) {
            ObjectDrawHeldAndBody(x);
        }
        return ActorDoorShowOne(x);
    }
    u8 state = rd8(object_state + x);
    if (state == 0 || (state & 0x80)) {
        return state;
    }
    ObjectDrawPlaced(x);
    return SpritePutShadow(x);
}

/* An object's place on the screen. One that lies before the picture's edge is
   taken a map's size further on when that brings it near the other edge. */
static void place_on_screen(u32 place, u32 camera, u32 map_size, u16 near, u32 screen)
{
    u16 at = rd16(place), edge = rd16(camera);
    u16 seen = (u16)(at - edge);

    wr16(screen, seen);
    if (at < edge) {
        seen += rd16(map_size);
        if (seen < near) {
            wr16(screen, seen);
        }
    }
}

/*
 * @routine C0:E40E ObjectDrawPlaced
 * WHAT IT DOES: Works out where an object is on the screen, then draws its body
 * and what it holds.
 * HOW: The place on the map less that of the layer it is on. A hidden object
 * stops here. In the flags at $0E bit 7 hides it too, and bits 0 and 1 make it
 * tremble sideways and up and down in every second frame until the count at $39
 * has run out. The effects of its condition ($61) are drawn unless a menu is
 * open.
 * WAITS: no.
 * Entry: x the record's offset. Exit: nothing.
 */
void ObjectDrawPlaced(u16 x)
{
    enum { NEAR_ACROSS = 0x180, NEAR_DOWN = 0x140 };

    if (rd8(object_plane + x) & 0x80) {
        place_on_screen(object_x + x, map_second_scroll_x, map_wrap_width, NEAR_ACROSS, object_screen_x + x);
        place_on_screen(object_y + x, map_second_scroll_y, map_wrap_height, NEAR_DOWN, object_screen_y + x);
    } else {
        place_on_screen(object_x + x, map_scroll_x, map_wrap_width, NEAR_ACROSS, object_screen_x + x);
        place_on_screen(object_y + x, map_scroll_y, map_wrap_height, NEAR_DOWN, object_screen_y + x);
    }

    u8 hidden = rd8(object_hidden + x);
    if (hidden != 0 && ObjectCountHidden(hidden, x)) {
        return;
    }
    u8 look = rd8(object_look_flags + x);
    if (look & 0x80) {
        return;
    }
    if (look & 0x03) {
        if (dec8(object_tremble_time + x) == 0) {
            wr8(object_look_flags + x, rd8(object_look_flags + x) & 0xF0);
        } else if (!(rd8(frame_counter) & 1)) {
            look = rd8(object_look_flags + x);
            wr8(object_screen_x + x, (look & 1) ^ rd8(object_screen_x + x));
            wr8(object_screen_y + x, (look & 2) >> 1 ^ rd8(object_screen_y + x));
        }
    }
    if (rd8(object_missiles_fly + x) != 0 && !(rd8(map_has_fights) & MENU_OPEN)) {
        WeaponMissilesDraw(x);
    }
    ObjectDrawHeldAndBody(x);
}

/* The origin of a picture that flies free of its owner: its own place from the
   record, seen from the place of an object, y less that object's height. The
   carry of the difference goes on into the last sum. */
static void origin_from(u16 x, u16 who)
{
    wr16(scratch_e, (u16)(rd16(object_free_x + x) + rd16(object_screen_x + who)));
    u16 height = rd16(object_height + who) & 0x7F;
    height += rd16(object_lift + who);
    bool carry = true;
    u16 down = sub16(rd16(object_free_y + x), height, &carry);
    wr16(scratch_g, add16(down, rd16(object_screen_y + who), &carry));
}

/* Puts the held picture at the origin into the sprite table, then the body. */
static void put_held_then_body(u16 x)
{
    u16 pieces = x | HELD_PIECES;
    struct r_a8_x16 put = SpritePutPieces(LO(pieces), pieces);
    SpritePutBodyUnlessDone(put.a);
}

/*
 * @routine C0:E4C1 ObjectDrawHeldAndBody
 * WHAT IT DOES: Draws an object's body together with what it holds, throws or
 * casts, in the order in which they cover each other.
 * HOW: The body alone when there are no pieces, when a menu is open, for objects
 * behind the heroes unless bit 7 of $ED is set, and with certain conditions
 * ($C5 at $191 of the record). A weapon in the hand ($60 is 0 or $20, or $2F is
 * set) is drawn before or after the body by bit 7 of $24. Other actions have a
 * place of their own at $118 and $11A: seen from the object, from another whose
 * record is at $10C, or on the screen itself, by bits 5 and 4 of $28. $E0 and
 * some later steps of an action are left to routines of their own. Bit 5 of $0E
 * leaves it out in every second frame.
 * WAITS: no.
 * Entry: x the record's offset, the same in $14. Exit: nothing.
 */
void ObjectDrawHeldAndBody(u16 x)
{
    enum { IN_HAND = 0x20, FREE_1 = 0x40, FREE_2 = 0x80, OWN_ROUTINE = 0xE0 };

    u8 pieces = rd8(object_held_pieces + x) & 0x0F;
    wr8(scratch_c, pieces);
    if (pieces == 0) {
        SpritePutBodyUnlessDone(0);
        return;
    }
    u8 mode = rd8(map_has_fights);
    u8 action;
    if (mode & 0x80) {
        action = rd8(object_effect + x);
    } else {
        if ((mode & MENU_OPEN) || x >= HEROES_END) {
            SpritePutBodyUnlessDone(pieces);
            return;
        }
        if (rd8(object_set_animation + x) != 0) {
            action = 0;
        } else {
            action = rd8(object_effect + x);
            if (action == 0) {
                u8 condition = rd8(actor_condition_now + 1 + x);
                if (!(condition & 0xC5)) {
                    SpritePutBodyUnlessDone(condition);
                    return;
                }
            }
        }
    }

    if (action == 0 || action == IN_HAND) {
        if (rd8(object_held_form + x) & 0x80) {
            SpritePutPiecesAtObject(x | HELD_PIECES);
            SpritePutObjectBody();
            return;
        }
        SpritePutObjectBody();
        u16 who = rd16(object_now);
        wr16(scratch_c, rd16(object_held_pieces + who) & 0x0F);
        SpritePutPiecesAtObject(who | HELD_PIECES);
        return;
    }
    if (action == OWN_ROUTINE) {
        SpritePutHeldParts(x);
        return;
    }
    if (action != FREE_1 && action != FREE_2) {
        if (rd8(object_look_flags + x) & 0x20) {
            u8 frame = rd8(frame_counter);
            if (frame & 1) {
                SpritePutBodyUnlessDone(frame >> 1);
                return;
            }
        }
        u8 step = rd8(shot_kind + x);
        if (step >= 5 && (rd8(object_held_motion + x) & 0x40)) {
            SpritePutHeldFlipped(step, x);
            return;
        }
        u8 flags = rd8(object_flags + x);
        if (flags & 0x20) {
            if (flags & 0x10) {
                origin_from(x, rd16(object_spell_caster + x));
            } else {
                wr16(scratch_e, (u16)(rd16(object_free_x + x) + 0x80));
                wr16(scratch_g, (u16)(rd16(object_free_y + x) + 0x70));
            }
            put_held_then_body(x);
            return;
        }
    }
    origin_from(x, x);
    put_held_then_body(x);
}
