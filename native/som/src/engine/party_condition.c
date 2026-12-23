/* party_condition.c: the three heroes: what state they are in, and putting them at rest. */
#include "engine/party.h"

#include "engine/object_animate.h"
#include "engine/objects.h"

/*
 * @routine C2:AFE3 PartyChangeBack
 * WHAT IT DOES: Takes the barrel off a hero in play and loads his look again; not while something worse ails him. While he is
 * under an effect the look is left to that. What he was doing is broken off, unless he strikes.
 */
void PartyChangeBack(Actor *hero)
{
    enum { WORSE = AILMENT_DEAD | AILMENT_ON_FIRE | AILMENT_BALLOON };

    if (!actor_in_play(hero) || (hero->condition & WORSE) || !(hero->condition & AILMENT_BARREL))
        return;
    hero->condition &= ~AILMENT_BARREL;
    if (hero->effect != EFFECT_NONE)
        return;
    if (hero->deed != DEED_NONE && hero->deed != DEED_STRIKES) {
        hero->deed = DEED_NONE;
        hero->animation = 0;
    }
    hero->animated = ANIMATE_ANEW;
    ObjectLoadLook(hero);
}

/*
 * @routine C2:AFD0 PartyChangeBackAll
 * WHAT IT DOES: Gives back their own looks to all three heroes, where one is due.
 */
void PartyChangeBackAll(void)
{
    for (int i = 0; i < HEROES; i++)
        PartyChangeBack(&g.actors[i]);
}

/* A hero's gauge without a charge, unless his weapon still recharges. */
void PartyGaugeAtRest(Actor *a)
{
    enum { TILE_NO_LEVEL = 0x17, TILE_SKILL = 0x28 };

    if (actor_number(a) >= HEROES || a->recharge != 0)
        return;

    HeroGauge *gauge = &g.gauges[actor_number(a)];

    gauge->level_tile = TILE_NO_LEVEL;
    gauge->skill_tile = TILE_SKILL;
    for (int i = 0; i < COUNT(gauge->tiles); i++)
        gauge->tiles[i] = 0;
}

/*
 * @routine C2:B01E PartyClearCharge
 * WHAT IT DOES: Takes away an actor's charge and what it was about to do; a hero's gauge is set back too, unless his weapon
 * still recharges.
 */
void PartyClearCharge(Actor *a)
{
    a->charges_alone = false;
    a->charge_step = 0;
    a->charge_level = 0;
    a->charge = 0;
    PartyGaugeAtRest(a);
}

/*
 * @routine C2:B053 PartyHalt
 * WHAT IT DOES: Stops the three heroes, unless an effect is still on one of them who is in play.
 */
bool PartyHalt(void)
{
    for (int i = 0; i < HEROES; i++) {
        if (actor_in_play(&g.actors[i]) && g.actors[i].effect != EFFECT_NONE)
            return false;
    }
    for (int i = 0; i < HEROES; i++) {
        g.actors[i].speed_x = 0;
        g.actors[i].speed_y = 0;
        g.actors[i].rise = 0;
        g.actors[i].runs = false;
        g.actors[i].buttons = 0;
    }
    return true;
}

/* In play, and no player leads him or waits for him. */
static bool nobody_leads(const Actor *hero)
{
    return actor_in_play(hero) && hero->player == 0 && hero->player_waits == 0;
}

/*
 * @routine C2:B59D PartyCanLeadAlone
 * @routine C2:B5C4 PartyCannotLead
 * @routine C2:B5C5 PartyCanLeadEnd
 * WHAT IT DOES: Tells whether a hero is free to be led: in play, well enough, and nobody leads him yet.
 */
bool PartyCanLeadAlone(const Actor *hero)
{
    enum { KEEPS_FROM_ACTING = AILMENT_DEAD | AILMENT_ON_FIRE | AILMENT_BALLOON | AILMENT_PETRIFIED | AILMENT_FROZEN };

    return nobody_leads(hero) && !(hero->condition & KEEPS_FROM_ACTING);
}

/*
 * @routine C2:B5C9 PartyCanLeadAiling
 * WHAT IT DOES: The same question with less asked: he may have any ailment but not be dead.
 */
bool PartyCanLeadAiling(const Actor *hero)
{
    return nobody_leads(hero) && !(hero->condition & AILMENT_DEAD);
}
