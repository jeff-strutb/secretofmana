/* A spell or an item that comes over an actor: what he was at is put aside, and comes back when it is over. */
#include "engine/spells.h"

#include "data/data.h"
#include "engine/objects.h"

/* For both kinds of picture: the actor stops where he is, busy with it. */
void EffectKeepAndStop(Actor *target)
{
    target->effect = EFFECT_ON_TARGET;
    target->kept = (Kept){
        .deed = target->deed, .steps_away = target->steps_away,
        .rise = target->rise, .speed_x = target->speed_x, .speed_y = target->speed_y,
        .target = target->target, .script_back = target->steps_back, .part_cycle = target->part_cycle
    };
    target->deed = DEED_POSE;
    target->held_motion = HELD_STILL;
    target->steps_away = 0;
    target->frame_time = 0;
    target->new_frame = 0;
    target->held_shift_x = target->held_shift_y = 0;
    target->held_pieces = 0;
    target->part_cycle.flags = target->part_cycle.first = 0;
    target->speed_x = target->speed_y = 0;
    target->rise = 0;
    target->free_x = target->free_y = 0;
    target->free_speed_x = target->free_speed_y = 0;
    target->free_pause = target->free_pause_left = 0;
}

/*
 * @routine C2:B49C EffectBeginOnTarget
 * WHAT IT DOES: Begins the picture of an item that is used on an actor.
 *
 * It begins one dot to the right of him: this is by which MagicTargetRestore knows an item from a spell.
 */
void EffectBeginOnTarget(Actor *target, int item)
{
    const ItemEffect *effect = &data.item_effects[item];

    EffectKeepAndStop(target);
    target->effect_colours = effect->colours;
    target->effect_script = data_at(SET_SPELL_SCRIPTS, effect->script);
    target->held_list = (const u16le *)data_at(SET_SPELL_FRAMES, effect->frames);
    target->free_x = ITEM_FREE_X;
}
