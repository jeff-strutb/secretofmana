/* The three heroes as they come onto a map: where they stand, and how they walk in. */
#include "som.h"

enum {
    RECORD = 0x200,
    HERO_2 = RECORD,
    HERO_3 = 2 * RECORD,
    HEROES_END = 3 * RECORD,
    SECOND_PLANE = 0x80,
    LEFTWARDS = 0x82            /* a speed of 2 to the left, or upwards */
};

/* The same byte, or word, in the records of all heroes. */
static void all_heroes(u32 field, u8 value)
{
    for (u16 hero = 0; hero < HEROES_END; hero += RECORD) {
        wr8(field + hero, value);
    }
}

static void all_heroes_word(u32 field, u16 value)
{
    for (u16 hero = 0; hero < HEROES_END; hero += RECORD) {
        wr16(field + hero, value);
    }
}

/*
 * @routine C1:DC8F PartyEnterMap
 * WHAT IT DOES: Makes the three heroes ready for a map just loaded.
 * HOW: The list of ready speeds comes into work RAM and two tables at $0C00 and $D000 are emptied. Each
 * hero gets his room in the lists of tiles to send, his tiles and colours (with $98 as a mask), his place
 * in the middle of the view, and the player who leads him. Then the ground under them is looked up, they
 * begin to walk in, and those whom no player leads begin their scripts. On the map behind door 0 they
 * are not shown.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void PartyEnterMap(void)
{
    static const u16 body_look[3] = { 0x23C0, 0x25C8, 0x27E0 };

    ObjectStepTableCopy();
    for (int i = 0x3FE; i >= 0; i -= 2) {
        wr16(hero_body_tile_lists + (u32)i, 0xCB00);
    }
    for (int i = 0x1FE; i >= 0; i -= 2) {
        wr16(missile_kind + (u32)i, 0);
    }
    for (u16 i = 0; i < 3; i++) {
        wr16(object_body_tiles + i * RECORD, (u16)(0x0C00 + i * 0x20));
    }
    for (u16 i = 0; i < 3; i++) {
        wr16(object_held_tiles + i * RECORD, (u16)(0x0C60 + i * 0x50));
    }
    for (u16 i = 0; i < 3; i++) {
        wr16(object_body_tile + i * RECORD, body_look[i] ^ rd16(object_tiles_flip));
    }
    for (u16 i = 0; i < 3; i++) {
        wr16(object_held_tile + i * RECORD, (u16)(0x0144 + i * 0x24) ^ rd16(object_tiles_flip));
    }
    PartySetColourPlaces();
    PartyPlaceHero(0);
    PartyPlaceHero(HERO_2);
    PartyPlaceHero(HERO_3);
    wr8(hero_unread_number, 8);
    wr8(girl_unread_number, 4);
    wr8(sprite_child_unread_number, 0);
    wr8(object_player, PartyPlayerOfHero(1));
    wr8(girl_player, PartyPlayerOfHero(2));
    wr8(sprite_child_player, PartyPlayerOfHero(4));
    u16 rest = ObjectLookUpGroundParty();
    rest = PartyWalkIn(rest);
    PartyStartScripts(rest);
    if (rd16(door_number) == 0) {
        all_heroes(object_look_flags, 0x80);
    }
}

/* Two heroes step aside to the left, the first of them farther. */
static void step_aside(u16 far, u16 near)
{
    wr8(object_speed_x + far, LEFTWARDS);
    wr8(object_speed_x + near, LEFTWARDS);
    wr8(object_stun + near, 8);
    wr8(object_stun + far, 18);
}

/*
 * @routine C1:DD66 PartyWalkIn
 * WHAT IT DOES: Starts the heroes' first steps on a map, by the way they came.
 * HOW: $E1 is the way of the door: 0 no steps, 1 to 4 in from an edge of the view, 5 and more only some
 * steps. The edge follows from the direction, given in $E0 or else the one the leader faces. If one of
 * the low two bits of $E8 is set instead, all are held for a while and the two who follow step aside to
 * the left, one behind the other.
 * WAITS: no.
 * Entry: a its high byte handed through. Exit: a, only the high byte of which counts.
 */
u16 PartyWalkIn(u16 a)
{
    u16 leader = rd16(led_hero);
    u8 held = rd8(map_arrival_kind) & 3;
    if (held != 0) {
        all_heroes(object_hidden, held & 2 ? 0xA8 : 0x28);
        switch (rd8(led_hero + 1)) {        /* the leader's record, high byte */
        case 0:
            step_aside(HERO_2, HERO_3);
            break;
        case 2:
            step_aside(HERO_3, 0);
            break;
        default:
            step_aside(HERO_2, 0);
            break;
        }
        return W(HI(a), 18);
    }

    u8 way = rd8(map_walk_way);
    if (way == 0) {
        return W(HI(a), 0);
    }
    wr8(leave_state, 0x20);
    if (way >= 5) {
        return PartyWalkInSteps(way);
    }
    u8 given = rd8(leave_way_and_facing);
    if (given & 0x80) {
        switch (given & 0x60) {
        case 0x00:
            return PartyWalkInBottom();
        case 0x20:
            return PartyWalkInTop();
        case 0x40:
            return PartyWalkInLeft();
        default:
            return PartyWalkInRight();
        }
    }
    u8 facing = rd8(object_facing + leader);
    if (facing & 0x80) {
        return PartyWalkInRight();
    }
    if (facing == 0) {
        return PartyWalkInBottom();
    }
    return facing & 1 ? PartyWalkInTop() : PartyWalkInLeft();
}

/*
 * @routine C1:DE00 PartyStartScripts
 * WHAT IT DOES: Starts the scripts of the heroes whom no player leads.
 * HOW: One hero after the other.
 * WAITS: no.
 * Entry: a its high byte handed through. Exit: nothing.
 */
void PartyStartScripts(u16 a)
{
    a = PartyStartScript(a, 0);
    a = PartyStartScript(a, HERO_2);
    (void)PartyStartScript(a, HERO_3);
}

/*
 * @routine C1:DE11 PartyStartScript
 * WHAT IT DOES: Starts the script of one hero, if he is in play and no player leads him.
 * HOW: The script goes by his kind.
 * WAITS: no.
 * Entry: a its high byte handed through, x the hero's record. Exit: a, only the high byte of which counts.
 */
u16 PartyStartScript(u16 a, u16 x)
{
    u8 state = rd8(object_state + x);
    if (state == 0 || (state & 0x80)) {
        return W(HI(a), state);
    }
    u8 player = rd8(object_player + x);
    if (player != 0) {
        return W(HI(a), player);
    }
    return ActorDoorScriptStart(W(HI(a), rd8(object_body_kind + x)), x).a;
}

/*
 * @routine C1:DE27 PartyWalkInSteps
 * WHAT IT DOES: Lets all heroes take 12 frames of steps where they stand.
 * HOW: By the way of the door: 11 up, 12 down, 13 down to the left, 14 up to the right, 15 down to the
 * right, the others up to the left. The word is the speed across in the low byte and down in the high one.
 * WAITS: no.
 * Entry: a the way, 5 or more. Exit: a, only the high byte of which counts: the speed down.
 */
u16 PartyWalkInSteps(u8 way)
{
    u16 speeds;
    switch (way) {
    case 11:
        speeds = 0x8200;
        break;
    case 12:
        speeds = 0x0200;
        break;
    case 13:
        speeds = 0x0282;
        break;
    case 14:
        speeds = 0x8202;
        break;
    case 15:
        speeds = 0x0202;
        break;
    default:
        speeds = 0x8282;
        break;
    }
    all_heroes_word(object_speed_x, speeds);
    all_heroes(object_stun, 12);
    return W(HI(speeds), 12);
}

/* The place of the view on the map, for the plane the leader is on. */
static u16 view_place(u32 first_plane, u32 second_plane)
{
    u16 leader = rd16(led_hero);
    u8 plane = rd8(object_plane + leader);
    u16 place = rd16(first_plane);
    if (plane & SECOND_PLANE) {
        place = rd16(second_plane);
    }
    return place;
}

/* A place brought back onto a map that joins up with itself. */
static u16 onto_map(u16 place, u32 size)
{
    if (place >= rd16(size)) {
        place = (u16)(place - rd16(size));
    }
    return place;
}

/*
 * @routine C1:DE69 PartyWalkInTop
 * WHAT IT DOES: Lets the heroes walk in from the upper edge of the view, downwards.
 * HOW: All get the view's upper line as their place down.
 * WAITS: no.
 * Entry: nothing. Exit: a, only the high byte of which counts: the speed down.
 */
u16 PartyWalkInTop(void)
{
    all_heroes_word(object_y, view_place(map_scroll_y, map_second_scroll_y));
    PartyWalkInStart(0x0200);
    return 0x0224;
}

/*
 * @routine C1:DE87 PartyWalkInBottom
 * WHAT IT DOES: Lets the heroes walk in from the lower edge of the view, upwards.
 * HOW: All get the line 224 dots below the view's upper one, brought back onto the map.
 * WAITS: no.
 * Entry: nothing. Exit: a, only the high byte of which counts: the speed down.
 */
u16 PartyWalkInBottom(void)
{
    u16 line = (u16)(view_place(map_scroll_y, map_second_scroll_y) + 224);
    all_heroes_word(object_y, onto_map(line, map_wrap_height));
    PartyWalkInStart(0x8200);
    return 0x8224;
}

/*
 * @routine C1:DEAF PartyWalkInLeft
 * WHAT IT DOES: Lets the heroes walk in from the left edge of the view, to the right.
 * HOW: All get the view's left column as their place across.
 * WAITS: no.
 * Entry: nothing. Exit: a, only the high byte of which counts: the speed down.
 */
u16 PartyWalkInLeft(void)
{
    all_heroes_word(object_x, view_place(map_scroll_x, map_second_scroll_x));
    PartyWalkInStart(0x0002);
    return 0x0024;
}

/*
 * @routine C1:DECD PartyWalkInRight
 * WHAT IT DOES: Lets the heroes walk in from the right edge of the view, to the left.
 * HOW: All get the column 256 dots right of the view's left one, brought back onto the map.
 * WAITS: no.
 * Entry: nothing. Exit: a, only the high byte of which counts: the speed down.
 */
u16 PartyWalkInRight(void)
{
    u16 column = (u16)(view_place(map_scroll_x, map_second_scroll_x) + 256);
    all_heroes_word(object_x, onto_map(column, map_wrap_width));
    PartyWalkInStart(0x0082);
    return 0x0024;
}

/*
 * @routine C1:DEF3 PartyWalkInStart
 * WHAT IT DOES: Gives all heroes the speeds for walking in, for 36 frames.
 * HOW: Writes the two speeds together and the frames in which they can not act.
 * WAITS: no.
 * Entry: a the speed across in the low byte, down in the high one. Exit: nothing.
 */
void PartyWalkInStart(u16 speeds)
{
    all_heroes_word(object_speed_x, speeds);
    all_heroes(object_stun, 36);
}

/*
 * @routine C1:DF0A PartyPlayerOfHero
 * WHAT IT DOES: Which player leads a hero.
 * HOW: Looks for the hero's bit in the three players' bytes.
 * WAITS: no.
 * Entry: a the hero's bit: 1, 2 or 4. Exit: a the player's bit, 0 for nobody.
 */
u8 PartyPlayerOfHero(u8 hero)
{
    if (hero & rd8(player_hero_bits)) {
        return 1;
    }
    if (hero & rd8(player_hero_bits + 1)) {
        return 2;
    }
    if (hero & rd8(player_hero_bits + 2)) {
        return 4;
    }
    return 0;
}

/*
 * @routine C1:DF96 PartySetColourPlaces
 * WHAT IT DOES: Says where in the palettes each hero's colours go.
 * HOW: The body's 15 colours take a palette each from the second one on ($22, $42, $62), the few of the
 * weapon five colours each in the first ($02, $0C, $16). While $98 is not 0, all of them lie in the upper
 * four palettes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void PartySetColourPlaces(void)
{
    u16 body = rd16(object_tiles_flip) != 0 ? 0xA2 : 0x22;
    for (u16 hero = 0; hero < HEROES_END; hero += RECORD) {
        wr16(object_colours_at + hero, body);
        body += 0x20;
    }
    u16 weapon = rd16(object_tiles_flip) != 0 ? 0x82 : 0x02;
    for (u16 hero = 0; hero < HEROES_END; hero += RECORD) {
        wr16(object_few_colours_at + hero, weapon);
        weapon += 10;
    }
}

/*
 * @routine C1:E06F PartyPlaceHero
 * WHAT IT DOES: Makes one hero's record ready for a new map and stands him in the middle of the view.
 * HOW: His colours and the values of his kind are loaded and what he was doing is forgotten. With bit 7
 * of $E0 set, bits 5 and 6 are the direction he faces (3 is to the left). The plane is bit 7 of $BF, or of
 * $CD0A while bit 7 of $E8 is set. His place is 128 dots right of the view's corner and 114 below it.
 * WAITS: no.
 * Entry: x the hero's record. Exit: nothing.
 */
void PartyPlaceHero(u16 x)
{
    (void)ObjectLoadColours(x, false);
    ObjectCopyKindValues(x);
    ObjectClearRecord(x);
    wr8(object_set_animation + x, 0);
    wr8(actor_charge + x, 0);
    u8 given = rd8(leave_way_and_facing);
    if (given & 0x80) {
        u8 facing = (given >> 5) & 3;
        wr8(object_facing + x, facing == 3 ? 0x82 : facing);
    }
    wr8(object_body_pieces + x, 1);
    wr8(object_body_bank + x, 0xD2);
    u8 plane = rd8(arrival_plane_or_entering);
    if (rd8(map_arrival_kind) & 0x80) {
        plane = rd8(return_plane);
    }
    plane &= SECOND_PLANE;
    wr8(object_plane + x, plane);
    u16 column = rd16(map_scroll_x);
    u16 line = rd16(map_scroll_y);
    if (plane != 0) {
        column = rd16(map_second_scroll_x);
        line = rd16(map_second_scroll_y);
    }
    wr16(object_x + x, onto_map((u16)(column + 128), map_wrap_width));
    wr16(object_y + x, onto_map((u16)(line + 114), map_wrap_height));
}
