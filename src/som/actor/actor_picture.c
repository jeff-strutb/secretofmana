/* An actor's picture: the list of its sprites, or a piece of map for the big ones. */
#include "som.h"

enum {
    MIRROR_ACROSS = 0x40,       /* low byte of an actor's look: turned over from left to right */
    MIRROR_DOWN = 0x80,         /* and upside down */
    SMALL_SCREEN = 0x0004,      /* the map piece goes to the other layer, one byte a square */
    SPRITE_BYTES = 4
};

/* Minus a number of 16 bits. */
static u16 minus(u16 number)
{
    return (u16)-number;
}

/* Adds to a word in memory. */
static void add_to(u32 place, u16 more)
{
    wr16(place, (u16)(rd16(place) + more));
}

/*
 * @routine C2:1C37 ActorMakePicture
 * WHAT IT DOES: Takes a new picture for an actor: makes the list of its sprites, or writes its piece of map.
 * HOW: The picture's first word tells which. With the top bit clear the low byte counts sprites of four
 * bytes; the count and the finished sprites go to the actor's list in bank 7E. With it set the low byte
 * counts pieces of map; two words of offsets follow. After either come the boxes the actor hits and is hit
 * with. A picture without sprites skips nothing: its boxes are read from its first word on.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: the offset of the last word read of the boxes.
 */
u16 ActorMakePicture(u16 self)
{
    u16 head, count;
    u8 length;

    wr16(actor_source, rd16(actor_picture + self));
    wr16(actor_source + 2, rd16(actor_picture + 2 + self));
    head = rd16(rd24(actor_source));
    if (!(head & 0x8000)) {
        wr16(actor_now_picture_shift, rd16(actor_picture_shift + self));
        wr16(actor_target, rd16(actor_pieces_now));
        count = rd16(rd24(actor_source)) & 0x00FF;
        wr16(AT(0x7E, rd16(actor_target)), count);
        if (count != 0) {
            wr16(sprite_pieces_left, count);
            (void)inc16(actor_source);
            (void)inc16(actor_source);
            (void)inc16(actor_target);
            wr16(actor_count_scratch, 0);
            wr16(actor_now_look, rd16(actor_look + self));
            ActorMakeSprites();
        }
        return ActorReadBoxes(rd16(actor_now));
    }
    wr16(actor_now_picture_shift, rd16(actor_picture_shift + self));
    wr16(actor_count_scratch, rd16(rd24(actor_source)) & 0x00FF);
    wr16(actor_layer_shift_x, rd16(rd24(actor_source) + 2));
    wr16(actor_layer_shift_y, rd16(rd24(actor_source) + 4));
    add_to(actor_source, 6);
    length = ActorMapPieces();
    self = rd16(actor_now);
    wr16(actor_source, (u16)(length + rd16(actor_source)));
    return ActorReadBoxes(self);
}

/*
 * @routine C2:1CA4 ActorMapPieces
 * WHAT IT DOES: Writes all the pieces of map a big actor's picture is made of.
 * HOW: Six bytes a piece: column and row, width and height, and the address of its squares.
 * WAITS: no.
 * Entry: the pieces at the pointer in actor_source, their count in actor_count_scratch. Exit: how many bytes were read, in 8
 * bits.
 */
u8 ActorMapPieces(void)
{
    u8 piece = 0, at = 0;

    do {
        wr16(picture_scratch_3, rd16(rd24(actor_source) + at));
        at += 2;
        wr16(picture_scratch_4, rd16(rd24(actor_source) + at));
        at += 2;
        wr16(unread_map_piece_height, rd16(picture_scratch_4 + 1) & 0x00FF);
        wr16(actor_script, rd16(rd24(actor_source) + at));
        at += 2;
        ActorWriteMapPiece();
        piece++;
    } while (piece != rd8(actor_count_scratch));
    return at;
}

/* Moves the pointer to a map piece's squares on by one byte. */
static void next_source(void)
{
    if (inc8(actor_script) == 0) {
        (void)inc8(actor_script + 1);
    }
}

/* Reads a byte of the squares and goes on to the next. */
static u8 read_source(void)
{
    u8 value = rd8(rd24(actor_script));

    next_source();
    return value;
}

/* Moves the pointer into the map down by one row of 64 bytes. */
static void next_row(void)
{
    bool carry = false;
    u8 part = rd8(actor_target);

    wr8(actor_target, add8(part, 0x40, &carry));
    part = rd8(actor_target + 1);
    wr8(actor_target + 1, add8(part, 0x00, &carry));
}

/* Writes the squares as they lie in the picture. */
static void write_plain_piece(void)
{
    for (;;) {
        u8 across = 0;

        do {
            u8 value = read_source();

            wr8(rd24(actor_target) + across, value);
            if (dec16(map_piece_left) == 0) {
                return;
            }
            across++;
        } while (across != rd8(map_piece_width));
        next_row();
    }
}

/*
 * Writes the squares of a packed piece. A byte of eight bits goes before each eight bytes written: for a set
 * bit the next byte is read, for a clear one the byte written two before is written again.
 */
static void write_packed_piece(void)
{
    u8 across = 0;

    for (;;) {
        wr8(actor_scratch_2, rd8(rd24(actor_script)));
        next_source();
        wr8(actor_scratch_2 + 1, 8);
        do {
            u8 bits = rd8(actor_scratch_2);
            u8 value;

            wr8(actor_scratch_2, (u8)(bits << 1));
            if (bits & 0x80) {
                value = read_source();
            } else {
                value = rd8(actor_scratch_1 + 1);
            }
            wr8(actor_scratch_1 + 1, rd8(actor_scratch_1));
            wr8(actor_scratch_1, value);
            wr8(rd24(actor_target) + across, value);
            if (dec16(map_piece_left) == 0) {
                return;
            }
            across++;
            if (across == rd8(map_piece_width)) {
                across = 0;
                next_row();
            }
        } while (dec8(actor_scratch_2 + 1) != 0);
    }
}

/*
 * @routine C2:1CCF ActorWriteMapPiece
 * WHAT IT DOES: Writes one piece of a big actor's picture into the map at 7F:BC00 and scrolls its layer so
 * that the picture stands where the actor is.
 * HOW: Squares are two bytes for an actor without bit 2 of its look, one byte with it; the number put in
 * $0FAE, 1 or 2, tells the vertical blank which. The layer's scroll is the camera's place less the actor's
 * and the picture's own offset; on a map that joins up with itself the camera's place down is first taken one
 * map height back if it is near the end. The squares lie in bank C1; their first byte tells whether they are
 * packed.
 * WAITS: no.
 * Entry: column and row in picture_scratch_3, width and height in picture_scratch_4, the squares' address in actor_script. Exit:
 * nothing.
 */
void ActorWriteMapPiece(void)
{
    u16 self, part, layer, kind;

    part = rd16(picture_scratch_3) & 0xFF00;
    wr16(map_piece_width, part >> 2);
    part = (u16)((rd16(picture_scratch_3) & 0x00FF) * 2);
    wr16(actor_target, (u16)(part + rd16(map_piece_width) + 0xBC00));
    wr8(actor_script + 2, 0xC1);
    wr8(actor_target + 2, 0x7F);
    wr8(multiply_a, rd8(picture_scratch_4));
    wr8(multiply_b, rd8(picture_scratch_4 + 1));
    ActorMultiplyBytes();
    self = rd16(actor_now);
    if (!(rd16(actor_look + self) & SMALL_SCREEN)) {
        wr16(map_piece_width, (u16)((rd16(picture_scratch_4) & 0x00FF) * 2));
        wr16(map_piece_left, (u16)(rd16(product_low) * 2));
        kind = 1;
    } else {
        wr16(map_piece_width, rd16(picture_scratch_4) & 0x00FF);
        wr16(map_piece_left, rd16(product_low));
        kind = 2;
    }
    wr16(actor_layer_wanted, kind);
    layer = (rd16(actor_look + self) & SMALL_SCREEN) ^ SMALL_SCREEN;
    part = rd16(actor_layer_x);
    part = (u16)(part + rd16(actor_layer_shift_x));
    part = minus((u16)(part - rd16(actor_shadow_size + 1)));
    wr16(actor_owner + layer, part);
    wr16(actor_layer_scroll_x, part);
    wr16(actor_scratch_1, rd16(actor_nearest_hero + 1));
    part = (u16)(rd16(actor_strike_box + 2) - 0x00E0);
    if (part < rd16(actor_scratch_1)) {
        part = rd16(actor_nearest_hero + 1);
        wr16(actor_scratch_1, (u16)(part - rd16(actor_strike_box + 2)));
    }
    part = rd16(actor_layer_y);
    part = (u16)(part + rd16(actor_layer_shift_y));
    part = (u16)(part - rd16(actor_scratch_1));
    wr16(actor_layer_screen_y, part);
    wr16(actor_script_place + layer, minus(part));
    ActorPlaceOnScreen(rd16(actor_now));
    wr16(actor_scratch_1, 0);
    if (read_source() == 0) {
        write_plain_piece();
    } else {
        write_packed_piece();
    }
}

/* Reads two words of a box, the second only if the first is not 0. Hands back the offset of the last read. */
static u16 read_box(u16 at, u32 size_to, u32 place_to)
{
    u16 size = rd16(rd24(actor_source) + at);

    wr16(size_to, size);
    if (size != 0) {
        at += 2;
        wr16(place_to, rd16(rd24(actor_source) + at));
    }
    return at;
}

/* Turns the sign of a byte over. */
static void negate(u32 place)
{
    wr8(place, (u8)-rd8(place));
}

/*
 * @routine C2:1E06 ActorReadBoxes
 * WHAT IT DOES: Reads the three boxes that belong to an actor's picture into its record.
 * HOW: Two words each: the size, 0 for no box, and only for a box that is there its place, a signed byte
 * across and one down. The places are turned over with the picture. The place of a box that is not there
 * keeps its old value, which is turned over too.
 * WAITS: no.
 * Entry: self, the actor's record; the boxes at the pointer in actor_source. Exit: the offset of the last word
 * read.
 */
u16 ActorReadBoxes(u16 self)
{
    u16 at;

    at = read_box(0, actor_body_box + 2 + self, actor_body_box + self);
    at += 2;
    at = read_box(at, actor_strike_box + 2 + self, actor_strike_box + self);
    at += 2;
    at = read_box(at, actor_guard_box + 2 + self, actor_guard_box + self);
    if (rd8(actor_look + self) & MIRROR_ACROSS) {
        negate(actor_strike_box + self);
        negate(actor_body_box + self);
        negate(actor_guard_box + self);
    }
    if (rd8(actor_look + self) & MIRROR_DOWN) {
        negate(actor_strike_box + 1 + self);
        negate(actor_body_box + 1 + self);
        negate(actor_guard_box + 1 + self);
    }
    return at;
}

/*
 * @routine C2:1E80 ActorMakeSprites
 * WHAT IT DOES: Makes the list of an actor's sprites out of its picture, turned over as the actor is.
 * HOW: Each sprite's place across, place down and tile with look, four bytes in all. The size of a sprite, by
 * which its place moves when the picture is turned over, comes from a table by bit 5 of its last byte; for an
 * actor with the top bit of its look set it is always 16.
 * WAITS: no.
 * Entry: the picture's sprites at the pointer in actor_source, the list in actor_target, their count in sprite_pieces_left,
 * 0 in actor_count_scratch, the actor's look in actor_now_look. Exit: nothing.
 */
void ActorMakeSprites(void)
{
    bool same_size = (rd16(actor_now_look) & 0x8000) != 0;

    if (same_size) {
        wr16(picture_scratch_5, 0x0010);
    }
    do {
        if (!same_size) {
            u8 large = (rd8(rd24(actor_source) + 3) >> 5) & 0x01;

            wr8(picture_scratch_5, rd8(sprite_sizes + large));
        }
        ActorSpriteAcross();
        ActorSpriteDown();
        ActorSpriteLook();
        add_to(actor_source, SPRITE_BYTES);
        add_to(actor_target, SPRITE_BYTES);
        (void)inc16(actor_count_scratch);
    } while (rd16(actor_count_scratch) < rd16(sprite_pieces_left));
}

/* Makes one of a sprite's two places: byte `which` of the sprite, and of the list. */
static void make_sprite_place(u8 which, u32 shift, u8 mirror)
{
    u8 place = rd8(rd24(actor_source) + which);

    wr8(picture_scratch_3, (u8)(place + rd8(shift)));
    if (rd8(actor_now_look) & mirror) {
        place = rd8(picture_scratch_5);
        wr8(picture_scratch_3, (u8)-(u8)(place + rd8(picture_scratch_3)));
    }
    wr8(AT(0x7E, rd16(actor_target)) + which, rd8(picture_scratch_3));
}

/*
 * @routine C2:1EEB ActorSpriteAcross
 * WHAT IT DOES: Makes a sprite's place across, seen from the actor.
 * HOW: The picture's byte plus the shift of the picture; turned over it is minus the sum of that and the
 * sprite's size.
 * WAITS: no.
 * Entry: pointers and size as the list's maker sets them. Exit: nothing.
 */
void ActorSpriteAcross(void)
{
    make_sprite_place(0, actor_now_picture_shift, MIRROR_ACROSS);
}

/*
 * @routine C2:1F07 ActorSpriteDown
 * WHAT IT DOES: Makes a sprite's place down, seen from the actor.
 * HOW: As the place across, from the second byte and the second shift.
 * WAITS: no.
 * Entry: pointers and size as the list's maker sets them. Exit: nothing.
 */
void ActorSpriteDown(void)
{
    make_sprite_place(1, actor_now_picture_shift + 1, MIRROR_DOWN);
}

/*
 * @routine C2:1F25 ActorSpriteLook
 * WHAT IT DOES: Makes a sprite's tile and look: its tile number, palette and which way it is turned.
 * HOW: For an actor whose tiles are in the shared store the tile is that of the slot its block has now. The
 * actor's own word of palette and tile is added with its bytes changed over and doubled, and the two mirror
 * bits of the look turn those of the sprite over.
 * WAITS: no.
 * Entry: pointers as the list's maker sets them, the actor's look in actor_now_look. Exit: nothing.
 */
void ActorSpriteLook(void)
{
    u16 look, own;

    if (!(rd8(actor_now_look + 1) & 0x80)) {
        wr16(picture_scratch_3, rd16(rd24(actor_source) + 2));
    } else {
        u8 block, slot;

        look = rd16(rd24(actor_source) + 2);
        wr16(picture_scratch_4, look);
        wr16(picture_scratch_2, (look & 0x000F) >> 1);
        look = (rd16(picture_scratch_4) & 0x01E0) >> 2;
        block = (u8)(look | rd16(picture_scratch_2));
        slot = (u8)(rd16(tile_block_slots + block) * 2);
        wr16(picture_scratch_4, rd16(picture_scratch_4) & 0xFE00);
        look = rd16(tile_slot_tiles + slot);
        wr16(picture_scratch_3, look | rd16(picture_scratch_4));
    }
    own = rd16(actor_tile_and_palette + rd16(actor_now));
    own = (u16)(W(LO(own), HI(own)) << 1);
    wr16(picture_scratch_3, (u16)(own + rd16(picture_scratch_3)));
    look = rd16(actor_now_look);
    look = W(LO(look), HI(look)) & 0xC000;
    wr16(AT(0x7E, rd16(actor_target)) + 2, look ^ rd16(picture_scratch_3));
}

/*
 * @routine C2:1F80 ActorShow
 * WHAT IT DOES: Puts an actor's sprites into the sprite table for the coming frame.
 * HOW: Works out where the actor is on the screen, finds its list by its number (from $F800, $80 bytes each)
 * and has the sprites written from the next free one on. The count of free sprites goes on by as many as were
 * used; a list with none is left at once.
 * WAITS: no.
 * Entry: the actor's record in actor_now, the next free sprite in actor_next_sprite. Exit: nothing.
 */
void ActorShow(void)
{
    u16 self = rd16(actor_now);
    u16 list, count;

    ActorPlaceOnScreen(self);
    list = (u16)(rd16(actor_now) - 0xE600);
    wr16(actor_source, (u16)((list >> 2) + 0xF800));
    count = rd16(AT(0x7E, rd16(actor_source))) & 0x00FF;
    if (count == 0) {
        return;
    }
    wr16(sprite_pieces_left, count);
    (void)inc16(actor_source);
    wr16(actor_count_scratch, 0);
    wr16(actor_now_look, rd16(actor_look + self));
    wr16(actor_scratch_1, rd16(actor_next_sprite));
    ActorWriteSprites(self);
    add_to(actor_next_sprite, rd16(sprite_pieces_left));
}

/*
 * @routine C2:1FB5 ActorWriteSprites
 * WHAT IT DOES: Writes an actor's sprites into the sprite table, the last of its list first.
 * HOW: The actor's place down is raised by half its height over the ground and one line more. A sprite
 * that is off the screen takes no place in the table: the routine that writes it then takes one from the
 * count, and the number of those written stays. An actor with bit 3 of its flags has its sprites written
 * by another routine.
 * WAITS: no.
 * Entry: self, the actor's record; the list in actor_source, its count in sprite_pieces_left, 0 in actor_count_scratch, the next free
 * sprite in actor_scratch_1. Exit: nothing.
 */
void ActorWriteSprites(u16 self)
{
    u16 value;
    bool other_way;

    value = (u16)~(rd16(actor_altitude + self) >> 1);
    wr16(actor_now_screen_y, (u16)(value + rd16(actor_now_screen_y)));
    value = (u16)(rd16(sprite_pieces_left) - 1);
    wr16(actor_scratch_2, value);
    value = (u16)(value * SPRITE_BYTES);
    wr16(actor_source, (u16)(value + rd16(actor_source)));
    other_way = (rd16(actor_flags + self) & 0x0008) != 0;
    do {
        bool off_screen = other_way ? ActorPieceBehind() : ActorPieceInFront();

        if (!off_screen) {
            (void)inc16(actor_scratch_1);
            (void)inc16(actor_count_scratch);
        }
        wr16(actor_source, (u16)(rd16(actor_source) - SPRITE_BYTES));
    } while (rd16(actor_count_scratch) < rd16(sprite_pieces_left));
}

/*
 * @routine C2:2005 ActorPlaceOnScreen
 * WHAT IT DOES: Works out where an actor is on the screen from its place on the map.
 * HOW: The low two bits of the look in actor_now_look tell with which layer the actor scrolls, 1 to 3; the layer's
 * place is taken from the actor's. With 0 it stands still on the screen. On a map that joins up with itself
 * the map's height is added when the layer is near its end. The line by which the drawing order goes is left
 * alone for an actor with bit 5 of its look. The byte at $45 gets half the height over the ground.
 * WAITS: no.
 * Entry: self, the actor's record; its look in actor_now_look. Exit: nothing.
 */
void ActorPlaceOnScreen(u16 self)
{
    u16 place, layer, value;

    place = rd16(actor_map_x + self);
    wr16(actor_now_screen_x, place);
    wr16(hero_x + self, place);
    layer = rd16(actor_now_look) & 0x0003;
    if (layer != 0) {
        layer = (u16)((layer - 1) * 4);
        value = rd16(actor_now_screen_x);
        wr16(actor_now_screen_x, (u16)(value - rd16(actor_shadow_size + 1 + layer)));
    }
    wr16(actor_screen_x + self, rd16(actor_now_screen_x));
    place = rd16(actor_map_y + self);
    wr16(actor_now_screen_y, place);
    wr16(hero_y + self, place);
    layer = rd16(actor_now_look) & 0x0003;
    if (layer != 0) {
        layer = (u16)((layer - 1) * 4);
        value = rd16(actor_now_screen_y);
        wr16(actor_now_screen_y, (u16)(value - rd16(actor_nearest_hero + 1 + layer)));
        value = (u16)(rd16(actor_strike_box + 2 + layer) - 0x0070);
        if (value < rd16(actor_nearest_hero + 1 + layer)) {
            value = rd16(actor_now_screen_y);
            wr16(actor_now_screen_y, (u16)(value + rd16(actor_strike_box + 2 + layer)));
        }
    }
    if (!(rd16(actor_look + self) & 0x0020)) {
        wr16(actor_screen_y + self, rd16(actor_now_screen_y));
    }
    wr8(actor_height + self, (u8)(rd16(actor_altitude + self) >> 1));
}
