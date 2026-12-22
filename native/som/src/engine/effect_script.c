/* effect_script.c: the scripts of casting pictures, of spells and items on their targets, and of shots on their way. */
#include "engine/effect_script.h"

#include "engine/events.h"
#include "engine/object_orders.h"
#include "engine/spells.h"

/* A step of a script: two bytes, the time and the turning, then the picture. */
enum { STEP_BYTES = 2, NO_PICTURE = 0xFF };

/*
 * @routine C1:82F9 EffectScriptOrder
 * @routine C1:82F6 EffectScriptOver
 * WHAT IT DOES: Carries out the orders before the script's next step, and hands back where that is; NULL when the script is
 * over.
 */
static const u8 *EffectScriptOrder(Actor *a)
{
    const u8 *at = a->effect_script;
    bool nobody_on_screen = false;      /* means nothing for an effect's script */

    while (*at >= SCRIPT_ORDER) {
        if (*at != SCRIPT_END) {
            at = ObjectScriptOrder(a, at, &nobody_on_screen);
            continue;
        }
        a->frame_time = 0;
        if (a->steps_away == 0)
            return NULL;
        a->steps_away = 0;
        at = a->steps_back;
    }
    return at;
}

/*
 * @routine C1:8276 EffectScriptFrame
 * WHAT IT DOES: Counts the current step's time down and takes the next step from the script. True when the script is over.
 * HOW: A spell on its target moves only for one step of its script: the speeds the orders have set become the effect's own,
 * and the actor stands still.
 */
static bool EffectScriptFrame(Actor *a)
{
    enum { TIME = 0x07, TIMES = 4 };    /* a time of 4 and more counts as 0 */

    if (a->frame_time != 0) {
        a->frame_time--;
        return false;
    }
    const u8 *step = EffectScriptOrder(a);

    if (step == NULL)
        return true;
    if (a->effect == EFFECT_ON_TARGET) {
        a->free_speed_x = a->speed_x;
        a->free_speed_y = a->speed_y;
        a->free_pause = a->pace;
        a->free_pause_left = a->pace_count;
        a->speed_x = 0;
        a->speed_y = 0;
        a->pace = 0;
        a->pace_count = 0;
    }
    a->effect_script = step + STEP_BYTES;
    a->flags = (u8)(step[0] << 1);
    a->frame_time = (step[0] & TIME) < TIMES ? step[0] & TIME : 0;
    if (step[1] == NO_PICTURE) {
        a->held_pieces = 0;
        return false;
    }
    a->new_frame = 1;
    a->frame = step[1];
    a->held_shift_x = 0;
    a->held_shift_y = 0;
    return false;
}

/*
 * @routine C1:81AF EffectScriptOnTarget
 * WHAT IT DOES: One frame of the picture of a spell or an item on its target; when its script is over what it sets going
 * begins and the target is given back to himself.
 * HOW: The script of a chain stands still while its pieces move. The item that leads out of a place sends the party through
 * the door that was kept, if there is one.
 */
static void EffectScriptOnTarget(Actor *target)
{
    enum { ITEM_LEADS_OUT = 6 };

    if (target->landed_kind == SPELL_CHAIN && target->held_motion != HELD_STILL)
        return;
    if (!EffectScriptFrame(target))
        return;

    u8 item = target->used_item;

    target->effect = EFFECT_NONE;
    target->new_frame = 0;
    target->held_pieces = 0;
    MagicTargetRestore(target);
    MagicWeaponBack(target);
    if (item == ITEM_LEADS_OUT) {
        if (g.door_kept != 0)
            EventStart(EVENT_DOORS | g.door_kept);
        g.leave_way = 0;
        g.arrive_facing = ARRIVE_AS_BEFORE;
    }
}

/*
 * @routine C1:824E EffectScriptShots
 * WHAT IT DOES: One frame of the pictures of a spell's shots on their way. A script that has ended starts over at once. A trail
 * moves here, with its script: each start sets a point anew, and each frame turns them on.
 */
static void EffectScriptShots(Actor *caster)
{
    while (EffectScriptFrame(caster)) {
        caster->effect_script = caster->effect_script_start;
        if (caster->shots[0].kind == SPELL_TRAIL)
            MagicTrailAim(caster);
    }
    if (caster->shots[0].kind == SPELL_TRAIL)
        MagicTrailTurn(caster);
}

/*
 * @routine C1:818F EffectScriptStep
 * @routine C1:8245 EffectScriptCasting
 * WHAT IT DOES: One frame of the script of the effect an object is under. When a hero's casting picture is over the spell
 * sets out.
 */
Progress EffectScriptStep(Actor *a)
{
    enum { KIND_OF_EFFECT = 0xE0 };
    enum { SCRIPT, SETS_OUT };
    static KEEP Step step;

    if (step_at(&step) == SCRIPT) {
        a->new_frame = 0;
        switch (a->effect & KIND_OF_EFFECT) {
        case EFFECT_CASTS:
            if (!EffectScriptFrame(a))
                return DONE;
            break;
        case EFFECT_ON_TARGET:
            EffectScriptOnTarget(a);
            return DONE;
        case EFFECT_SHOTS:
            EffectScriptShots(a);
            return DONE;
        default:
            return DONE;
        }
        step_to(&step, SETS_OUT);
    }
    if (MagicSpellRelease(a) == WAITING)
        return WAITING;
    return step_end(&step);
}
