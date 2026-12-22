/*
 * boss_fields.h: one numbering of what the data can set in a boss: COMMAND_SET_FIELD of an enemy's step (enemy_script.h)
 * and ANIMATION_SET_NUMBER (animation_commands.h). The converter makes these numbers of the places in the original's
 * record, and stops at a place that is not in the list. No animation of either version has that command.
 */
#ifndef SOM_ACTOR_BOSS_FIELDS_H
#define SOM_ACTOR_BOSS_FIELDS_H

#include "system/state.h"

typedef enum BossField {
#define BOSS_FIELD(name) BOSS_FIELD_##name,
#include "actor/boss_fields.inc"
#undef BOSS_FIELD
    BOSS_FIELDS
} BossField;

void ActorSetField(Actor *a, BossField field, u16 value);       /* enemy_commands.c */

#endif
