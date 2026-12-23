/*
 * strike_damage.h: the strength of a blow and what stands against it.
 */
#ifndef SOM_STRIKE_DAMAGE_H
#define SOM_STRIKE_DAMAGE_H

#include "system/state.h"

/* A blow being worked out. */
typedef struct Blow {
    Actor *struck, *attacker;
    u16 strength;
    u16 defence;
    u8 hit_percent, evade_percent;
    u8 element_factor;                  /* what the elements make of it, in halves: 1, 2 or 4 */
    bool harms;                         /* something of it was left */
    u8 wall;                            /* what the wall around the one struck takes off */
} Blow;

void StatusAttackRoll(Blow *blow);              /* its strength; also in g.rules_strength, by which ailments last */
void StatusDefenceRoll(Blow *blow);
void StatusCriticalRoll(Blow *blow);            /* doubled by chance, or weaker while the weapon recharges */
void StatusWallAgainstBlow(Blow *blow);

/*
 * @routine C0:5437 StatusPercentOfFar
 * @routine C0:543B StatusPercentOf
 * WHAT IT DOES: Takes a percentage of a number, rounded down; of a result above 65535 the low 16 bits. The spells use it too.
 */
static inline u16 StatusPercentOf(u16 number, u8 percent)
{
    return (u16)((u32)number * percent / 100);
}

#endif
