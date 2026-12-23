/* object_animate.c: the turns of the objects of a map, shared out over the frames, and their animations step by step. */
#include "engine/object_animate.h"

#include "actor/actor.h"
#include "engine/object_appear.h"
#include "engine/object_life.h"
#include "engine/object_orders.h"
#include "engine/object_rest.h"
#include "engine/objects.h"
#include "engine/spells.h"
#include "engine/views.h"
#include "plus/plus.h"
#include "plus/strikes.h"

/* The first step of the animation an object has been given: three links for each, up, down and sideways, in the list for its deeds, or
   in the common one. Who stands in a barrel has the pictures of the one in which he creeps; the others do not fit it. */
static const u8 *start_animation(Actor *a)
{
    enum { COMMON_LIST = 0x80, WAYS = 3, WAY = 0x0F, CREEPS = 4 };
    const u16le *list = a->animation_list;
    u8 number = a->animation;

    if ((a->condition & AILMENT_BARREL) && (number & (u8)~COMMON_LIST) == 0) {
        number |= CREEPS;
    }

    a->steps_away = 0;
    a->pace = 0;
    a->has_hit = 0;
    if (a->deed != DEED_NONE) {
        a->slant = 0;
        const u8 *own = plus_strike_script(a);
        if (own != NULL) {
            a->script_start = own;
            return own;
        }
        if (!(number & COMMON_LIST)) {
            list = a->action_list;
        }
        number &= (u8)~COMMON_LIST;
    }
    a->script_start = data_at(SET_OBJECT_ANIMATIONS, list[number * WAYS + (a->facing & WAY)]);
    return a->script_start;
}

/* A step of an animation: how it is turned over with its time, then the number of the frame. */
static void show_step(Actor *a, const u8 *step)
{
    enum { TURNED_STEP = 0x20, TIME = 0x07, SHADOW = 4, SHADOW_SIZE = 3, TURNED = 0xC0 };
    u8 flags = a->facing & FACES_LEFT ? step[0] ^ TURNED_STEP : step[0];
    u8 time = flags & TIME;

    a->script_next = step + 2;
    a->new_frame++;
    a->flags = (u8)(flags << 1);
    if (time >= SHADOW) {                       /* no time, but the size of the shadow */
        a->shadow_size = time & SHADOW_SIZE;
        time = 0;
    }
    a->frame_time = time;
    a->frame = a->forced_time != 0 ? a->forced_frame : step[1];

    const FrameEntry *entry = &a->frame_list[a->frame];

    a->flips = entry->flips & TURNED;
    if (a->forced_time == 0 || plus(PLUS_FASTER_CHEST_OPENING)) {
        a->flips ^= a->flags & TURNED;
    }

    a->held_shift_x = 0;
    a->held_shift_y = 0;
    if (actor_is_hero(a) && a != &g.actors[BOY]) {
        u8 shift = a->shift_list[a->frame];

        a->held_shift_x = (s8)((shift & 0x0F) - (shift & 0x08) * 2);
        a->held_shift_y = (s8)((shift >> 4) - (shift >> 4 & 0x08) * 2);
    }
    ObjectMakeBodyFrame(a, entry->picture);
}

/*
 * @routine C0:F52D ObjectAnimateBody
 * WHAT IT DOES: Takes an object's animation one frame further, or starts the one it has been given.
 * HOW: Another facing or animation than the last time starts it anew. Otherwise the frame stays until its time has run out. The orders
 * before the next step are carried out; one of them may end this turn, and one lets a spell go, which may have a show of its own.
 */
Progress ObjectAnimateBody(Actor *a, bool nobody_on_screen)
{
    enum { BEGIN, SPELL_GOES };
    enum { FIRST_PERSON_KIND = 0x80, TIME_AT_ONCE = 3 };
    static KEEP Step step;

    if (step_at(&step) == SPELL_GOES) {
        if (MagicSpellLetGo(a) == WAITING) {
            return WAITING;
        }
        return step_end(&step);
    }

    u16 wanted = (u16)(a->animation << 8 | a->facing);
    const u8 *at;

    if (wanted == a->animated) {
        if (a->frame_time != 0) {
            if (plus(PLUS_FASTER_ENEMIES) && g.map_has_fights && a->kind < FIRST_PERSON_KIND)
                a->frame_time -= a->frame_time < TIME_AT_ONCE ? a->frame_time : TIME_AT_ONCE;
            else
                a->frame_time--;
            return DONE;
        }
        at = a->script_next;
    } else {
        a->animated = wanted;
        at = start_animation(a);
        nobody_on_screen = false;
    }

    while (*at & SCRIPT_ORDER) {
        switch (ObjectScriptCommand(a, &at, &nobody_on_screen)) {
        case SCRIPT_GOES_ON:
            break;
        case SCRIPT_RESTS:
            return DONE;
        case SCRIPT_WAITS:
            step_to(&step, SPELL_GOES);
            return WAITING;
        }
    }
    show_step(a, at);
    return DONE;
}

/* An object that is far off the screen looks whether another should have its record. True: one has it now. */
static bool gives_record_away(Actor *a)
{
    if ((a->state & ACTOR_OUT_OF_PLAY) || !a->asleep) {
        return false;
    }
    ObjectPlacesLookAhead(a);
    return !a->asleep;
}

/*
 * @routine C0:F4CB ObjectAnimate
 * @routine C0:FD1F ObjectAnimatePeaceful
 * WHAT IT DOES: Gives one object its turn to act, then animates it.
 * HOW: Nothing while a great spell holds everybody. A free record behind the heroes may get a new object instead. What has befallen the
 * object comes first; then one that is not led, busy, stunned or under an effect may choose a new deed.
 */
static Progress ObjectAnimate(Actor *a)
{
    enum { HELD_BY_SPELL = 0x40, SHOWN_BY_EFFECT = 0x80 };
    enum { BEGIN, BODY };
    static KEEP Step step;
    bool nobody_on_screen = false;

    if (step_at(&step) == BEGIN) {
        if (g.hold_marks & HELD_BY_SPELL) {
            return DONE;
        }
        ViewsTurnTo(a);
        if (a->state == ACTOR_FREE) {
            if (!actor_is_hero(a)) {
                ObjectPlacesLookAhead(a);
            }
            return DONE;
        }
        if (gives_record_away(a)) {
            return DONE;
        }
        ViewsTurnTo(a);                 /* the looking about has turned elsewhere */

        if (a->forced_time != 0) {
            a->forced_time--;
            a->animated = ANIMATE_ANEW;
        }
        nobody_on_screen = ObjectTurnRules(a);
        if (a->effect & SHOWN_BY_EFFECT) {
            return DONE;
        }
        if (a->player == 0 && a->deed == DEED_NONE && a->effect == EFFECT_NONE
            && a->stun == 0 && !a->order_done && a->walk_length == 0) {
            nobody_on_screen = ObjectChooseDeed(a, (ScriptCall){ .after_animation = false, .nobody_on_screen = nobody_on_screen });
        }
    }
    if (ObjectAnimateBody(a, nobody_on_screen) == WAITING) {
        step_to(&step, BODY);
        return WAITING;
    }
    return step_end(&step);
}

/*
 * @routine C0:F4AB ObjectAnimateParty
 * @routine C0:F1C7 ObjectMakeHeldFirst
 * WHAT IT DOES: Animates the bodies of the three heroes, then what the first one holds.
 */
Progress ObjectAnimateParty(void)
{
    static KEEP Step step;              /* at the hero whose turn it is; behind the last one, at what the first one holds */

    for (int i = step_at(&step); i < HEROES; i++) {
        step_to(&step, i);
        if (ObjectAnimate(&g.actors[i]) == WAITING) {
            return WAITING;
        }
    }
    step_to(&step, HEROES);
    if (ObjectMakeHeldFrame(&g.actors[BOY]) == WAITING) {
        return WAITING;
    }
    return step_end(&step);
}

/*
 * @routine C0:F1AE ObjectMakeHeldSecondThird
 * WHAT IT DOES: Makes what the second and third hero hold.
 */
Progress ObjectMakeHeldSecondThird(void)
{
    static KEEP Step step;              /* how many of the two are done */

    for (int i = step_at(&step); i < HEROES - 1; i++) {
        step_to(&step, i);
        if (ObjectMakeHeldFrame(&g.actors[GIRL + i]) == WAITING) {
            return WAITING;
        }
    }
    return step_end(&step);
}

/*
 * @routine C0:FD07 ObjectAnimateEnemy
 * WHAT IT DOES: Animates one enemy and makes the picture it holds.
 * HOW: Beside a boss it is the boss's own code that runs, for the whole fight; only an enemy that casts or is under a spell has its second
 * picture made instead.
 */
static Progress ObjectAnimateEnemy(Actor *a)
{
    enum { SHOWN_BY_EFFECT = 0x80 };
    enum { BEGIN, BOSS, BODY, HELD };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        step_to(&step, !g.boss_in_play ? BODY : a->effect & SHOWN_BY_EFFECT ? HELD : BOSS);
    }
    if (step_at(&step) == BOSS) {
        if (ActorRunFrame() == WAITING) {
            return WAITING;
        }
        return step_end(&step);
    }
    if (step_at(&step) == BODY) {
        if (ObjectAnimate(a) == WAITING) {
            return WAITING;
        }
        step_to(&step, HELD);
    }
    if (ObjectMakeHeldFrame(a) == WAITING) {
        return WAITING;
    }
    return step_end(&step);
}

/* The turn of a third of the objects behind the heroes: one enemy, or on a map without fights three objects, who hold nothing. */
static Progress animate_third(int third)
{
    enum { OBJECTS = 3 };
    static KEEP Step step;              /* how many of the three are done; 0 also for the enemy */

    if (g.map_has_fights) {
        return ObjectAnimateEnemy(&g.actors[HEROES + third]);
    }
    for (int i = step_at(&step); i < OBJECTS; i++) {
        step_to(&step, i);
        if (ObjectAnimate(&g.actors[HEROES + third * OBJECTS + i]) == WAITING) {
            return WAITING;
        }
    }
    return step_end(&step);
}

/*
 * @routine C0:FC8C ObjectAnimateFirstThird
 * WHAT IT DOES: Animates the first enemy, or on a map without fights the first three objects behind the heroes.
 */
Progress ObjectAnimateFirstThird(void)
{
    return animate_third(0);
}

/*
 * @routine C0:FCB5 ObjectAnimateSecondThird
 * WHAT IT DOES: Animates the second enemy, or on a map without fights the next three objects.
 */
Progress ObjectAnimateSecondThird(void)
{
    return animate_third(1);
}

/*
 * @routine C0:FCDE ObjectAnimateLastThird
 * WHAT IT DOES: Animates the third enemy, or on a map without fights the last three objects.
 */
Progress ObjectAnimateLastThird(void)
{
    return animate_third(2);
}
