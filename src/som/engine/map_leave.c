/* Leaving a map: walking out at an edge, through a door, at a slant, or being taken back. */
#include "som.h"

/* $E0: how the map is left, in the low five bits. */
enum {
    WAY_MASK = 0x1F,
    WAY_NONE = 0,
    WAY_DOOR = 0x05,
    WAY_SLANT = 0x0B,
    WAY_WAIT = 0x1E,
    WAY_DONE = 0x1F
};
/* $FF: what goes on. */
enum { TO_FLIGHT = 0x81, LEAVING = 0x40, WALKS_OUT = 0x20 };

static void set_party_speed(u16 speed)
{
    wr16(object_speed_x, speed);
    wr16(girl_speed_x, speed);
    wr16(sprite_child_speed_x, speed);
}

/* The way is dealt with; from now on only the fade is waited for. */
static void close_way(void)
{
    u8 way = rd8(leave_way_and_facing) & (u8)~WAY_MASK;
    wr8(leave_way_and_facing, way | WAY_DONE);
}

static void fade_out(void)
{
    set8(leave_way_and_facing, WAY_DONE);
    ScreenFadeOut();
}

/*
 * @routine C0:B9B6 MapLeaveWalkEnds
 * WHAT IT DOES: Ends the short walk of the party when it is over.
 * HOW: The led hero's count at $E00A says how long it lasts; at 0 $FF and $E1
 * are cleared.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapLeaveWalkEnds(void)
{
    u16 hero = rd16(led_hero);
    if (rd8(object_stun + hero) == 0) {
        wr8(leave_state, 0);
        wr8(map_walk_way, 0);
    }
}

/* Ways 1 to 4: straight on, up, down, right or left, until the edge is passed. */
static void leave_straight(u16 hero, u8 way)
{
    wr8(map_walk_way, way);
    wr8(scratch_a, (u8)(way - 1));
    set8(leave_state, WALKS_OUT);
    if (rd8(object_look_flags + hero) & 0x80 || rd16(object_screen_x + hero) >= 0x0100
        || rd16(object_screen_y + hero) >= 0x0100) {
        wr8(object_stun + hero, 0x20);
        fade_out();
        return;
    }
    u16 speed;
    switch (rd8(scratch_a)) {
    case 0:
        speed = 0x8200;
        break;
    case 1:
        speed = 0x0200;
        break;
    case 2:
        speed = 0x0002;
        break;
    default:
        speed = 0x0082;
        break;
    }
    wr8(object_stun + hero, 0x20);
    set_party_speed(speed);
}

/* Ways 5 to 10: up through a door, which opens with a sound. */
static void leave_by_door(u16 hero, u8 way)
{
    u8 door = HI(MapLeaveDoorSound(way, hero));
    wr8(object_speed_y, 0x82);
    wr8(girl_speed_y, 0x82);
    wr8(sprite_child_speed_y, 0x82);
    wr8(object_speed_x, 0);
    wr8(girl_speed_x, 0);
    wr8(sprite_child_speed_x, 0);
    wr8(object_stun + hero, 0x10);
    close_way();
    ScreenFadeOut();
    MapLeaveOpenDoor(door, hero);
}

/* Ways 11 and on: up, down, or in one of the four slanting directions. */
static void leave_at_slant(u16 hero, u8 way)
{
    wr8(map_walk_way, way);
    wr8(object_stun + hero, 0x18);
    close_way();
    u16 speed;
    switch (way) {
    case 0x0B:
        speed = 0x8200;
        break;
    case 0x0C:
        speed = 0x0200;
        break;
    case 0x0D:
        speed = 0x0282;
        break;
    case 0x0E:
        speed = 0x8202;
        break;
    case 0x0F:
        speed = 0x0202;
        break;
    default:
        speed = 0x8282;
        break;
    }
    set_party_speed(speed);
    (void)ScreenFadeOutFast();
}

/*
 * @routine C0:B9C5 MapLeaveStart
 * WHAT IT DOES: Starts the party's way out of the map.
 * HOW: The way is in the low five bits of $E0. With none the screen just fades out;
 * $1E waits until the led hero's count has run out. 1 to 4 walk straight on, and
 * fade once the hero is hidden or past the edge of the screen; 5 to 10 open a
 * door above the hero; from 11 on the party walks up, down or at a slant.
 * Speeds have the way down in the high byte, the way across in the low one, bit 7
 * for up and left. $4E tells the others to follow closely.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapLeaveStart(void)
{
    u16 hero = rd16(led_hero);
    u8 way = rd8(leave_way_and_facing) & WAY_MASK;
    if (way == WAY_NONE) {
        fade_out();
        return;
    }
    wr8(party_gathering, 0x80);
    if (way == WAY_WAIT) {
        if (rd8(object_stun + hero) == 0) {
            fade_out();
        }
        return;
    }
    if (way < WAY_DOOR) {
        leave_straight(hero, way);
        return;
    }
    wr8(party_gathering, rd8(party_gathering) >> 1);
    if (way < WAY_SLANT) {
        leave_by_door(hero, way);
    } else {
        leave_at_slant(hero, way);
    }
}

/*
 * @routine C0:BAD5 MapLeaveDoorSound
 * WHAT IT DOES: Plays the sound of a door and says which picture it has.
 * HOW: The six ways 5 to 10 have five sounds, $E8 to $EC, and four pictures.
 * WAITS: no.
 * Entry: a the way, x the hero's record. Exit: a the picture, 0 to 3, in the high
 * byte.
 */
u16 MapLeaveDoorSound(u8 a, u16 x)
{
    u8 picture;
    u8 sound;
    switch (a) {
    case 5:
        picture = 0;
        sound = 0xE8;
        break;
    case 6:
        picture = 1;
        sound = 0xE9;
        break;
    case 7:
        picture = 2;
        sound = 0xEA;
        break;
    case 8:
        picture = 3;
        sound = 0xEB;
        break;
    case 9:
        picture = 0;
        sound = 0xEB;
        break;
    default:
        picture = 1;
        sound = 0xEC;
        break;
    }
    ObjectAskSoundAtPlace(sound, x);
    return W(picture, 0);
}

/*
 * @routine C0:BB11 ObjectAskSoundAtPlace
 * WHAT IT DOES: Asks for a sound that comes from where an object is on the screen.
 * HOW: The sound's number goes to $95. The upper four bits of the object's place
 * across go to $0118, and twice into $0119, which the sound gets as its place.
 * WAITS: no.
 * Entry: a the sound, x the object's record. Exit: nothing.
 */
void ObjectAskSoundAtPlace(u8 a, u16 x)
{
    wr8(object_sound, a);
    u8 place = rd8(object_screen_x + x) & 0xF0;
    wr8(object_sound_digit, place);
    wr8(object_sound_side, (u8)(place >> 4 | rd8(object_sound_digit)));
}

/*
 * @routine C0:BB27 ObjectAskSoundIfPlayer
 * WHAT IT DOES: Asks for a sound at a hero's place if a player leads him.
 * HOW: Looks at $E02C, which is 0 for a hero who goes by himself.
 * WAITS: no.
 * Entry: a the sound, x the hero's record. Exit: nothing.
 */
void ObjectAskSoundIfPlayer(u8 a, u16 x)
{
    if (rd8(object_player + x) >= 1) {
        ObjectAskSoundAtPlace(a, x);
    }
}

/* A field of the map in work RAM, counted from the one at $00. */
static void put_field(u16 at, u8 tile)
{
    wr8(rd24(scratch_a) + at, tile);
}

/*
 * @routine C0:BB32 MapLeaveOpenDoor
 * WHAT IT DOES: Puts the open door into the map, in the field above the hero.
 * HOW: A layer has a byte a field, 128 to a row; the second layer begins $4000
 * bytes behind the first in $7F. The left half of a door is tiles $B2 and $B3, the
 * right half $B6 and $B7; picture 0 is a left half, 1 a right half, 2 both with the
 * hero at the left one and 3 both with him at the right one. $82 names the layer
 * whose rows are to be sent to the screen anew, and $83 the line they start from:
 * the hero's in the picture, less 2.
 * WAITS: no.
 * Entry: a the picture, x the hero's record. Exit: nothing.
 */
void MapLeaveOpenDoor(u8 a, u16 x)
{
    enum { ROW = 0x80, LEFT_TOP = 0xB2, LEFT_BOTTOM = 0xB3, RIGHT_TOP = 0xB6, RIGHT_BOTTOM = 0xB7 };

    wr8(scratch_c, 0x7F);
    wr8(changed_field_layer, 0x41);
    u16 layer = 0;
    if (rd8(object_plane + x) & 0x80) {
        wr8(changed_field_layer, 0xC0);
        layer = 0x4000;
    }
    wr16(scratch_a, layer);
    wr16(scratch_e, rd16(object_x + x) >> 4);
    u16 field = (u16)((rd16(object_y + x) & 0x0FF0) << 3);
    field |= rd16(scratch_e);
    field += rd16(scratch_a);
    wr16(scratch_a, (u16)(field - ROW));

    if (a == 0) {
        put_field(0, LEFT_TOP);
        put_field(ROW, LEFT_BOTTOM);
    } else if (a == 1) {
        put_field(0, RIGHT_TOP);
        put_field(ROW, RIGHT_BOTTOM);
    } else {
        if (a != 2) {
            wr16(scratch_a, (u16)(rd16(scratch_a) - 1));
        }
        put_field(0, LEFT_TOP);
        put_field(1, RIGHT_TOP);
        put_field(ROW, LEFT_BOTTOM);
        put_field(ROW + 1, RIGHT_BOTTOM);
    }

    bool second_layer = rd8(changed_field_layer) & 0x80;
    u16 line = rd16(object_y + x);
    u16 scroll = second_layer ? rd16(map_second_scroll_y) : rd16(map_scroll_y);
    if (line >= scroll) {
        line -= scroll;
    } else {
        line -= scroll;
        line += second_layer ? rd16(second_wrap_or_hover_drift) : rd16(map_wrap_height);
    }
    wr8(changed_field_line, (u8)(LO(line) - 2));
}

/*
 * @routine C0:BBD1 MapLeaveTakenBack
 * WHAT IT DOES: Takes the party off the map and back to the place that was kept.
 * HOW: The party stops, the hero concerned becomes the led one unless an event
 * runs, the kept way back is fetched, and the marks for leaving and for arriving
 * that way are set.
 * WAITS: no.
 * Entry: x the record of the hero whose $E04A is set. Exit: nothing.
 */
void MapLeaveTakenBack(u16 x)
{
    set_party_speed(0);
    wr16(object_rise + x, 0);
    if (rd8(event_state) == 0) {
        wr16(led_hero, x);
    }
    MapRecallReturn();
    wr8(leave_way_and_facing, 0xA0);
    wr8(leave_state, LEAVING);
    wr8(map_arrival_kind, 0x80);
}

/*
 * @routine C0:BC01 MapLeaveForFlight
 * WHAT IT DOES: Fades the map out; the flight over the world follows.
 * HOW: $FF gets bit 7, for the flight, and bit 0, which tells the flight how it
 * starts.
 * WAITS: no.
 * Entry: nothing. Exit: a $81, y the pace of the fade.
 */
struct r_a8_y16 MapLeaveForFlight(void)
{
    u16 fade = ScreenFadeOutFast();
    wr8(leave_state, TO_FLIGHT);
    return (struct r_a8_y16){ TO_FLIGHT, fade };
}
