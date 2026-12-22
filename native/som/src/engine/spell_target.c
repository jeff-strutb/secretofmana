/* A spell on its target: how it lands, what is put aside meanwhile, and the end. */
#include "engine/spells.h"

#include "data/data.h"
#include "engine/effect_pictures.h"
#include "engine/object_animate.h"
#include "engine/object_rest.h"
#include "engine/objects.h"
#include "engine/spell_landing.h"
#include "engine/spell_levels.h"
#include "menu/mana_magic.h"

enum { HELD_BY_EVENT = 0x80 };          /* g.hold_marks: the whole party */

static bool is_hero(const Actor *a)
{
    return actor_number(a) < HEROES;
}

/*
 * @routine C1:81F2 MagicTargetRestore
 * WHAT IT DOES: The picture of a spell or an item on its target is over: what a spell sets going at its end begins, and the
 * target goes on where he was.
 *
 * Whether it was an item is told by where the picture is, as in the original: so a spell whose picture has come to rest 1 dot
 * (or 1 and a multiple of 256) to the right of its target counts as an item, and an item whose picture has moved as a spell.
 */
void MagicTargetRestore(Actor *target)
{
    const Kept *kept = &target->kept;

    if ((u8)target->free_x != ITEM_FREE_X) {
#if JP
        StatusSpellStrikes(target, target->spell_caster);
#else
        StatusSpellLand(target, target->spell_caster);
#endif
    }
    ObjectColoursRest(target);
    target->deed = kept->deed;
    target->steps_away = kept->steps_away;
    target->part_cycle = kept->part_cycle;
    target->speed_x = kept->speed_x;
    target->speed_y = kept->speed_y;
    target->rise = kept->rise;
    target->target = kept->target;
    target->steps_back = kept->script_back;
}

/* Whether an event has this one in hand: the led hero, or the one it belongs to. */
static bool in_hand_of_event(const Actor *a)
{
    return g.event_state != EVENT_NONE && a == (is_hero(a) ? g.led_hero : g.event_object);
}

/*
 * @routine C1:87C2 MagicTargetBegin
 * WHAT IT DOES: Starts the picture of the spell that has landed on an actor, and puts aside what he was at. Nothing begins
 * while the party is held, nor for the one an event has in hand; the spell is forgotten then.
 */
void MagicTargetBegin(Actor *target)
{
    enum { ABOVE = 64 };
    int spell = target->spell_number;
    int level = target->spell_power;

    target->used_item = 0;
    target->spell_waits = false;
    if ((g.hold_marks & HELD_BY_EVENT) || in_hand_of_event(target))
        return;

    target->landed_kind = target->spell_kind;
    EffectPictureOpen(target, EffectSpellPicture(spell, level, target->spell_on_several));
    EffectKeepAndStop(target);

    const SpellLook *look = EffectSpellLook(spell, level, target->spell_on_several);

    target->effect_colours = look->colours;
    target->effect_script = data_at(SET_SPELL_SCRIPTS, look->target_script);
    target->held_list = (const u16le *)data_at(SET_SPELL_FRAMES, look->frames);
    if (target->landed_kind == SPELL_FROM_ABOVE) {
        target->landed_kind = SPELL_LANDS_AT_ONCE;
        target->shots[0].kind = SPELL_LANDS_AT_ONCE;    /* one byte with it in the original: a caster who is his own first
                                                           target sends the spell to the others as this kind */
        target->free_y = -ABOVE;
    }
    EffectColoursOfEffect(target);
}

/*
 * @routine C1:8D12 MagicSpellLand
 * @routine C1:8D09 MagicSpellLandNext
 * WHAT IT DOES: A spell reaches one of its targets. Its picture begins at once unless he is busy with something else than a
 * number or the picture of another spell, which ends early; else it waits for him.
 */
Actor *MagicSpellLand(Actor *caster, Actor *target)
{
    if ((!g.map_has_fights && !is_hero(target)) || !actor_in_play(target))
        return NULL;

    Actor *thrown_at = MagicSpellReach(caster, target);

    if (thrown_at != NULL)
        return thrown_at;

    target->spell_waits = true;
    target->spell_number = caster->spell;
    target->spell_kind = caster->shots[0].kind;
    target->spell_power = caster->cast_power;
    target->spell_on_several = caster->cast_on_several;

    bool busy = target->effect != EFFECT_NONE && target->effect != EFFECT_NUMBER && target->effect != EFFECT_ON_TARGET;

    if (target->effect == EFFECT_ON_TARGET)
        MagicTargetRestore(target);
    target->spell_caster = caster;
    if (!busy)
        MagicTargetBegin(target);
    return NULL;
}

/*
 * @routine C1:8D80 MagicShotsMove
 * WHAT IT DOES: One frame of a spell's shots. When the last has landed, a spell that waits for the caster himself begins, or
 * else he is given back to himself.
 */
void MagicShotsMove(Actor *caster)
{
    if (caster->shots[0].kind != 0 || caster->shots[1].kind != 0 || caster->shots[2].kind != 0) {
        MagicShotsFly(caster);
        return;
    }
    caster->part_cycle.flags = 0;
    if (caster->spell_waits) {
        MagicTargetBegin(caster);
        return;
    }
    caster->effect = EFFECT_NONE;
    if (is_hero(caster) || g.map_has_fights)
        MagicWeaponBack(caster);
}

/*
 * @routine C1:8DAB MagicWeaponBack
 * @routine C1:8DBF MagicWeaponBackMark
 * WHAT IT DOES: After an effect puts the picture and the colours of the held weapon back. A great enemy is only marked: his own
 * code looks after him.
 */
void MagicWeaponBack(Actor *a)
{
    enum { SPELL_IS_OVER = 2 };

    if (!is_hero(a) && g.boss_in_play)
        a->effect_done = SPELL_IS_OVER;
    else
        ObjectLoadLook(a);
}
