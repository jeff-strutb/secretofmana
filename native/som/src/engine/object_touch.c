/* object_touch.c: the heroes and what they meet: distances, touches that start an event, standing in the way, pushing, and blows. */
#include "actor/actor.h"
#include "engine/events.h"
#include "engine/object_life.h"
#include "engine/objects.h"
#include "engine/weapon_touch.h"
#include "plus/plus.h"

/* Gaps between two bodies, in dots. */
enum { GAP_MOST = 128, GAP_NEAR = 24, GAP_BESIDE = 8, GAP_TOUCH = 3 };
enum { BODIES_DOWN = 8, BODIES_ACROSS = 10, BODIES_PER_SIZE = 4 };

/* The event this frame will start. The first that is asked for wins. */
static KEEP struct {
    bool wanted;
    int number;
    Actor *hero;
    Actor *object;                      /* NULL: it belongs to a field of the map */
} next_event;
KEPT_LINK(next_event.hero);
KEPT_LINK(next_event.object);

/* Of who strikes whom: a bit for each of three opponents, twice, for the two halves of a->has_hit. */
enum { HIT_BODY = 0x0F, HIT_WEAPON_OR_GUARD = 0xF0, FIRST_OPPONENT = 0x11 };

/* A hero and an object that are being compared. */
typedef struct Meeting {
    Actor *hero, *other;
    u8 apart_x, apart_y;                /* low bytes of the distances of their middles */
    HeroGap gap;
    bool can_be_pushed;
    u8 hero_mark, other_mark;           /* their bits in the has_hit of the other */
} Meeting;

/* ---- marks ---- */

/*
 * @routine C1:D12C ObjectMarkTouch
 * WHAT IT DOES: Marks in an object's record that a hero is near it or touches it, and tells whether that is new. A mark that stands keeps
 * the object's event from starting again.
 */
static bool ObjectMarkTouch(const Actor *hero, Actor *other, bool touches)
{
    u8 bit = touches ? hero_bit(hero) << NEAR_TO_TOUCH : hero_bit(hero);

    if (other->near_marks & bit) {
        return false;
    }
    other->near_marks |= bit;
    return true;
}

/*
 * @routine C1:D107 ObjectMarkTouchFacing
 * WHAT IT DOES: Marks that a hero touches an object, if he looks at it. True when he does and the mark is new.
 */
static bool ObjectMarkTouchFacing(const Actor *hero, Actor *other, const HeroGap *gap)
{
    bool looks;

    switch (hero->facing) {
    case FACING_UP:
        looks = !gap->hero_above;
        break;
    case FACING_DOWN:
        looks = gap->hero_above;
        break;
    case FACING_RIGHT:
        looks = gap->hero_left;
        break;
    default:
        looks = !gap->hero_left;
        break;
    }
    return looks && ObjectMarkTouch(hero, other, true);
}

static void forget_touch(const Actor *hero, Actor *other)
{
    other->near_marks &= (u8)~(hero_bit(hero) << NEAR_TO_TOUCH);
}

static void forget_near_and_touch(const Actor *hero, Actor *other)
{
    forget_touch(hero, other);
    other->near_marks &= (u8)~hero_bit(hero);
}

/* The object's event is the one to start, unless this frame already has one. */
static void want_event(Actor *hero, Actor *other)
{
    if (next_event.wanted || other->event == 0) {
        return;
    }
    next_event.wanted = true;
    next_event.number = other->event;
    next_event.hero = hero;
    next_event.object = other;
}

/* ---- blows ---- */

static bool has_box(Box box)
{
    return box.w != 0 || box.h != 0;
}

/* Whether the striker's weapon, on the one side or on the other, meets a box. */
static bool weapon_meets(const Meeting *m, Box weapon, Box box, bool hero_strikes)
{
    return has_box(box) && !ObjectBoxesApart(box, weapon, m->apart_x, m->apart_y, m->gap.hero_left == hero_strikes,
                                             m->gap.hero_above == hero_strikes);
}

/* "New Game +": a hero whom nothing strikes: he has just been struck, is healed, or strikes his charged blow. */
bool ObjectRecovers(const Actor *a)
{
    return actor_is_hero(a) && (a->deed & (DEED_POSE | DEED_STRIKES_CHARGED)) && !(a->condition & AILMENT_ASLEEP);
}

/*
 * @routine C1:D14A ObjectStrike
 * WHAT IT DOES: Finds out whether a hero's weapon hits an enemy or the enemy's hits him, and whether it meets the other's weapon or second
 * box, which only sounds. Each blow counts once: the striker's has_hit marks it.
 */
static void ObjectStrike(const Meeting *m)
{
    enum { SOUND_WEAPONS = 0x80, SOUND_SECOND_BOX = 0x81 };
    Actor *hero = m->hero, *enemy = m->other;
    u8 enemy_body = m->other_mark & HIT_BODY, enemy_guard = m->other_mark & HIT_WEAPON_OR_GUARD;
    u8 hero_body = m->hero_mark & HIT_BODY, hero_guard = m->hero_mark & HIT_WEAPON_OR_GUARD;

    if (has_box(hero->strike_box)) {
        if (!(hero->has_hit & enemy_guard) && weapon_meets(m, hero->strike_box, enemy->strike_box, true)) {
            ObjectAskSound(hero, SOUND_WEAPONS);
            hero->has_hit |= enemy_guard;
        }
        if (!(hero->has_hit & enemy_body) && weapon_meets(m, hero->strike_box, enemy->body_box, true)) {
            enemy->hit_by |= hero_bit(hero);
            hero->has_hit |= enemy_body;
        }
        if (!(hero->has_hit & enemy_guard) && weapon_meets(m, hero->strike_box, enemy->guard_box, true)) {
            ObjectAskSound(hero, SOUND_SECOND_BOX);
            hero->has_hit |= enemy_guard;
        }
    }
    if (has_box(enemy->strike_box) && !(plus(PLUS_NO_DAMAGE_WHILE_RECOVERING) && ObjectRecovers(hero))) {
        if (!(enemy->has_hit & hero_body) && weapon_meets(m, enemy->strike_box, hero->body_box, false)) {
            hero->hit_by |= (u8)(1 << (actor_number(enemy) - HEROES));
            enemy->has_hit |= hero_body;
        }
        if (!(enemy->has_hit & hero_guard) && weapon_meets(m, enemy->strike_box, hero->guard_box, false)) {
            ObjectAskSound(hero, SOUND_SECOND_BOX);
            enemy->has_hit |= hero_guard;
        }
    }
}

/* ---- standing in the way and pushing ---- */

/* Whether one walks towards the other; `other_ahead`: the other is on the side of the greater numbers. */
static bool goes_toward(s8 speed, bool other_ahead)
{
    return speed != 0 && (speed > 0) == other_ahead;
}

static s8 pushing_pace(s8 speed)
{
    return speed < 0 ? -1 : 1;
}

/* A hero who walks into the object is stopped; if it can be pushed, it is set moving his way as well. */
static void stop_hero(const Meeting *m)
{
    Actor *hero = m->hero, *other = m->other;

    if (goes_toward(hero->speed_x, m->gap.hero_left)) {
        hero->met_flags |= m->can_be_pushed ? MET_PUSHABLE | MET_ACROSS : MET_ACROSS;
        if (m->can_be_pushed) {
            other->pushed_x = pushing_pace(hero->speed_x);
            other->met_flags |= PUSHED_ACROSS;
        }
    }
    if (goes_toward(hero->speed_y, m->gap.hero_above)) {
        hero->met_flags |= m->can_be_pushed ? MET_PUSHABLE | MET_DOWN : MET_DOWN;
        if (m->can_be_pushed) {
            other->pushed_y = pushing_pace(hero->speed_y);
            other->met_flags |= PUSHED_DOWN;
        }
    }
}

/* An object that walks into the hero is stopped. */
static void stop_other_across(const Meeting *m)
{
    if (goes_toward(m->other->speed_x, !m->gap.hero_left)) {
        m->other->met_flags |= MET_ACROSS;
    }
}

static void stop_other_down(const Meeting *m)
{
    if (goes_toward(m->other->speed_y, !m->gap.hero_above)) {
        m->other->met_flags |= MET_DOWN;
    }
}

static void stop_both(const Meeting *m)
{
    stop_hero(m);
    stop_other_across(m);
    stop_other_down(m);
}

/* A hero against an object that can be pushed: both go on at the pushing pace. If he does not walk into it, it is only stopped where it
   walks into him. */
static void push(const Meeting *m)
{
    Actor *hero = m->hero, *other = m->other;

    if (goes_toward(hero->speed_x, m->gap.hero_left)) {
        hero->pushed_x = pushing_pace(hero->speed_x);
        other->pushed_x = hero->pushed_x;
        hero->met_flags |= MET_PUSHABLE | PUSHED_ACROSS;
        other->met_flags |= PUSHED_ACROSS;
    } else {
        stop_other_across(m);
    }
    if (goes_toward(hero->speed_y, m->gap.hero_above)) {
        hero->pushed_y = pushing_pace(hero->speed_y);
        other->pushed_y = hero->pushed_y;
        hero->met_flags |= MET_PUSHABLE | PUSHED_DOWN;
        other->met_flags |= PUSHED_DOWN;
    } else {
        stop_other_down(m);
    }
    other->pusher = hero;
}

/* Two bodies that touch without an event. */
static void bodies_meet(Meeting *m)
{
    enum { PASSES_OVER = 24 };

    if (!m->other->has_shadow || m->hero->lift >= PASSES_OVER || m->other->lift >= PASSES_OVER) {
        return;
    }
    /* not the one whose event ran last, nor one that an effect holds where it is */
    if (m->other == g.event_object || (m->other->effect & EFFECT_CASTS)) {
        m->can_be_pushed = false;
    }
    if (m->gap.across == 0 && m->gap.down == 0) {
        stop_both(m);
    } else if (m->can_be_pushed) {
        push(m);
    }
}

/* ---- comparing ---- */

/* How far two are apart in one direction, less the room their bodies take, 128 at most. The shorter way round the map counts. */
static u8 gap_between(s16 hero, s16 other, u16 map_size, int bodies, bool *hero_before, u8 *apart_low)
{
    u16 apart = (u16)(hero - other);

    *hero_before = false;
    if (apart & 0x8000) {
        apart = (u16)-apart;
        *hero_before = true;
    }
    if (apart >= map_size / 2) {
        apart = (u16)(map_size - apart);
        *hero_before = !*hero_before;
    }
    *apart_low = (u8)apart;
    if (apart < bodies) {
        return 0;
    }
    return apart - bodies < GAP_MOST ? (u8)(apart - bodies) : GAP_MOST;
}

/*
 * @routine C1:CE72 ObjectMeet
 * WHAT IT DOES: Compares a hero with another object: how far apart they are, whether one strikes the other, whether an event starts, and
 * whether they stop or push each other. The gaps are kept in the object's record for each hero, for its own decisions. An event comes
 * from being near, from a touch, or from a touch face to face, and only once until the hero has gone away.
 *
 * An error of the original left out: when an event is already wanted in the same frame, some who walk into each other made it run
 * into bytes that are no instructions.
 */
static void ObjectMeet(Meeting *m, int bodies_across)
{
    Actor *hero = m->hero, *other = m->other;

    m->gap.across = gap_between(hero->x, other->x, g.map_wrap_width, bodies_across, &m->gap.hero_left, &m->apart_x);
    m->gap.down = gap_between(hero->y, other->y, g.map_wrap_height, BODIES_DOWN, &m->gap.hero_above, &m->apart_y);
    other->gaps[actor_number(hero)] = m->gap;

    if (m->gap.across == GAP_MOST || m->gap.down == GAP_MOST) {
        forget_near_and_touch(hero, other);
        return;
    }
    if (g.map_has_fights) {
        ObjectStrike(m);
    }
    if (m->gap.across >= GAP_NEAR || m->gap.down >= GAP_NEAR) {
        forget_near_and_touch(hero, other);
        return;
    }

    if (other->event_by == EVENT_BY_NEAR && hero->player != 0 && ObjectMarkTouch(hero, other, false)) {
        want_event(hero, other);
        return;
    }
    if (m->gap.across >= GAP_BESIDE || m->gap.down >= GAP_BESIDE) {
        forget_touch(hero, other);
        return;
    }

    /* the way he faces they have to touch; to the side they have to overlap */
    bool faces_down_or_up = hero->facing < FACING_RIGHT;
    u8 beside = faces_down_or_up ? m->gap.across : m->gap.down;
    u8 ahead = faces_down_or_up ? m->gap.down : m->gap.across;

    if (beside != 0 || ahead >= GAP_TOUCH) {
        return;
    }

    m->can_be_pushed = other->can_be_pushed;
    if (other->event_by == EVENT_BY_TOUCH) {
        if (hero->player != 0 && ObjectMarkTouch(hero, other, true)) {
            want_event(hero, other);
            return;
        }
    } else if (other->event_by == EVENT_BY_FACING) {
        if (other->facing != facing_opposite(hero->facing)) {
            stop_both(m);
            return;
        }
        if (hero->player != 0 && ObjectMarkTouchFacing(hero, other, &m->gap)) {
            want_event(hero, other);
            return;
        }
    }
    bodies_meet(m);
}

/*
 * @routine C1:CDCD ObjectMeetHero
 * @routine C1:CE59 ObjectMeetPeaceful
 * @routine C1:CE62 ObjectMeetEnemy
 * WHAT IT DOES: Compares one hero with the objects he can meet. Where there is no fighting, only a hero led by a player is compared, with
 * all the others. Where there is, his weapon is first tried on the ground, then the three enemies are gone through; how much room an
 * enemy takes goes by its size.
 *
 * On a map with fights hero_mark moves on to the next hero's bit, but by a slip not for a hero who is left out: the one behind him then
 * has his bit in the enemies' marks of whom they have hit.
 */
static void ObjectMeetHero(Actor *hero, u8 *hero_mark)
{
    if (!actor_in_play(hero) || (hero->look_flags & OBJECT_HIDDEN) || (hero->condition & AILMENT_DEAD)) {
        return;
    }

    if (!g.map_has_fights) {
        if (hero->player == 0) {
            return;
        }
        for (int i = HEROES; i < ACTORS; i++) {
            Meeting m = { .hero = hero, .other = &g.actors[i] };

            if (actor_in_play(m.other) && actors_on_one_level(hero, m.other)) {
                ObjectMeet(&m, BODIES_ACROSS);
            }
        }
        return;
    }

    if (g.changed_field_layer == 0 && hero->strike_box.w != 0) {
        int number = MapStrikeField(hero);

        if (number != NO_FIELD_EVENT && !next_event.wanted) {
            next_event.wanted = true;
            next_event.number = number;
            next_event.hero = hero;
            next_event.object = NULL;
        }
    }
    for (int i = 0; i < ENEMIES; i++) {
        Meeting m = {
            .hero = hero, .other = &g.actors[HEROES + i], .hero_mark = *hero_mark, .other_mark = (u8)(FIRST_OPPONENT << i)
        };

        if (actor_in_play(m.other) && actors_on_one_level(hero, m.other)) {
            ObjectMeet(&m, BODIES_ACROSS + m.other->shadow_size * BODIES_PER_SIZE);
        }
    }
    *hero_mark <<= 1;
}

/*
 * @routine C1:CD4E ObjectMeetAll
 * WHAT IT DOES: Compares the three heroes with all other objects, once a frame, and starts the event of one that was met. The hero becomes
 * the led one, and the object is turned to face him and stopped. With a boss in play the boss code only keeps them from walking
 * through it.
 */
void ObjectMeetAll(void)
{
    if ((g.leave_state & (LEAVING_FOR_FLIGHT | LEAVING_MAP)) || (g.hold_marks & 0x80)) {
        return;
    }
    if (g.boss_in_play) {
        ActorBarHeroes();
        return;
    }
    if (g.event_flags[1] & 1) {
        return;
    }

    u8 hero_mark = FIRST_OPPONENT;

    next_event.wanted = false;
    for (int i = 0; i < HEROES; i++) {
        ObjectMeetHero(&g.actors[i], &hero_mark);
    }
    if (g.event_state != EVENT_NONE || !next_event.wanted) {
        return;
    }
    g.led_hero = next_event.hero;
    g.event_object = next_event.object;
    if (next_event.object != NULL) {
        next_event.object->facing = facing_opposite(next_event.hero->facing);
        next_event.object->speed_x = 0;
        next_event.object->speed_y = 0;
        next_event.object->rise = 0;
    }
    EventStart((u16)next_event.number);
}
