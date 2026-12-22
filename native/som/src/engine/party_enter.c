/* party_enter.c: the three heroes as they come onto a map: where they stand, and how they walk in. */
#include "engine/party_walk.h"

#include <string.h>

#include "engine/object_animate.h"
#include "engine/object_appear.h"
#include "engine/object_ground.h"
#include "engine/objects.h"
#include "sprite/script_run.h"
#include "video/view.h"

enum { STEP = 2, SCREEN_WIDTH = 256, SCREEN_HEIGHT = 224 };

/* A place brought back onto a map that joins up with itself. */
static s16 onto_map(int place, int map_size)
{
    if (place < 0)
        return (s16)(place + map_size);
    return (s16)(place >= map_size ? place - map_size : place);
}

static void all_heroes_go(s8 across, s8 down, u8 frames)
{
    for (int i = 0; i < HEROES; i++) {
        g.actors[i].speed_x = across;
        g.actors[i].speed_y = down;
        g.actors[i].stun = frames;
    }
}

/*
 * @routine C1:DE27 PartyWalkInSteps
 * WHAT IT DOES: Lets all heroes take 12 frames of steps where they stand, by the way of the door.
 */
static void PartyWalkInSteps(u8 way)
{
    enum { FRAMES = 12 };

    switch (way) {
    case LEAVE_BY_STEPS_UP:
        all_heroes_go(0, -STEP, FRAMES);
        break;
    case LEAVE_BY_STEPS_DOWN:
        all_heroes_go(0, STEP, FRAMES);
        break;
    case LEAVE_BY_STEPS_DOWN_LEFT:
        all_heroes_go(-STEP, STEP, FRAMES);
        break;
    case LEAVE_BY_STEPS_UP_RIGHT:
        all_heroes_go(STEP, -STEP, FRAMES);
        break;
    case LEAVE_BY_STEPS_DOWN_RIGHT:
        all_heroes_go(STEP, STEP, FRAMES);
        break;
    default:                                    /* the doors, and steps up to the left */
        all_heroes_go(-STEP, -STEP, FRAMES);
        break;
    }
}

/*
 * @routine C1:DE69 PartyWalkInTop
 * @routine C1:DE87 PartyWalkInBottom
 * @routine C1:DEAF PartyWalkInLeft
 * @routine C1:DECD PartyWalkInRight
 * @routine C1:DEF3 PartyWalkInStart
 * WHAT IT DOES: Lets the heroes walk in from an edge of the view, the one behind the way they face, for 36 frames.
 * HOW: The view is that of the plane the led hero is on. In one larger than the original's they come from its edge, with the more steps.
 */
static void PartyWalkInFromEdge(u8 facing)
{
    enum { FRAMES = 36 };
    bool second = g.led_hero->plane & PLANE_SECOND;
    int scroll_x = second ? g.map_second_scroll_x : g.map_scroll_x;
    int scroll_y = second ? g.map_second_scroll_y : g.map_scroll_y;
    bool across = facing == FACING_LEFT || facing == FACING_RIGHT;
    int more = (across ? view.x : view.y) / STEP;       /* steps to the edge of the original's screen */
    int place = facing == FACING_LEFT ? onto_map(scroll_x + SCREEN_WIDTH + more * STEP, g.map_wrap_width)
              : facing == FACING_RIGHT ? onto_map(scroll_x - more * STEP, g.map_wrap_width)
              : facing == FACING_UP ? onto_map(scroll_y + SCREEN_HEIGHT + more * STEP, g.map_wrap_height)
              : onto_map(scroll_y - more * STEP, g.map_wrap_height);

    int seen = facing == FACING_LEFT ? SCREEN_WIDTH + more * STEP : facing == FACING_UP ? SCREEN_HEIGHT + more * STEP : -more * STEP;

    for (int i = 0; i < HEROES; i++) {
        if (across) {
            g.actors[i].x = (s16)place;
            g.actors[i].screen_x = (s16)seen;
        } else {
            g.actors[i].y = (s16)place;
            g.actors[i].screen_y = (s16)seen;
        }
    }
    if (across) {
        all_heroes_go(facing == FACING_LEFT ? -STEP : STEP, 0, (u8)(FRAMES + more));
    } else {
        all_heroes_go(0, facing == FACING_UP ? -STEP : STEP, (u8)(FRAMES + more));
    }
}

/* All are held for a while, and the two who follow step aside to the left, one behind the other. */
static void step_aside(void)
{
    enum { HELD = 0x28, HELD_BUT_MOVES = 0xA8, BEHIND_A_SCENE = 2, NEAR_FRAMES = 8, FAR_FRAMES = 18 };
    static const struct { u8 far, near; } asides[HEROES] = { { 1, 2 }, { 2, 0 }, { 1, 0 } };
    int led = actor_number(g.led_hero);
    Actor *far = &g.actors[asides[led].far];
    Actor *near = &g.actors[asides[led].near];

    for (int i = 0; i < HEROES; i++) {
        g.actors[i].hidden = g.map_arrival_kind & BEHIND_A_SCENE ? HELD_BUT_MOVES : HELD;
    }
    far->speed_x = -STEP;
    near->speed_x = -STEP;
    near->stun = NEAR_FRAMES;
    far->stun = FAR_FRAMES;
}

/* The way the heroes face on the new map, from arrive_facing. */
static u8 arrival_facing(void)
{
    static const u8 facings[4] = { FACING_UP, FACING_DOWN, FACING_RIGHT, FACING_LEFT };

    return facings[g.arrive_facing];
}

/*
 * @routine C1:DD66 PartyWalkIn
 * WHAT IT DOES: Starts the heroes' first steps on a map, by the way they came.
 * HOW: 1 to 4 lead in from an edge of the view, behind the way they face, 5 and more are only some steps. After a landing or a scene
 * they are held instead.
 */
static void PartyWalkIn(void)
{
    if (g.map_arrival_kind & ARRIVAL_SCENE) {
        step_aside();
        return;
    }
    if (g.map_walk_way == LEAVE_BY_FADE) {
        return;
    }
    g.leave_state = LEAVING_WALKS;
    if (g.map_walk_way >= LEAVE_BY_DOOR) {
        PartyWalkInSteps(g.map_walk_way);
    } else {
        PartyWalkInFromEdge(g.arrive_facing != ARRIVE_AS_BEFORE ? arrival_facing() : g.led_hero->facing);
    }
}

/*
 * @routine C1:DE11 PartyStartScript
 * WHAT IT DOES: Starts the script of a hero who is in play and whom no player leads.
 */
static void PartyStartScript(Actor *hero)
{
    if (actor_in_play(hero) && hero->player == 0) {
        ActorScriptStart(hero, hero->kind);
    }
}

/*
 * @routine C1:DF0A PartyPlayerOfHero
 * WHAT IT DOES: Tells which player leads a hero, 0 for nobody.
 */
static u8 PartyPlayerOfHero(const Actor *hero)
{
    for (int player = 0; player < 3; player++) {
        if (g.player_hero_bits[player] & hero_bit(hero)) {
            return (u8)(player + 1);
        }
    }
    return 0;
}

/*
 * @routine C1:DF96 PartySetColourPlaces
 * WHAT IT DOES: Says where in the palettes each hero's colours go: the body's 15 a palette each from the second one on, the few of the
 * weapon five each in the first. On a map with swapped palettes all of them lie in the upper four.
 */
static void PartySetColourPlaces(void)
{
    enum { OWN = 17, FEW = 1, PALETTE = 16, FEW_COLOURS = 5, OTHER_HALF = 64 };
    int half = g.object_palettes_swapped ? OTHER_HALF : 0;

    for (int i = 0; i < HEROES; i++) {
        g.actors[i].colours_at = (u8)(half + OWN + i * PALETTE);
        g.actors[i].few_colours_at = &g.sprite_palettes[half + FEW + i * FEW_COLOURS];
    }
}

/*
 * @routine C1:E06F PartyPlaceHero
 * WHAT IT DOES: Makes one hero's record ready for a new map and stands him in the middle of the view.
 * HOW: His colours and the values of his kind are loaded and what he was doing is forgotten. His place is 128 dots right of the view's
 * corner and 114 below it, on the plane the door leads to or the one that was noted for the way back.
 */
static void PartyPlaceHero(Actor *hero)
{
    enum { MIDDLE_X = 128, MIDDLE_Y = 114 };
    bool second = g.arrival_second_plane;

    ObjectLoadColours(hero);
    ObjectCopyKindValues(hero);
    ObjectClearRecord(hero);
    hero->set_animation = 0;
    hero->charge = 0;
    if (g.arrive_facing != ARRIVE_AS_BEFORE) {
        hero->facing = arrival_facing();
    }
    hero->body_pieces = 1;
    hero->body_set = SET_PERSON_FRAMES;

    if (g.map_arrival_kind & ARRIVAL_AS_NOTED) {
        second = g.return_plane & PLANE_SECOND;
    }
    hero->plane = second ? PLANE_SECOND : 0;
    hero->x = onto_map((second ? g.map_second_scroll_x : g.map_scroll_x) + MIDDLE_X, g.map_wrap_width);
    hero->y = onto_map((second ? g.map_second_scroll_y : g.map_scroll_y) + MIDDLE_Y, g.map_wrap_height);
    hero->screen_x = MIDDLE_X;
    hero->screen_y = MIDDLE_Y;
}

/*
 * @routine C1:DC8F PartyEnterMap
 * @routine C1:DF26 ObjectLookUpGroundParty
 * @routine C1:DE00 PartyStartScripts
 * WHAT IT DOES: Makes the three heroes ready for a map just loaded.
 * HOW: Nobody has tiles to send or a missile in the air. Each hero gets his tiles and colours, his place in the middle of the view and
 * the player who leads him. Then the ground under them is looked up, they begin to walk in, and those whom no player leads begin
 * their scripts. On the map behind door 0 they are not shown.
 */
void PartyEnterMap(void)
{
    enum { HELD_TILES_FIRST = 0x0144, HELD_TILES_EACH = 0x24, OTHER_HALF_TILES = 0x0800 };
    static const u16 body_tiles[HEROES] = { 0x23C0, 0x25C8, 0x27E0 };
    u16 half = g.object_palettes_swapped ? OTHER_HALF_TILES : 0;

    for (int i = 0; i < ACTORS; i++) {
        memset(g.actors[i].missiles, 0, sizeof g.actors[i].missiles);
        for (int tile = 0; tile < BODY_PIECES * 4; tile++) {
            g.actors[i].body_tiles[tile] = NULL;
        }
        for (int tile = 0; tile < HELD_TILES; tile++) {
            g.actors[i].held_tiles[tile] = NULL;
        }
    }
    for (int i = 0; i < HEROES; i++) {
        g.actors[i].body_tile = body_tiles[i] ^ half;
        g.actors[i].held_tile = (u16)(HELD_TILES_FIRST + i * HELD_TILES_EACH) ^ half;
    }
    PartySetColourPlaces();
    for (int i = 0; i < HEROES; i++) {
        PartyPlaceHero(&g.actors[i]);
    }
    for (int i = 0; i < HEROES; i++) {
        g.actors[i].player = PartyPlayerOfHero(&g.actors[i]);
        ObjectLookUpGround(&g.actors[i]);
    }
    PartyWalkIn();
    for (int i = 0; i < HEROES; i++) {
        PartyStartScript(&g.actors[i]);
    }
    if (g.door_number == 0) {
        for (int i = 0; i < HEROES; i++) {
            g.actors[i].look_flags = OBJECT_HIDDEN;
        }
    }
}
