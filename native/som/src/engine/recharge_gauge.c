/* recharge_gauge.c: the number that shows how far a hero's weapon has recharged after a blow. */
#include "engine/weapon_charge.h"

#include "engine/map_leave.h"
#include "engine/object_orders.h"

enum {
    FULL = 100,
    FIGURE_FRAMES = 16,                 /* how long the full number stays */
    TILE_NO_LEVEL = 0x17, TILE_NO_SKILL = 0x28, TILE_BEFORE = 0x14, TILE_AFTER = 0x15,
    TILE_DIGITS = 8, BLANK = 11,        /* the tile behind the ten digits is empty */
    SOUND_READY = 0xA6
};

/*
 * @routine C0:ECB1 StatusRechargeDigits
 * WHAT IT DOES: Shows a number up to 100 with its sign. Digits that are not needed are left blank.
 */
static void show_number(HeroGauge *gauge, int number)
{
    gauge->tiles[0] = TILE_BEFORE;
    gauge->tiles[1] = TILE_DIGITS + (number >= 100 ? number / 100 : BLANK);
    gauge->tiles[2] = TILE_DIGITS + (number >= 10 ? number / 10 % 10 : BLANK);
    gauge->tiles[3] = TILE_DIGITS + number % 10;
    gauge->tiles[4] = TILE_AFTER;
}

/* How much of the recharging is done, in hundredths; one frame counts as begun. */
static int part_done(const Actor *hero, u8 left)
{
    u8 start = ((u8)(100 - hero->agility) >> 1) + 50;
    u8 done = (u8)(FULL + 1 - (u8)(left * FULL / start));

    return done < FULL ? done : FULL;
}

/* The end of the recharging. The counter is held at 0, frame after frame, while the full number stays. True: it is gone now. */
static bool full_figure_ends(Actor *hero, HeroGauge *gauge)
{
    hero->figure_time = (u8)((hero->figure_time + 1) % FIGURE_FRAMES);
    if (hero->figure_time != 0) {
        hero->recharge++;
        if (hero->figure_time == 4)
            ObjectColoursStopSpecial(hero);
        return false;
    }
    for (int i = 0; i < COUNT(gauge->tiles); i++)
        gauge->tiles[i] = 0;
    ObjectColoursUnmarkHero(hero);
    if (hero->player != 0)
        ObjectAskSoundAtPlace(hero, SOUND_READY);
    return true;
}

/*
 * @routine C0:EBB6 StatusRechargeStep
 * WHAT IT DOES: Shows how far a hero's weapon has recharged, from 0 to 100, and takes the number away a while after it is full.
 * HOW: Each hero's number is made anew in one frame of four. The colours of a hero whom a player leads are set moving when they do not
 * move yet.
 */
void StatusRechargeStep(Actor *hero, u8 left)
{
    HeroGauge *gauge = &g.gauges[actor_number(hero)];

    gauge->level_tile = TILE_NO_LEVEL;
    gauge->skill_tile = TILE_NO_SKILL;
    if (left == 0 && full_figure_ends(hero, gauge))
        return;
    if ((g.frame_counter & 3) != actor_number(hero))
        return;

    show_number(gauge, part_done(hero, left));
    u16 *shown = gauge_colours(hero);
    shown[0] = data.recharge_colours[0];
    shown[1] = data.recharge_colours[1];

    if (hero->player != 0 && hero->recharge >= 2 && !(hero->palette_cycle.flags & CYCLE_RUNS))
        ObjectColoursMarkHero(hero);
}
