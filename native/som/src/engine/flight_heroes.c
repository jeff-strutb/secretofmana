/* The flight without the creature: the heroes thrown through the air, their pictures and their colours. */
#include "engine/flight_parts.h"

#include "data/data.h"
#include "engine/object_animate.h"
#include "engine/object_draw.h"
#include "engine/objects.h"
#include "plus/fashion.h"
#include "plus/plus.h"

enum { ROUNDS = 4, ROOM_PIECES = 4 };

/* The picture of a hero in one of the four rounds. */
typedef struct HeroPicture {
    int count;
    Piece pieces[ROOM_PIECES];
} HeroPicture;
static KEEP HeroPicture hero_pictures[ROUNDS][HEROES];

/* ---- drawing ---- */

/*
 * @routine C0:9EF5 FlightPutHero
 * WHAT IT DOES: Adds the sprites of a hero, 16 by 16 dots each.
 */
static void put_hero(int hero, int x, int y)
{
    const HeroPicture *shown = &hero_pictures[flight.hero_set][hero];
    int first = g.sprite_next;
    SpritePutPieces(shown->pieces, shown->count, x, y);
    for (int i = first; i < g.sprite_next; i++)
        g.sprites[i].large = true;
}

/*
 * @routine C0:9E25 FlightDrawHeroesPresent
 * @routine C0:9E9C FlightDrawHeroMiddle
 * @routine C0:9EB8 FlightDrawHeroesThree
 * WHAT IT DOES: Draws one, two or three heroes, as many as are with the party.
 * HOW: A hero alone is drawn in the middle, two one under the other, three in a triangle. If none is there the
 * third one is drawn all the same.
 */
static void draw_present(void)
{
    enum { MIDDLE_X = 128, UPPER_Y = 112, LOWER_Y = 144, SIDE_Y = 128, ASIDE = 32 };

    int present[HEROES];
    int count = 0;
    for (int i = 0; i < HEROES; i++)
        if (actor_in_play(&g.actors[i]))
            present[count++] = i;
    if (count == 0)
        present[count++] = HEROES - 1;

    put_hero(present[0], MIDDLE_X, UPPER_Y);
    if (count == 2) {
        put_hero(present[1], MIDDLE_X, LOWER_Y);
    } else if (count == 3) {
        put_hero(present[1], MIDDLE_X - ASIDE, SIDE_Y);
        put_hero(present[2], MIDDLE_X + ASIDE, SIDE_Y);
    }
}

/*
 * @routine C0:9DFC FlightDrawHeroes
 * WHAT IT DOES: Draws the heroes tumbling through the air, the next picture every fourth frame.
 * HOW: They are the only sprites. As in the original nobody hides those left over: where a picture has fewer pieces
 * than the one before, the last pieces of that one stay.
 */
void FlightDrawHeroes(void)
{
    enum { PACE = 4 };

    if (g.frame_counter % PACE == 0)
        flight.hero_set = (flight.hero_set + 1) % ROUNDS;
    g.sprite_next = 0;
    draw_present();
}

/* ---- making the pictures: flight_load_heroes.c of the original ---- */

/*
 * @routine C1:FBDC FlightSendHeroTiles
 * WHAT IT DOES: Sends the tiles of the picture just made: the upper two of each piece, the lower two a row of 16 tiles
 * further down.
 */
static void send_tiles(const Actor *hero, int pieces)
{
    enum { TILE_NUMBER = 0x1FF, ROW = 16, PIECE_TILES = 4, TILE_BYTES = 32 };
    static const u8 empty[TILE_BYTES];

    int first = hero->body_tile & TILE_NUMBER;
    for (int i = 0; i < pieces * PIECE_TILES; i++) {
        const u8 *tile = hero->body_tiles[i];
        int column = i / PIECE_TILES * 2 + (i & 1);
        int row = i >> 1 & 1;
        video_tiles(TILES_SPRITES, first + row * ROW + column, tile != NULL ? tile : empty, 1);
    }
}

/*
 * @routine C1:FB79 FlightMakeHeroFrame
 * @routine C1:FCA3 FlightKeepHeroPieces
 * WHAT IT DOES: Makes the next picture of one hero, loads its tiles and keeps its pieces for the time of the flight.
 * HOW: The frame says how the picture is turned over and which of the hero's own pictures it is. After that the first
 * tile moves on by $28, and by $10 more if that would lie in the second of two rows.
 */
static void make_picture(Actor *hero, HeroPicture *kept)
{
    enum { TURNED_OVER = 0xC0, NEXT_PICTURE = 0x28, SECOND_ROW = 0x10, LOW_BITS = 0xFF };

    FrameEntry frame = hero->frame_list[hero->forced_frame];
    hero->priority = 0;
    hero->flips = frame.flips & TURNED_OVER;
    ObjectMakeBodyFrame(hero, frame.picture);

    kept->count = hero->body_pieces < ROOM_PIECES ? hero->body_pieces : ROOM_PIECES;     /* there is room for no more */
    if (kept->count == 0)
        kept->count = 1;
    for (int i = 0; i < kept->count; i++)
        kept->pieces[i] = hero->body_list_made[i];
    send_tiles(hero, kept->count);

    hero->forced_frame++;
    u16 tile = (hero->body_tile & LOW_BITS) + NEXT_PICTURE;     /* never past 255 in the four rounds */
    if (tile & SECOND_ROW)
        tile += SECOND_ROW;
    hero->body_tile = (u16)((hero->body_tile & ~LOW_BITS) | tile);
}

/*
 * @routine C1:FB01 FlightLoadHeroes
 * @routine C1:FB0D FlightMakeHeroFrames
 * WHAT IT DOES: Makes the pictures of the heroes who tumble through the air, four for each of the three.
 * HOW: Twelve frames, four for each of three ways to begin. The frame counter decides which hero begins with which; the three
 * always differ. Each hero gets a first tile and a row of colours.
 */
void FlightLoadHeroes(void)
{
    enum { FIRST_FRAME = 0x86, COUNTER_BITS = 0x0F };
    static const u16 body_tiles[HEROES] = { 0x3A00, 0x3C08, 0x3E20 };

    int way = (g.frame_counter & COUNTER_BITS) % HEROES;
    for (int i = 0; i < HEROES; i++) {
        g.actors[i].forced_frame = (u8)(FIRST_FRAME + (way + i) % HEROES * ROUNDS);
        g.actors[i].body_tile = body_tiles[i];
    }
    for (int round = 0; round < ROUNDS; round++)
        for (int i = 0; i < HEROES; i++)
            make_picture(&g.actors[i], &hero_pictures[round][i]);
}

/*
 * @routine C1:FCF7 FlightLoadHeroColours
 * @routine C1:FD10 FlightLoadObjectColours
 * WHAT IT DOES: Loads the colours of the three heroes for the flight without the creature: rows 5, 6 and 7 of the
 * sprites' colours.
 */
void FlightLoadHeroColours(void)
{
    enum { FIRST_SET = 0x80, FIRST_ROW = 5, ROW = 16, COLOURS = 15 };

    for (int i = 0; i < HEROES; i++) {
        const u16le *from = &data.object_colour_sets[(FIRST_SET + i) * COLOURS];
        u16 *to = &g.sprite_palettes[(FIRST_ROW + i) * ROW + 1];
        for (int colour = 0; colour < COLOURS; colour++)
            to[colour] = from[colour];
        if (plus(PLUS_FUNCTIONAL_FASHION))
            plus_dress(to, i, g.actors[i].armour);
    }
}
