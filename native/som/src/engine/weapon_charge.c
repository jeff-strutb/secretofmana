/* weapon_charge.c: striking with the weapon, and charging it up for a stronger blow. */
#include "engine/weapon_charge.h"

#include "engine/attack_choice.h"
#include "engine/map_leave.h"
#include "engine/object_orders.h"
#include "engine/objects.h"

enum {
    CHARGE_STEPS = 0x2C,                /* steps of the gauge to a level */
    CHARGE_PAUSE = 1,                   /* frames between two of them */
    TILE_STEPS = 9,                     /* steps in which one of the gauge's five tiles fills up */
    FIRST_FILL_TILE = 0x38,             /* nine tiles for each level, from empty to full */
    LAST_FILL_OF_LEVEL_0 = 0x40,
    TILE_LEVEL = 0x18, TILE_SKILL = 0x28,
    SOUND_STEP = 0xA7, SOUND_LEVEL = 0xA8,
    FINISHED_COLOURS = 20               /* in data.recharge_colours */
};

u16 *gauge_colours(const Actor *hero)
{
    u16 *palettes = g.text_status.window_open ? g.map_colours : g.screen_palettes;

    return &palettes[actor_number(hero) * 4 + 6];
}

/*
 * @routine C0:B2F6 WeaponEmptyGauge
 * WHAT IT DOES: Empties the picture of a hero's gauge.
 */
static void WeaponEmptyGauge(Actor *hero)
{
    HeroGauge *gauge = &g.gauges[actor_number(hero)];

    gauge->level_tile = TILE_LEVEL - 1;
    gauge->skill_tile = TILE_SKILL;
    for (int i = 0; i < COUNT(gauge->tiles); i++)
        gauge->tiles[i] = 0;
}

/* He stands still and begins the blow. */
static void begin_blow(Actor *a, u8 deed)
{
    a->animated = ANIMATE_ANEW;
    a->deed = deed;
    a->pace = 0;
    a->speed_x = 0;
    a->speed_y = 0;
}

/*
 * @routine C0:B24A WeaponStrikeCharged
 * @routine C0:B287 WeaponStrikeChargedFar
 * @routine C0:B313 WeaponEndHeroColours
 * WHAT IT DOES: Lets an actor strike the charged blow, if he is free. The colours that mark a charging hero end.
 */
void WeaponStrikeCharged(Actor *a, bool target_known)
{
    if (a->effect != EFFECT_NONE || a->missiles_fly || a->deed != DEED_NONE)
        return;
    begin_blow(a, DEED_STRIKES_CHARGED);
    a->buttons = 0;
    a->animation = ObjectChooseAttack(a, target_known);
    ObjectColoursUnmarkHero(a);
}

/*
 * @routine C0:B2A7 WeaponStrike
 * @routine C0:B295 WeaponStrikeFar
 * @routine C0:B29F WeaponStrikeByHero
 * WHAT IT DOES: Lets a hero strike the plain blow, if he is free. While his weapon still recharges his gauge is emptied, else the
 * charge begins.
 * HOW: One who is tiny strikes with the first or the second animation, as the frame has it.
 */
void WeaponStrike(Actor *a)
{
    if (a->deed != DEED_NONE || a->missiles_fly)
        return;
    begin_blow(a, DEED_STRIKES);
    a->animation = a->condition & AILMENT_TINY ? g.frame_counter >> 1 & 1 : ObjectChooseAttack(a, false);
    ObjectColoursUnmarkHero(a);

    if (a->recharge != 0)
        WeaponEmptyGauge(a);
    else
        a->charge_step = 1;
}

/*
 * @routine C0:B21C WeaponLetGo
 * WHAT IT DOES: What becomes of a hero's charge when the button is not held: with a level reached he strikes with it, else the
 * charge is dropped, unless he is doing something.
 */
void WeaponLetGo(Actor *hero)
{
    if (hero->effect == EFFECT_NUMBER)
        return;
    if (hero->charge != 0) {
        WeaponStrikeCharged(hero, false);
        return;
    }
    if (hero->deed != DEED_NONE || hero->charge_step == 0)
        return;
    hero->charge_step = 0;
    WeaponEmptyGauge(hero);
}

/* The level a hero charges to, 0 for none: his skill with the weapon, or what the player has set for one whom nobody leads. */
static u8 charge_goal(Actor *hero)
{
    if (hero->player != 0) {
        hero->charges_alone = false;
        return hero->weapon_skill;
    }
    u8 goal = g.hero_charge_wanted[actor_number(hero)];
    if (goal == 0)
        hero->charges_alone = false;
    return goal;
}

static bool at_goal(const Actor *hero, u8 goal)
{
    return hero->charge_level == goal && hero->charge_step == CHARGE_STEPS;
}

/* One step of the charge, with its sounds and the gauge's tiles. Hands back the tile that fills up. `finished` is set when a level is
   reached that is the goal or lies above it: one whose goal is lowered while he charges goes on from level to level without end. */
static u8 charge_one_step(Actor *hero, u8 goal, bool *finished)
{
    HeroGauge *gauge = &g.gauges[actor_number(hero)];
    u8 step_before = hero->charge_step;
    u8 level_before = hero->charge_level;

    hero->charge_step++;
    if (hero->charge_step > CHARGE_STEPS) {
        ObjectAskSoundIfPlayer(hero, SOUND_LEVEL);
        hero->charge_level++;
        hero->charge_step = 0;
        if (hero->charge_level >= goal) {
            hero->charge_step = CHARGE_STEPS;
            *finished = true;
        }
    }
    if ((hero->charge_step & 3) == 1)
        ObjectAskSoundIfPlayer(hero, SOUND_STEP);

    hero->charge = hero->charge_level;
    gauge->level_tile = hero->charge_level + TILE_LEVEL;
    gauge->skill_tile = hero->weapon_skill + TILE_SKILL;

    u8 tile = (u8)(level_before * TILE_STEPS + FIRST_FILL_TILE + step_before % TILE_STEPS);
    gauge->tiles[step_before / TILE_STEPS] = tile;
    return tile;
}

/* The gauge's two pairs of colours, one for even and one for odd frames: one entry is the level that fills up, the other what lies
   below it, and they change places from level to level. */
static void choose_colours(const Actor *hero, bool finished)
{
    u16 (*colours)[2] = g.gauges[actor_number(hero)].colours;

    if (finished) {
        for (int frame = 0; frame < 2; frame++)
            colours[frame][0] = colours[frame][1] = data.recharge_colours[FINISHED_COLOURS + frame];
        return;
    }

    int level = hero->charge_level;
    int filling = level & 1 ? 0 : 1;
    u16 below = level != 0 ? data.recharge_colours[2 * level] : 0;
    for (int frame = 0; frame < 2; frame++) {
        colours[frame][filling] = data.recharge_colours[2 * level + 2 + frame];
        colours[frame][!filling] = below;
    }
}

/*
 * @routine C0:B330 WeaponCharge
 * @routine C0:B32A WeaponChargeUnled
 * WHAT IT DOES: Charges a hero's weapon and shows his gauge.
 * HOW: Nothing happens without a goal, while he is busy or tiny, or while the weapon recharges. There is a step every other frame; the
 * one that fills the gauge's tile up in the first level is followed by the next at once.
 */
void WeaponCharge(Actor *hero)
{
    u8 goal = charge_goal(hero);

    if (goal == 0 || (hero->condition & AILMENT_TINY) || hero->deed != DEED_NONE || hero->missiles_fly || hero->recharge != 0)
        return;

    if (hero->charge_wait != 0) {
        hero->charge_wait--;
    } else {
        hero->charge_wait = CHARGE_PAUSE;
        if (!at_goal(hero, goal)) {
            bool finished = false;
            while (charge_one_step(hero, goal, &finished) == LAST_FILL_OF_LEVEL_0 && !at_goal(hero, goal))
                continue;
            choose_colours(hero, finished);
        }
    }

    const u16 *now = g.gauges[actor_number(hero)].colours[g.frame_counter & 1];
    u16 *shown = gauge_colours(hero);
    shown[0] = now[0];
    shown[1] = now[1];
}
