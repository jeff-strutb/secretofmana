/* object_frame.c: the pictures of an object: the tiles to send, the pieces and the boxes of its body and of what it holds. */
#include "engine/object_animate.h"

#include "engine/effect_script.h"
#include "engine/held_pictures.h"
#include "engine/objects.h"
#include "engine/object_tiles.h"
#include "plus/art.h"

enum { TILES_A_PIECE = 4, PIECE_BYTES = 2, PIECES = 0x0F, BOTH_PRIORITY_BITS = 0x30 };

/* ---- the boxes ---- */

/* The long form has a byte down, one across and one with both sizes; the short one a byte with both places in units of 4 dots, then
   the sizes. */
enum { SHORT_BOX_BYTES = 2, LONG_BOX_BYTES = 3 };

/* A signed digit in units of 4 dots. */
static s8 dots_of_digit(u8 digit)
{
    return (s8)((digit < 8 ? digit : digit - 16) * 4);
}

/* Turned over; -128 stays what it is. */
static s8 turned_if(s8 place, bool turned)
{
    return turned ? (s8)-place : place;
}

/* Where the middle of a box is down the screen: higher by the object's two heights, -128 when that is out of range. If the first height
   is more than the place taken as a number without sign, the original takes off one dot more. */
static s8 box_height(const Actor *a, s8 place)
{
    int borrow = (u8)place < a->height ? 1 : 0;
    int at = (s8)(place - a->height) - (s8)a->lift - borrow;

    return (s8)(at < -128 || at > 127 ? -128 : at);
}

static Box read_box(const Actor *a, const u8 *from, bool long_form, u8 turned)
{
    s8 across = long_form ? (s8)from[1] : dots_of_digit(from[0] & 0x0F);
    s8 down = long_form ? (s8)from[0] : dots_of_digit(from[0] >> 4);
    u8 sizes = from[long_form ? LONG_BOX_BYTES - 1 : SHORT_BOX_BYTES - 1];

    return (Box){
        .x = turned_if(across, turned & TURNED_ACROSS),
        .y = box_height(a, turned_if(down, turned & TURNED_DOWN)),
        .w = (u8)((sizes & 0x0F) * 4),
        .h = (u8)((sizes >> 4) * 4)
    };
}

static void no_box(Box *box)
{
    box->w = 0;
    box->h = 0;
}

/* ---- the body ---- */

/* The list of tiles to send for the body. Hands back where the pieces begin. A code is one tile, or with bit 15 a run, of the same tile
   or with bit 14 of tiles in a row; a run that is longer than the picture is cut. */
static const u8 *list_body_tiles(Actor *a, const u8 *code, int tiles)
{
    enum { RUN = 0x8000, IN_A_ROW = 0x4000, RUN_MORE = 0x000F, NUMBER = 0x3FF0, TILE_BYTES = 32 };
    int i = 0;

    while (i < tiles) {
        u16 word = data_u16(code);
        const u8 *tile = a->body_source + ((word & NUMBER) >> 4) * TILE_BYTES;
        int count = word & RUN ? (word & RUN_MORE) + 1 : 1;
        int step = word & RUN && word & IN_A_ROW ? TILE_BYTES : 0;

        for (int n = 0; n < count && i < tiles; n++) {
            a->body_tiles[i++] = tile + n * step;
        }
        code += 2;
    }
    return code;
}

/*
 * @routine C0:F645 ObjectMakeBodyFrame
 * @routine C0:EB02 ObjectMakeFrameFar
 * WHAT IT DOES: Makes one picture of an object's body: the tiles to send, the pieces, and its two boxes.
 * HOW: First a byte: the number of pieces (0 counts as 1), bit 4 the long form of the boxes, bits 6 and 5 a box each. Then the tiles, two
 * bytes a piece and the boxes. The ground's priority changes the bits of the tile word; with 1 to 3 the pieces marked in the data go one
 * up. The boxes only count on a map with fights.
 */
void ObjectMakeBodyFrame(Actor *a, int picture)
{
    enum { LONG_BOXES = 0x10, HAS_GUARD = 0x20, HAS_BODY = 0x40 };
    enum { ONE_PRIORITY = 0x10, GOES_UP = 0x80, TURNED_BY_ITSELF = 0x80 };      /* the last two in a piece's bytes */
    const u16le *list = a->body_set == SET_PERSON_FRAMES ? a->person_list : a->enemy_list;
    const u8 *at = data_at((DataSet)a->body_set, list[picture]);
    u8 form = *at++;
    int pieces = form & PIECES ? form & PIECES : 1;
    u8 turned = a->flips & (TURNED_ACROSS | TURNED_DOWN);
    u8 tile = (u8)a->body_tile;
    u8 look = (u8)(a->body_tile >> 8);
    bool some_go_up = a->priority > 0 && a->priority < 4;

    a->body_pieces = (u8)pieces;
    at = list_body_tiles(a, at, pieces * TILES_A_PIECE);

    if (a->priority >= 4) {
        look ^= (u8)((a->priority & 3) << 4 ^ 0x20);
    } else if (a->priority == 1 || a->priority == 3) {
        look ^= BOTH_PRIORITY_BITS;
    }

    for (int i = 0; i < pieces; i++, at += PIECE_BYTES) {
        u8 own = at[1] & TURNED_BY_ITSELF ? TURNED_ACROSS : 0;
        u8 bits = (u8)((own ^ turned) | look);

        if (some_go_up && (at[0] & GOES_UP)) {
            bits += ONE_PRIORITY;
        }
        a->body_list_made[i] = (Piece){
            .x = held_place(at[1], false, 0, turned & TURNED_ACROSS),
            .y = held_place(at[0], false, 0, turned & TURNED_DOWN),
            .tile = tile, .look = bits
        };
        held_next_tile(&tile, &look);
    }

    if (!g.map_has_fights) {
        return;
    }
    no_box(&a->body_box);
    no_box(&a->guard_box);
    if (form & HAS_BODY) {
        a->body_box = read_box(a, at, form & LONG_BOXES, turned);
        at += form & LONG_BOXES ? LONG_BOX_BYTES : SHORT_BOX_BYTES;
    }
    if (form & HAS_GUARD) {
        a->guard_box = read_box(a, at, form & LONG_BOXES, turned);
    }
}

/* ---- what is held ---- */

/* The codes of a held picture's tiles: a tile's number, or with bit 7 a run and its first tile in the next byte. */
enum { HELD_RUN = 0x80, HELD_IN_A_ROW = 0x40, HELD_RUN_MORE = 0x3F, HELD_NUMBER = 0x7F, HELD_EMPTY = 0x7F };

/* Where the codes for that many tiles end. */
static const u8 *past_held_tiles(const u8 *code, int tiles)
{
    while (tiles > 0) {
        if (*code & HELD_RUN) {
            tiles -= (*code & HELD_RUN_MORE) + 1;
            code += 2;
        } else {
            tiles--;
            code++;
        }
    }
    return code;
}

/* The set in which the links of a->held_list lead. */
static DataSet held_set(const Actor *a)
{
    return a->effect >= EFFECT_ON_TARGET ? SET_SPELL_FRAMES : a->effect >= EFFECT_CASTS ? SET_CASTING_FRAMES : SET_HELD_FRAMES;
}

bool ObjectHeldFrame(const Actor *a, int frame, HeldFrame *held)
{
    enum { FULL_DOTS = 0x10, MOVES = 0x20, HAS_BOX = 0x40 };
    const u8 *at = data_at(held_set(a), a->held_list[frame]);

    held->form = at[0];
    held->pieces = at[0] & PIECES;
    held->full_dots = (at[0] & FULL_DOTS) != 0;
    held->moves = (at[0] & MOVES) != 0;
    held->has_box = (at[0] & HAS_BOX) != 0;
    held->tiles = at + 1;
    if (held->pieces > HELD_PIECES) {
        held->places = NULL;
        return false;
    }
    held->places = past_held_tiles(held->tiles, held->pieces * TILES_A_PIECE);
    return true;
}

/* The list of tiles to send for what is held, out of the object's room. */
static void list_held_tiles(Actor *a, const u8 *code, int tiles)
{
    int i = 0;

    while (i < tiles) {
        bool run = *code & HELD_RUN;
        bool in_a_row = run && *code & HELD_IN_A_ROW;
        int count = run ? (*code & HELD_RUN_MORE) + 1 : 1;
        int number = run ? code[1] & HELD_NUMBER : *code;

        for (int n = 0; n < count && i < tiles; n++) {
            a->held_tiles[i++] = in_a_row ? ObjectTile(a, number + n) : number == HELD_EMPTY ? NULL : ObjectTile(a, number);
        }
        code += run ? 2 : 1;
    }
}

/* Whether an object has a second picture. On a map without fights only a hero under an effect has, and one who hangs from balloons, is in
   a barrel, burns or is dead. */
static bool holds_something(const Actor *a)
{
    enum { SHOWN_IN_PEACE = AILMENT_BALLOON | AILMENT_BARREL | AILMENT_ON_FIRE | AILMENT_DEAD };

    if (a->set_animation != 0 || g.map_has_fights) {
        return true;
    }
    return a->effect == EFFECT_NONE ? (a->condition & SHOWN_IN_PEACE) != 0 : actor_is_hero(a);
}

/* The pieces, unless they are of a kind that moves by itself: false then, and all is done. */
static bool make_held_pieces(Actor *a, const HeldFrame *held, u8 turned)
{
    HeldPicture picture = {
        .places = held->places, .pieces = held->pieces, .turned = turned, .full_dots = held->full_dots,
        .shift_x = a->held_shift_x, .shift_y = a->held_shift_y, .tile = (u8)a->held_tile,
        .look = (u8)(a->held_tile >> 8 | (a->body_list_made[0].look & BOTH_PRIORITY_BITS))
    };

    if (a->effect != EFFECT_NONE) {
        picture.look |= BOTH_PRIORITY_BITS;
    }
    if (a->effect == EFFECT_SHOTS) {
        MagicShotPieces(a, &picture);
        return false;
    }
    if (a->effect == EFFECT_ON_TARGET && held->moves && a->landed_kind == SPELL_CHAIN) {
        ObjectHeldChainStart(a, &picture);
        return false;
    }

    u8 tile = picture.tile;
    u8 look = picture.look;

    for (int i = 0; i < picture.pieces; i++) {
        a->held_list_made[i] = held_piece(&picture, picture.places + i * PIECE_BYTES, tile, look);
        held_next_tile(&tile, &look);
    }
    return true;
}

/* The new picture: its tiles, its pieces and its box. */
static void make_held(Actor *a)
{
    HeldFrame held;
    bool there_is_one = ObjectHeldFrame(a, plus_threw_it(a) ? 0 : a->frame, &held);     /* the first frame is empty */
    u8 turned = a->flags & (TURNED_ACROSS | TURNED_DOWN);

    a->held_form = held.form;
    a->held_pieces = there_is_one ? (u8)held.pieces : 0;
    if (!there_is_one) {
        return;
    }
    if (held.pieces != 0) {
        list_held_tiles(a, held.tiles, held.pieces * TILES_A_PIECE);
        if (!make_held_pieces(a, &held, turned)) {
            return;
        }
    }

    if (a->effect == EFFECT_NONE && held.has_box) {
        a->strike_box = read_box(a, held.places + held.pieces * PIECE_BYTES, held.full_dots, turned);
        return;
    }
    if (a->effect == EFFECT_ON_TARGET) {
        a->held_motion = HELD_STILL;
        if (held.moves) {
            ObjectHeldStart(a);
        }
    }
    no_box(&a->strike_box);
}

/*
 * @routine C0:F1CF ObjectMakeHeldFrame
 * WHAT IT DOES: Makes an object's second picture, what it holds or what goes with a special state, when there is a new frame. Before that
 * the script of an effect has its turn.
 */
Progress ObjectMakeHeldFrame(Actor *a)
{
    enum { BEGIN, EFFECT };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        if (!holds_something(a)) {
            a->new_frame = 0;
            return DONE;
        }
        if (a->set_animation == 0 && a->effect != EFFECT_NONE && a->effect != EFFECT_GATHERS) {
            step_to(&step, EFFECT);
        }
    }
    if (step_at(&step) == EFFECT && EffectScriptStep(a) == WAITING) {
        return WAITING;
    }

    if (a->new_frame != 0) {
        a->new_frame = 0;
        make_held(a);
    }
    return step_end(&step);
}
