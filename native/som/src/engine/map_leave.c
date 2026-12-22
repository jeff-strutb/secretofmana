/* Leaving a map: walking out at an edge, through a door, at a slant, or being taken back. */
#include "engine/map_leave.h"

#include "engine/map_return.h"
#include "engine/objects.h"
#include "engine/screen_fades.h"
#include "video/view.h"

enum { WALK = 2 };                      /* dots a frame */

static void set_party_speed(s8 across, s8 down)
{
    for (int hero = 0; hero < HEROES; hero++) {
        g.actors[hero].speed_x = across;
        g.actors[hero].speed_y = down;
    }
}

/* The way is dealt with; from now on only the fade is waited for. */
static void fade_out(void)
{
    g.leave_way = LEAVE_BY_NOTHING;
    ScreenFadeOut();
}

/*
 * @routine C0:B9B6 MapLeaveWalkEnds
 * WHAT IT DOES: Ends the short walk of the party when it is over.
 */
void MapLeaveWalkEnds(void)
{
    if (g.led_hero->stun == 0) {
        g.leave_state = 0;
        g.map_walk_way = 0;
    }
}

/* Straight on, until the led hero is hidden or past the edge of the screen. */
static void leave_straight(u8 way)
{
    enum { EDGE = 0x100 };
    Actor *hero = g.led_hero;
    bool gone = hero->look_flags & OBJECT_HIDDEN || hero->screen_x < -view.x || hero->screen_x >= EDGE + view.x
        || hero->screen_y < -view.y || hero->screen_y >= EDGE + view.y;

    g.map_walk_way = way;
    g.leave_state |= LEAVING_WALKS;
    hero->stun = 32;
    if (gone) {
        fade_out();
        return;
    }
    switch (way) {
    case LEAVE_BY_WALK_UP:
        set_party_speed(0, -WALK);
        break;
    case LEAVE_BY_WALK_DOWN:
        set_party_speed(0, WALK);
        break;
    case LEAVE_BY_WALK_RIGHT:
        set_party_speed(WALK, 0);
        break;
    case LEAVE_BY_WALK_LEFT:
        set_party_speed(-WALK, 0);
        break;
    }
}

/* What a door that opens looks like above the hero. */
typedef enum DoorPicture { DOOR_LEFT_HALF, DOOR_RIGHT_HALF, DOOR_HERO_LEFT, DOOR_HERO_RIGHT } DoorPicture;

/* The six kinds of door have five sounds. */
static const struct { u8 sound; DoorPicture picture; } doors[LEAVE_BY_STEPS_UP - LEAVE_BY_DOOR] = {
    { 0xE8, DOOR_LEFT_HALF },
    { 0xE9, DOOR_RIGHT_HALF },
    { 0xEA, DOOR_HERO_LEFT },
    { 0xEB, DOOR_HERO_RIGHT },
    { 0xEB, DOOR_LEFT_HALF },
    { 0xEC, DOOR_RIGHT_HALF }
};

/* The picture of a layer from which a field is scrolled off comes round again at the layer's height. */
static u8 line_on_screen(u16 y, u16 scroll, u16 height)
{
    enum { ABOVE = 2 };

    return (u8)(y - scroll + (y < scroll ? height : 0) - ABOVE);
}

/* What lies above the map's first row is no field of it. */
static void put_field(u8 (*fields)[MAP_FIELDS], int row, int column, u8 tile)
{
    if (row >= 0 && column >= 0)
        fields[row][column] = tile;
}

/*
 * @routine C0:BB32 MapLeaveOpenDoor
 * WHAT IT DOES: Puts the open door into the map, in the field above the hero and the one he is in, and has these rows drawn again.
 */
static void MapLeaveOpenDoor(DoorPicture picture, const Actor *hero)
{
    enum { LEFT_TOP = 0xB2, LEFT_BOTTOM = 0xB3, RIGHT_TOP = 0xB6, RIGHT_BOTTOM = 0xB7 };
    enum { BOTH_ROWS = 0x40, FIRST = 0x01, SECOND = 0x80 };     /* g.changed_field_layer */
    bool second = hero->plane & PLANE_SECOND;
    u8 (*fields)[MAP_FIELDS] = second ? g.map_second_fields : g.map_fields;
    int column = hero->x / 16 - (picture == DOOR_HERO_RIGHT ? 1 : 0);
    int row = hero->y / 16;

    if (picture != DOOR_RIGHT_HALF) {
        put_field(fields, row - 1, column, LEFT_TOP);
        put_field(fields, row, column, LEFT_BOTTOM);
        column++;
    }
    if (picture != DOOR_LEFT_HALF) {
        put_field(fields, row - 1, column, RIGHT_TOP);
        put_field(fields, row, column, RIGHT_BOTTOM);
    }

    g.changed_field_layer = BOTH_ROWS | (second ? SECOND : FIRST);
    g.changed_field_line = second ? line_on_screen(hero->y, g.map_second_scroll_y, g.map_second_wrap_height)
        : line_on_screen(hero->y, g.map_scroll_y, g.map_wrap_height);
}

/*
 * @routine C0:BAD5 MapLeaveDoorSound
 * WHAT IT DOES: Up through a door, which opens with a sound.
 */
static void leave_by_door(u8 way)
{
    Actor *hero = g.led_hero;

    ObjectAskSoundAtPlace(hero, doors[way - LEAVE_BY_DOOR].sound);
    set_party_speed(0, -WALK);
    hero->stun = 16;
    fade_out();
    MapLeaveOpenDoor(doors[way - LEAVE_BY_DOOR].picture, hero);
}

/* A few steps up, down, or in one of the four slanting directions. */
static void leave_by_steps(u8 way)
{
    g.map_walk_way = way;
    g.led_hero->stun = 24;
    g.leave_way = LEAVE_BY_NOTHING;
    switch (way) {
    case LEAVE_BY_STEPS_UP:
        set_party_speed(0, -WALK);
        break;
    case LEAVE_BY_STEPS_DOWN:
        set_party_speed(0, WALK);
        break;
    case LEAVE_BY_STEPS_DOWN_LEFT:
        set_party_speed(-WALK, WALK);
        break;
    case LEAVE_BY_STEPS_UP_RIGHT:
        set_party_speed(WALK, -WALK);
        break;
    case LEAVE_BY_STEPS_DOWN_RIGHT:
        set_party_speed(WALK, WALK);
        break;
    default:                            /* up and to the left: 16, and the numbers behind it that no way out has */
        set_party_speed(-WALK, -WALK);
        break;
    }
    ScreenFadeOutFast();
}

/*
 * @routine C0:B9C5 MapLeaveStart
 * WHAT IT DOES: Starts the party's way out of the map; one that walks to the edge is called in each frame until it is there.
 * HOW: g.party_gathering tells the followers to keep close.
 */
void MapLeaveStart(void)
{
    enum { CLOSELY = 0x80, LESS_CLOSELY = 0x40 };
    u8 way = g.leave_way;

    if (way == LEAVE_BY_FADE) {
        fade_out();
        return;
    }
    g.party_gathering = CLOSELY;
    if (way == LEAVE_BY_FADE_AFTER_WALK) {
        if (g.led_hero->stun == 0)
            fade_out();
        return;
    }
    if (way < LEAVE_BY_DOOR) {
        leave_straight(way);
        return;
    }
    g.party_gathering = LESS_CLOSELY;
    if (way < LEAVE_BY_STEPS_UP)
        leave_by_door(way);
    else
        leave_by_steps(way);
}

/*
 * @routine C0:BB11 ObjectAskSoundAtPlace
 * WHAT IT DOES: Asks for a sound that comes from where an object is on the screen.
 */
void ObjectAskSoundAtPlace(const Actor *a, u8 sound)
{
    u8 place = view_side_of(a->screen_x) & 0xF0;

    g.object_sound = sound;
    g.object_sound_side = (u8)(place | place >> 4);
}

/*
 * @routine C0:BB27 ObjectAskSoundIfPlayer
 * WHAT IT DOES: Asks for a sound at a hero's place if a player leads him.
 */
void ObjectAskSoundIfPlayer(const Actor *hero, u8 sound)
{
    if (hero->player != 0)
        ObjectAskSoundAtPlace(hero, sound);
}

/*
 * @routine C0:BBD1 MapLeaveTakenBack
 * WHAT IT DOES: Takes the party off the map and back to the place that was kept.
 */
void MapLeaveTakenBack(Actor *hero)
{
    enum { DOWN_THERE = 1 };

    set_party_speed(0, 0);
    hero->rise = 0;
    if (g.event_state == EVENT_NONE)
        g.led_hero = hero;
    MapRecallReturn();
    g.leave_way = LEAVE_BY_FADE;
    g.arrive_facing = DOWN_THERE;
    g.leave_state = LEAVING_MAP;
    g.map_arrival_kind = ARRIVAL_AS_NOTED;
}

/*
 * @routine C0:BC01 MapLeaveForFlight
 * WHAT IT DOES: Fades the map out; a flight that goes by itself follows.
 */
void MapLeaveForFlight(void)
{
    ScreenFadeOutFast();
    g.leave_state = LEAVING_FOR_FLIGHT | LEAVING_FOR_SHOW;
}
