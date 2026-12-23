/* spell_cast.c: a spell is cast: gathering power, letting it go, and what then flies or lands. */
#include "engine/spells.h"

#include "data/data.h"
#include "engine/effect_pictures.h"
#include "engine/object_draw.h"
#include "engine/objects.h"
#include "plus/plus.h"
#include "plus/spells.h"
#include "sprite/effects.h"

enum { PARTY_HELD = 0x80, OTHERS_HELD = 0x40 };         /* g.hold_marks: by an event; everybody, by a great spell */

static bool is_hero(const Actor *a)
{
    return actor_number(a) < HEROES;
}

/*
 * @routine C1:8898 MagicPlaceBeforeCaster
 * WHAT IT DOES: Puts the effect 24 dots before a caster, whichever way he faces.
 */
static void MagicPlaceBeforeCaster(Actor *caster)
{
    enum { BEFORE = 24 };

    caster->free_x = 0;
    caster->free_y = 0;
    if (caster->facing == FACING_UP)
        caster->free_y = -BEFORE;
    else if (caster->facing == FACING_DOWN)
        caster->free_y = BEFORE;
    else
        caster->free_x = caster->facing & FACES_LEFT ? -BEFORE : BEFORE;
}

/*
 * @routine C1:88C7 MagicSpellGather
 * WHAT IT DOES: An actor starts to gather power for its spell. A hero stops and gets the picture for it; an enemy only has the
 * place of its effect set.
 */
void MagicSpellGather(Actor *caster)
{
    enum { ROW_FIRST_TWO = 0xCE, ROW_THIRD = 0xCF, ANIMATION_GATHERS = 0x94 };

    if ((g.hold_marks & PARTY_HELD) || (g.event_state != EVENT_NONE && caster == g.led_hero) || !actor_in_play(caster)
        || caster->effect != EFFECT_NONE)
        return;

    caster->cast_on_several = ((caster->spell_targets[1] | caster->spell_targets[2]) & 7) != 0;
    caster->cast_power = caster->spell_level & 0x0F;
    caster->spell_waits = false;
    if (!is_hero(caster)) {
        MagicPlaceBeforeCaster(caster);
        caster->effect = EFFECT_GATHERS;
        return;
    }
    caster->effect_colours = caster == &g.actors[SPRITE_CHILD] ? ROW_THIRD : ROW_FIRST_TWO;
    caster->deed = DEED_POSE;
    caster->animated = ANIMATE_ANEW;
    caster->animation = ANIMATION_GATHERS;
    caster->speed_x = 0;
    caster->speed_y = 0;
    caster->rise = 0;
    caster->effect = EFFECT_GATHERS;
    EffectPictureGather(caster);
}

/*
 * @routine C1:8707 MagicSpellLetGo
 * WHAT IT DOES: The gathering of power is over and the spell is let go: an enemy's sets out at once, a hero first has the
 * casting picture before him. While the party is held it is dropped.
 */
Progress MagicSpellLetGo(Actor *caster)
{
    enum { LETS_GO, SETS_OUT };
    static KEEP Step step;

    if (step_at(&step) == LETS_GO) {
        caster->frame_time = 0;
        caster->held_shift_x = 0;
        caster->held_shift_y = 0;
        caster->held_pieces = 0;
        if (g.hold_marks & PARTY_HELD) {
            caster->effect = EFFECT_NONE;
            return DONE;
        }
        if (is_hero(caster)) {
            const CastingLook *look = &data.casting_looks[caster->spell_spirit & 7];

            MagicPlaceBeforeCaster(caster);
            caster->effect = EFFECT_CASTS;
            caster->effect_script = data_at(SET_SPELL_SCRIPTS, data.spells[caster->spell].cast_script);
            caster->held_list = (const u16le *)data_at(SET_CASTING_FRAMES, look->frames);
            caster->effect_colours = look->colours[caster == &g.actors[SPRITE_CHILD]];
            EffectPictureCast(caster, look->picture);
            return DONE;
        }
        step_to(&step, SETS_OUT);
    }
    if (MagicSpellRelease(caster) == WAITING)
        return WAITING;
    return step_end(&step);
}

/* Whom one of the three numbers of a->spell_targets stands for. */
static Actor *aimed_at(u8 number)
{
    return (number & 7) != 0 ? &g.actors[(number & 7) - 1] : NULL;
}

/* The three shots head away to three sides of the caster, the first one up, or down when he faces down. */
static void set_headings(Actor *caster)
{
    enum { RIGHT = 0x00, DOWN = 0x40, LEFT = 0x80, UP = 0xC0 };
    Shot *shots = caster->shots;

    shots[0].heading = caster->facing == FACING_DOWN ? DOWN : UP;
    if (caster->facing & FACES_LEFT) {
        shots[1].heading = DOWN;
        shots[2].heading = LEFT;
    } else {
        shots[1].heading = RIGHT;
        shots[2].heading = caster->facing == FACING_UP || caster->facing == FACING_DOWN ? LEFT : DOWN;
    }
}

/*
 * @routine C1:8B82 MagicShotsPrepare
 * WHAT IT DOES: Prepares the up to three shots of a spell. False when this kind of spell has no flight.
 * HOW: They start about the place before the caster. When the second or the third target is missing it is the first one
 * again, so that three shots always fly; of a spell without a flight a target that comes twice is dropped. At level 8 all
 * others stop.
 */
static bool MagicShotsPrepare(Actor *caster)
{
    enum { TOP_SPEED = 0x70 };
    static const u8 waits[SPELL_SHOTS] = { 5, 15, 25 };
    Shot *shots = caster->shots;

    shots[0].x = caster->free_x;
    shots[0].y = caster->free_y - 8;
    shots[1].x = caster->free_x + 8;
    shots[1].y = caster->free_y + 5;
    shots[2].x = caster->free_x - 8;
    shots[2].y = caster->free_y + 8;
    shots[0].rest_x = 0;                /* the other two begin with what their last flight has left */
    shots[0].rest_y = 0;

    u8 kind = EffectSpellLook(caster->spell, caster->cast_power, caster->cast_on_several)->flight_kind;

    if (caster->cast_power == SPELL_LEVEL_MOST && (!plus(PLUS_TURBO_MODE) || plus(PLUS_SPELLS_PAUSE_GAMEPLAY)))
        g.hold_marks |= OTHERS_HELD;
    for (int i = 1; i < SPELL_SHOTS; i++) {
        if (caster->spell_targets[i] == 0)
            caster->spell_targets[i] = caster->spell_targets[0];
    }
    for (int i = 0; i < SPELL_SHOTS; i++) {
        shots[i].kind = kind;
        shots[i].target = aimed_at(caster->spell_targets[i]);
    }

    if (kind == SPELL_TRAIL) {
        MagicTrailPrepare(caster);
        return true;
    }
    if (kind == SPELL_LANDS_AT_ONCE || kind > SPELL_TRAIL) {
        for (int i = 1; i < SPELL_SHOTS; i++) {
            if (caster->spell_targets[i] == caster->spell_targets[0])
                shots[i].target = NULL;
        }
        return false;
    }
    for (int i = 0; i < SPELL_SHOTS; i++) {
        shots[i].wait = waits[i];
        shots[i].top_speed = TOP_SPEED;
        shots[i].speed = 0;
    }
    set_headings(caster);
    return true;
}

/* A spell reaches a target; one that is thrown back goes on to whom it is thrown at. */
static void land_on(Actor *caster, Actor *target)
{
    Actor *thrown_at = MagicSpellLand(caster, target);

    if (thrown_at != NULL)
        MagicSpellLand(caster, thrown_at);
}

/*
 * @routine C1:8C96 MagicSpellWithoutFlight
 * WHAT IT DOES: A spell without a flight, and whose show is over, reaches its targets at once. If the caster is among them his
 * part starts here; else a hero gets his weapon back.
 */
static void MagicSpellWithoutFlight(Actor *caster)
{
    caster->effect = EFFECT_NONE;
    if (caster->shots[0].target != NULL)
        land_on(caster, caster->shots[0].target);
    if (caster->shots[1].target != NULL) {
        land_on(caster, caster->shots[1].target);
        if (caster->shots[2].target != NULL)            /* a third one is only looked at behind a second */
            land_on(caster, caster->shots[2].target);
    }

    if (caster->spell_waits) {
        MagicTargetBegin(caster);
    } else if (is_hero(caster) && caster->effect == EFFECT_NONE) {
        caster->part_cycle.flags = 0;
        MagicWeaponBack(caster);
    }
}

/*
 * @routine C1:8775 MagicSpellRelease
 * WHAT IT DOES: Sends a spell from its caster to its targets: as shots on their way, or straight away, some of these after a
 * show of their own.
 */
Progress MagicSpellRelease(Actor *caster)
{
    enum { SETS_OUT, SHOW };
    static KEEP Step step;

    if (step_at(&step) == SETS_OUT) {
        caster->frame_time = 0;
        caster->held_pieces = 0;
        if (is_hero(caster))
            plus_spell_wait_begin(caster);
        if (MagicShotsPrepare(caster)) {
            const SpellLook *look = EffectSpellLook(caster->spell, caster->cast_power, caster->cast_on_several);

            EffectPictureOpen(caster, EffectSpellPicture(caster->spell, caster->cast_power, caster->cast_on_several));
            caster->effect_colours = look->colours;
            caster->effect = EFFECT_SHOTS;
            caster->held_list = (const u16le *)data_at(SET_SPELL_FRAMES, look->frames);
            caster->effect_script = data_at(SET_SPELL_SCRIPTS, look->flight_script);
            caster->effect_script_start = caster->effect_script;
            EffectColoursOfEffect(caster);
            return DONE;
        }
        if (caster->shots[0].kind < SPELL_FIRST_SHOW) {
            MagicSpellWithoutFlight(caster);
            return DONE;
        }
        ObjectDrawForMenu();
        step_to(&step, SHOW);
    }
    if (EffectRun(caster) == WAITING)
        return WAITING;
    SpriteTableClear();
    MagicSpellWithoutFlight(caster);
    return step_end(&step);
}
