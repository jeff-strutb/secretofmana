/*
 * object_orders.c: the orders between the steps of an object's animation: speed, sounds, colours, the screen.
 *
 * Several of them, by an oversight of the original, change nobody_on_screen for the object's next script (ScriptCall in
 * sprite/script_run.h). Each that does says to what; the others leave it alone.
 */
#include "engine/object_orders.h"

#include "audio/sound.h"
#include "data/data.h"
#include "engine/effect_pictures.h"
#include "engine/objects.h"
#include "engine/screen_fades.h"
#include "plus/art.h"
#include "video/view.h"

enum {
    PAIR_FIRST = 0xB0,          /* from here on a byte belongs to the order */
    MIDDLE_FIRST = 0xF0,        /* two bytes */
    LONG_FIRST = 0xF8,          /* three */

    READY_SPEEDS_FIRST = 0x8F, PACES_FIRST = 0xAB
};
enum { GLOW_PART = 0xC0, GLOW_WHOLE = 0xC8, SPEEDS_FIRST = 0xD0 };

/* The boss in play has colours of its own to look after, and so has whoever stands in the records behind the heroes. */
static bool colours_are_noted(const Actor *a)
{
    return g.boss_in_play && !actor_is_hero(a);
}

/* A speed across, as for one who faces right: turned round for one who faces left. */
static s8 way_forward(const Actor *a, s8 speed)
{
    return a->facing & FACES_LEFT ? (s8)-speed : speed;
}

/* A speed of a byte with sign; the lowest number is no speed. */
static s8 speed_of_byte(u8 byte)
{
    return byte == 0x80 ? 0 : (s8)byte;
}

/* The same of half a byte, -7 to 7. */
static s8 speed_of_digit(u8 digit)
{
    return digit == 8 ? 0 : (s8)(digit < 8 ? digit : digit - 16);
}

static void set_digit_speeds(Actor *a, u8 speeds)
{
    a->speed_x = way_forward(a, speed_of_digit(speeds & 0x0F));
    a->speed_y = speed_of_digit(speeds >> 4);
}

static void few_colours(Actor *a, u8 row)
{
    a->part_cycle.flags = 0;
    EffectColoursLoad(a, row);
}

/*
 * @routine C1:D503 ObjectSoundSide
 * @routine C1:D517 ObjectSoundSideOwn
 * @routine C1:D51F ObjectSoundSideJoin
 * WHAT IT DOES: Where across the screen an object's sound is heard: its place there in sixteenths, twice. (The original means to let
 * the sound end at the object's partner, but reads the object itself both times.)
 */
u8 ObjectSoundSide(const Actor *a)
{
    u8 side = view_sound_side(a->screen_x);

    g.object_sound_side = side | side >> 4;
    return g.object_sound_side;
}

/* Orders 0x8F to 0xAA: speeds that lie ready. Who walks at a slant goes down or up as fast as across. */
static void set_ready_speeds(Actor *a, const ReadySpeed *speed)
{
    if (speed->across != SPEED_STAYS) {
        a->speed_x = way_forward(a, speed_of_data(speed->across));
        if (a->slant != 0) {
            a->speed_y = (s8)(a->slant * a->speed_x);
        }
    }
    if (speed->down != SPEED_STAYS) {
        a->speed_y = speed_of_data(speed->down);
    }
    if (speed->rise != SPEED_STAYS) {
        a->rise = (s8)speed->rise;
    }
}

/* Orders 0xC0 to 0xCF: colours that move from a set through the one to four behind it, round or back and forth. */
static ColourCycle glow(u8 order, u8 set)
{
    return (ColourCycle){
        .flags = CYCLE_RUNS | (order & 4 ? CYCLE_BACK_AND_FORTH : 0),
        .first = set,
        .last = (u8)(set + (order & 3) + 1),
        .now = (u8)(set + 1)
    };
}

/* Colours that turn round among themselves, from the one in the high digit to the last. Where the first is not before the
   last its number is taken for the flags, an oversight: nothing moves then. */
static void begin_turning(ColourCycle *cycle, u8 first, u8 last)
{
    cycle->first = first;
    cycle->now = last;
    cycle->flags = first >= last ? first : CYCLE_RUNS | CYCLE_TURNS_ROUND;
}

/* Orders 0xC0 to 0xC7. */
static void glow_part(Actor *a, u8 order, u8 set, bool *nobody_on_screen)
{
    a->part_cycle = glow(order, set);
    *nobody_on_screen = set < 0x80 && a->part_cycle.last >= 0x80;
    EffectColoursLoad(a, set);
}

/* Order 0xD4: the one this object is after stands where it stands and starts an animation, unless he is busy. */
static void place_partner(const Actor *a, u8 animation)
{
    /* nobody chosen is the first record in the original: the boy */
    Actor *partner = a->target != NULL ? a->target : &g.actors[BOY];

    if (partner->effect != EFFECT_NONE && partner->effect != EFFECT_NUMBER) {
        return;
    }
    partner->x = a->x;
    partner->y = a->y;
    partner->speed_x = 0;
    partner->speed_y = 0;
    partner->animation = animation;
    partner->deed = DEED_POSE;
    partner->order_done = true;
    partner->animated = ANIMATE_ANEW;
}

/*
 * @routine C1:D5CB ObjectDoShortOrder
 * WHAT IT DOES: Carries out an order below 0xB0, which stands by itself.
 */
static void ObjectDoShortOrder(Actor *a, u8 order, bool *nobody_on_screen)
{
    enum { SHAKE_DOWN = 0xE0, SHAKE_ACROSS = 0x60, TREMBLE_TIME = 16 };

    if (order >= PACES_FIRST) {                         /* how many frames pass between two steps */
        a->pace = a->pace_count = (u8)(order - PACES_FIRST);
        *nobody_on_screen = false;
        return;
    }
    if (order >= READY_SPEEDS_FIRST) {
        set_ready_speeds(a, &data.ready_speeds[order - READY_SPEEDS_FIRST]);
        *nobody_on_screen = false;
        return;
    }

    switch (order) {
    case 0x80:                                          /* its own colours */
        *nobody_on_screen = false;
        if (colours_are_noted(a)) {
            a->colour_orders.order = order;
        } else {
            ObjectRestoreColours(a);
        }
        break;
    case 0x82:                                          /* the few colours of its weapon */
    case 0x83:
        few_colours(a, a->colours);
        break;
    case 0x84:                                          /* it trembles: across, or down */
    case 0x85:
        a->look_flags |= order == 0x84 ? 2 : 1;
        a->tremble_time = TREMBLE_TIME;
        *nobody_on_screen = false;
        break;
    case 0x86:
        a->look_flags |= OBJECT_BODY_FLICKERS;
        break;
    case 0x87:
        a->look_flags |= OBJECT_HELD_FLICKERS;
        break;
    case 0x88:                                          /* it is seen again, and does not flicker */
        a->look_flags &= 0x0F;
        break;
    case 0x89:                                          /* the object is gone; a hero stays */
        if (!actor_is_hero(a)) {
            a->state = ACTOR_FREE;
            a->asleep = false;
        }
        break;
    case 0x8A:                                          /* the shaking of the screen */
        g.screen_shake = 0;
        break;
    case 0x8B:
        g.screen_shake = SHAKE_DOWN;
        break;
    case 0x8C:
        g.screen_shake = SHAKE_ACROSS;
        break;
    case 0x8D:                                          /* what it holds glows */
        glow_part(a, GLOW_PART, a->colours, nobody_on_screen);
        break;
    case 0x8E:
        break;
    default:                                            /* 0x81, as every number below it: the weapon's colours, afresh from its record */
        a->colours = data.weapons[a->weapon_in_hand].colours;
        few_colours(a, a->colours);
        *nobody_on_screen = false;
        break;
    }
}

/*
 * @routine C1:D6EF ObjectDoPairOrder
 * WHAT IT DOES: Carries out an order from 0xB0 to 0xEF, `number` being the byte behind it.
 */
static void ObjectDoPairOrder(Actor *a, u8 order, u8 number, bool *nobody_on_screen)
{
    if (order >= GLOW_WHOLE && order < SPEEDS_FIRST) {
        *nobody_on_screen = false;
        if (colours_are_noted(a)) {
            a->colour_orders.order = order;
            a->colour_orders.number = number;
        } else {
            a->palette_cycle = glow(order, number);
            ObjectShowColourSet(a, number);
        }
        return;
    }
    if (order >= GLOW_PART && order < GLOW_WHOLE) {
        glow_part(a, order, number, nobody_on_screen);
        return;
    }

    switch (order) {
    case 0xB0:                                          /* another set of colours */
        *nobody_on_screen = false;
        if (colours_are_noted(a)) {
            a->colour_orders = (ColourOrders){ order, number, order, number };
        } else {
            a->palette_cycle.flags = 0;
            ObjectShowColourSet(a, number);
        }
        break;
    case 0xB1:                                          /* other few colours, to stay */
        a->colours = number;
        few_colours(a, number);
        break;
    case 0xB2:                                          /* and for now */
    case 0xB3:
        few_colours(a, number);
        break;
    case 0xB4:                                          /* the colours turn round */
        *nobody_on_screen = false;
        if (colours_are_noted(a)) {
            a->colour_orders.order = order;
            a->colour_orders.number = number;
        } else {
            begin_turning(&a->palette_cycle, number >> 4, number & 0x0F);
        }
        break;
    case 0xB5:                                          /* the screen flickers */
        g.flicker_step = number;
        g.screen_effects |= SCREEN_FLICKERS;
        break;
    case 0xB6:                                          /* it fades out, or in */
    case 0xB7:
        g.fade_goal = order == 0xB6 ? 0 : 15;
        g.fade_count = g.fade_pace = number;
        g.screen_effects |= SCREEN_FADES;
        break;
    case 0xB9:                                          /* the pause between two movements of the few colours */
        a->colour_pace = number & 0x0F;
        a->colour_wait = 0;
        break;
    case 0xBA:                                          /* the few colours turn round */
        begin_turning(&a->part_cycle, number >> 4, (u8)((number & 0x0F) - 1));
        break;
    case 0xBC:
        g.screen_shake = number;
        break;
    case 0xD0:
        set_digit_speeds(a, number);
        break;
    case 0xD1:
        a->speed_y = speed_of_byte(number);
        *nobody_on_screen = (number & 0x40) != 0;
        break;
    case 0xD2:
        a->speed_x = way_forward(a, speed_of_byte(number));
        *nobody_on_screen = (number & 0x40) != 0;
        break;
    case 0xD3:
        a->rise = (s8)number;
        break;
    case 0xD4:
        place_partner(a, number);
        break;
    default:                                            /* 0xB8, 0xBB, 0xBD to 0xBF and from 0xD5 on: nothing */
        break;
    }
}

/* The colour over the picture, of a byte that holds an amount in its low five bits and which of blue, green and red it is for in
   the others. A part that is not named stays as it was. */
static void set_fixed_colour(u8 colour)
{
    enum { RED = 0x20, GREEN = 0x40, BLUE = 0x80 };
    u16 amount = colour & 31;

    if (colour & RED) {
        picture.fixed_colour = (u16)((picture.fixed_colour & ~31) | amount);
    }
    if (colour & GREEN) {
        picture.fixed_colour = (u16)((picture.fixed_colour & ~(31 << 5)) | amount << 5);
    }
    if (colour & BLUE) {
        picture.fixed_colour = (u16)((picture.fixed_colour & ~(31 << 10)) | amount << 10);
    }
}

/*
 * @routine C1:D52A ObjectOrderMiddle
 * WHAT IT DOES: The orders 0xF0, three speeds of a digit each, 0xF1, steps somewhere else, and 0xF2 to 0xF7, which colour the
 * picture for a while.
 */
static const u8 *ObjectOrderMiddle(Actor *a, const u8 *at)
{
    enum { TAKE_AWAY = 0x80, TINTED = SHOW_1 | SHOW_2 | SHOW_BACK };

    if (at[0] == 0xF0) {
        u8 rise = at[2] & 0x0F;
        a->rise = (s8)(rise < 8 ? rise : 8 - rise);
        set_digit_speeds(a, at[1]);
        return at + 3;
    }
    if (at[0] == 0xF1) {
        a->steps_away++;
        a->steps_back = at + 1 + sizeof(DataLink);
        return data_linked(*(const DataLink *)(at + 1));
    }

    picture.sub = g.map_sub_screens & (u8)~(SHOW_1 | SHOW_2 | SHOW_3);
    video_sums((at[2] & TAKE_AWAY) | TINTED);
    set_fixed_colour(at[1]);
    g.colour_end_count = (u8)((at[2] & 0x7F) + 1);
    g.screen_effects |= SCREEN_TINT_ENDS;
    return at + 3;
}

/*
 * @routine C1:D48D ObjectOrderLong
 * WHAT IT DOES: The orders 0xF8, three speeds, and 0xF9, a sound heard from where the object is, which has only two bytes behind
 * it. Those above do nothing.
 */
static const u8 *ObjectOrderLong(Actor *a, const u8 *at, bool *nobody_on_screen)
{
    enum { SOUND_BLADE = 0x08, SOUND_WHIP = 0x24 };         /* a flail does not crack */

    *nobody_on_screen = false;
    if (at[0] == 0xF8) {
        a->speed_y = speed_of_byte(at[1]);
        a->speed_x = way_forward(a, speed_of_byte(at[2]));
        a->rise = (s8)at[3];
    } else if (at[0] == 0xF9) {
        sound_send(0x02, at[1] == SOUND_WHIP && plus_second_look(a) ? SOUND_BLADE : at[1], at[2], ObjectSoundSide(a));
        return at + 3;
    }
    return at + 4;
}

/*
 * @routine C1:D5C0 ObjectOrderShort
 * @routine C1:D6DC ObjectOrderPair
 * WHAT IT DOES: One order, by how many bytes belong to it.
 */
const u8 *ObjectScriptOrder(Actor *a, const u8 *order, bool *nobody_on_screen)
{
    if (order[0] >= LONG_FIRST) {
        return ObjectOrderLong(a, order, nobody_on_screen);
    }
    if (order[0] >= MIDDLE_FIRST) {
        return ObjectOrderMiddle(a, order);
    }
    if (order[0] >= PAIR_FIRST) {
        ObjectDoPairOrder(a, order[0], order[1], nobody_on_screen);
        return order + 2;
    }
    ObjectDoShortOrder(a, order[0], nobody_on_screen);
    return order + 1;
}

/*
 * @routine C1:CB12 ObjectColoursOrder
 * WHAT IT DOES: Carries out one of these orders for the code of the big enemies, `number` being the byte behind it.
 */
void ObjectColoursOrder(Actor *a, u8 order, u8 number)
{
    bool nobody_on_screen = false;      /* a big enemy has no script that would ask */

    if (order < PAIR_FIRST) {
        ObjectDoShortOrder(a, order, &nobody_on_screen);
    } else {
        ObjectDoPairOrder(a, order, number, &nobody_on_screen);
    }
}
