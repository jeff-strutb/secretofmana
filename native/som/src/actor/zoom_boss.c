/* zoom_boss.c: the boss drawn on the turning layer, whose size goes with its hit points: its states, spells and end. */
#include "actor/zoom_boss.h"

#include "actor/actor.h"
#include "actor/actor_aim.h"
#include "actor/actor_colours.h"
#include "actor/actor_companions.h"
#include "actor/actor_defeat.h"
#include "actor/actor_math.h"
#include "actor/color_sets.h"
#include "actor/enemy_missile.h"
#include "actor/enemy_script.h"
#include "audio/sound.h"
#include "data/data.h"
#include "engine/spell_levels.h"
#include "menu/actor_values.h"
#include "sprite/script_run.h"

/* boss.state; the last two are the common end's */
enum { STARTS, WANDERS, ATTACKS, RECOVERS, DEATH_STARTS, DEATH_SPARKS, DEATH_VANISHES };

enum { FIRST_FORM = 0 };                    /* boss.variant */
enum { NO_SPELL = 0xFF, KNOWN_SPELLS = 10 };
enum { ABOVE = 16 };                        /* dots its picture stands higher than it */

/* ---- its size ---- */

/* The size the picture is to grow or shrink to. */
static void set_picture_goal(Actor *a, u16 size)
{
    Actor *follower = zoom_boss_own(a)->follower;

    if (follower != NULL)
        zoom_follower_own(follower)->size_goal = size;
}

/* Four times a share of 0x100, 4 at most: how many steps the number of the body's size goes up. */
static u16 size_steps(u16 share)
{
    u32 product = 4u * share;
    u16 steps = (u16)(product >> 8);

    walk_on_mark_word(product);             /* can be the last before a script's test */
    return steps < 4 ? steps : 4;
}

/* A part of its full hit points, which are never 0, in 256ths. */
static u16 share_of_all(const Actor *a, u16 points)
{
    return (u16)(((u32)points << 8) / a->hit_points_most);
}

/*
 * @routine C2:8778 EnemyZoomBossSizeByLoss
 * WHAT IT DOES: The first form's size: the more hit points it has lost, the smaller it is drawn.
 */
static void size_by_loss(Actor *a)
{
    u16 share = share_of_all(a, (u16)(a->hit_points_most - a->hit_points));

    set_picture_goal(a, (u16)(share + 0x80));
    a->boss.body_size = (u16)(8 + size_steps(share));
}

/*
 * @routine C2:87C1 EnemyZoomBossSizeByLife
 * WHAT IT DOES: The second form's size: the fewer hit points it has left, the larger it is drawn.
 */
static void size_by_life(Actor *a)
{
    u16 share = share_of_all(a, a->hit_points);
    u16 size = (u16)((((u32)share * 0xCC) >> 8) + 0x33);

    set_picture_goal(a, size);
    a->boss.body_size = (u16)(12 + size_steps(size));
}

/*
 * @routine C2:876C EnemyZoomBossSetSize
 * WHAT IT DOES: Sets the boss's size from its hit points, as its form does.
 */
static void set_size(Actor *a)
{
    if (a->boss.variant == FIRST_FORM)
        size_by_loss(a);
    else
        size_by_life(a);
}

/* ---- wandering ---- */

/*
 * @routine C2:8528 EnemyZoomBossChangeNature
 * WHAT IT DOES: The boss takes on another nature, seen in its colour, with a sound. One of four by chance; the one it has
 * already changes nothing.
 * HOW: The sound's side was given no thought: the original hands on what the start of the fade left, the place of the new
 * actor's record. It is heard far on the right; without a free actor it is the number of the colours, and comes from the
 * middle.
 */
static void change_nature(Actor *a)
{
    enum { COLOURS = 0x5B, PICTURE_SET = 7, SPRITE_SET = 13, FADE_STEPS = 16, SOUND_NATURE = 0x86 };
    int nature = ActorRandom(3);
    int colours = COLOURS + nature;
    u16 traits;
    const Actor *fade;

    a->boss.frames = 0;
    if (nature == zoom_boss_own(a)->nature)
        return;
    zoom_boss_own(a)->nature = (u8)nature;
    traits = data.enemy_zoom_boss_natures[nature];
    a->family = (u8)traits;
    a->elements = (u8)(traits >> 8);

    g.colour_row_palettes[PICTURE_SET] = (u8)colours;
    fade = EffectFadeStart(FADE_STEPS, colours, PICTURE_SET);
    if (fade != NULL)
        sound_send(0x02, SOUND_NATURE, 0, (u8)(0xE0 + 2 * actor_number(fade)));
    else
        sound_send(0x02, SOUND_NATURE, (u8)colours, 0);
    EffectColorsSet(colours, SPRITE_SET);
}

/*
 * @routine C2:857D EnemyZoomBossHit
 * WHAT IT DOES: Sends the boss to its state for a blow when it was struck; its picture then throbs faster. True if it was.
 */
static bool was_struck(Actor *a)
{
    ActorTakeSecondMark(a);
    if (!ActorWasStruck(a))
        return false;
    a->boss.state = RECOVERS;
    zoom_boss_own(a)->struck = true;
    a->boss.frames = 0;
    return true;
}

/*
 * @routine C2:8597 EnemyZoomBossStep
 * WHAT IT DOES: One step, one dot long, towards the farthest character, one of eight ways.
 */
static void step_on(Actor *a)
{
    const s16le *step;

    a->boss.nearest_hero = (u16)ActorFindFarthestHero(a);
    a->boss.hero_direction = (u16)ActorHeroDirection8(a, a->boss.nearest_hero);
    step = &data.enemy_zoom_boss_steps[a->boss.hero_direction * 2];
    set_whole(&a->boss.place_x, (s16)(whole(a->boss.place_x) + step[0]));
    set_whole(&a->boss.place_y, (s16)(whole(a->boss.place_y) + step[1]));
}

/*
 * @routine C2:84FC EnemyZoomBossWander
 * WHAT IT DOES: Goes slowly after the farthest character until it is time to attack; in that frame it makes no step. The
 * first form takes on another nature after each thing it has sent out.
 */
static void wander(Actor *a)
{
    ZoomBossOwn *own = zoom_boss_own(a);

    if (!was_struck(a)) {
        if (a->boss.rested >= a->boss.pause) {
            a->boss.state = ATTACKS;
            return;
        }
        if (a->boss.variant == FIRST_FORM && own->sent_out) {
            own->sent_out = false;
            change_nature(a);
        }
    }
    step_on(a);
}

/* ---- its start ---- */

/* The actor that draws it. Without a free one there is none; the original then wrote into variables of the map. */
static void make_follower(Actor *a)
{
    Actor *follower = ActorMake(EnemyZoomFollowerUpdate, 0x290D);

    zoom_boss_own(a)->follower = follower;
    if (follower == NULL)
        return;
    set_whole(&follower->boss.place_x, whole(a->boss.place_x));
    set_whole(&follower->boss.place_y, (s16)(whole(a->boss.place_y) - ABOVE));
    follower->boss.variant = a->boss.variant;
    follower->boss.owner = a;
}

/*
 * @routine C2:8471 EnemyZoomBossStart
 * WHAT IT DOES: Brings the boss into play with the actor that draws it, one for the glow and one that sets up the place of
 * the text. It begins to wander in the same frame.
 */
static void start(Actor *a)
{
    ZoomBossOwn *own = zoom_boss_own(a);

    a->boss.spell_last_on_it = NO_SPELL;
    a->boss.state = WANDERS;
    ActorSetAnimation(a, 0x10B);
    a->boss.flags = ACTOR_BEHIND;
    a->boss.body_size = 8;
    ActorSetAttackWait(a);
    a->boss.rested = 0;
    own->nature = 0;
    own->sent_out = false;
    own->struck = false;
    a->boss.burst_offset = (u16)-12;
    a->lift = 12;
    g.actor_messages_off = true;

    make_follower(a);
    set_size(a);
    ActorMake(EffectGlowUpdate, 0xB821);
    ActorMake(ActorHelperFarUpdate, 0x2A20);
    wander(a);
}

/* ---- its attacks ---- */

/* A spell with a show of its own would hold the others until it is over (ActorCastSpellNow), but none of these has one: that
   takes level 8, and the two enemies that are this boss, 0x6A and 0x7C, cast with the levels 5 and 7. */
static void cast_spell(Actor *a, u8 spell)
{
    EnemyPrepareSpell(a, spell, FOR_ONE_HERO);
    if (MagicSpellCast(a))
        ActorCastSpellNow(a);
}

/*
 * @routine C2:867A EnemyZoomBossKnowsSpell
 * WHAT IT DOES: Tells whether the spell last cast on the boss is one of the ten it can cast back.
 */
static bool knows_spell(const Actor *a)
{
    for (int i = 0; i < KNOWN_SPELLS; i++)
        if (data.enemy_zoom_boss_known_spells[i] == a->boss.spell_last_on_it)
            return true;
    return false;
}

/*
 * @routine C2:86B3 EnemyZoomBossCastRandom
 * WHAT IT DOES: The first form casts a spell on its target: one of three, the last less often.
 */
static void cast_random(Actor *a)
{
    cast_spell(a, data.enemy_zoom_boss_spells[ActorRandom(6)]);
}

/*
 * @routine C2:86E4 EnemyZoomBossSendOut
 * WHAT IT DOES: The first form sends out a thing of its nature, which comes down on its target. Without a free actor
 * nothing comes; the original then wrote into variables of the map.
 */
static void send_out(Actor *a)
{
    Actor *missile;

    a->has_hit = 0;
    StatusActorSetWeapon(a, data.enemy_zoom_boss_attacks[zoom_boss_own(a)->nature]);
    missile = ActorMake(EnemyMissileUpdate, 0xAA01);
    if (missile == NULL)
        return;
    set_whole(&missile->boss.place_x, whole(a->boss.place_x));
    set_whole(&missile->boss.place_y, whole(a->boss.place_y));
    missile->boss.nearest_hero = a->boss.nearest_hero;
    missile->boss.owner = a;
    missile_own(missile)->target = &g.actors[a->boss.nearest_hero];
    missile->boss.flags = ACTOR_FALLS;
    set_whole(&missile->boss.speed_x, 0);
    set_whole(&missile->boss.speed_y, 0);
}

/* One time in four a spell, else a thing of its nature. */
static void attack_as_first_form(Actor *a)
{
    if (ActorRandom(3) == 0) {
        cast_random(a);
        return;
    }
    send_out(a);
    zoom_boss_own(a)->sent_out = true;
}

/* The spell last cast on it comes back, once, if it knows that; if not, one time in two it casts one of its own. */
static void attack_as_second_form(Actor *a)
{
    if (knows_spell(a)) {
        u8 spell = a->boss.spell_last_on_it;

        a->boss.spell_last_on_it = NO_SPELL;
        cast_spell(a, spell);
    } else if (ActorRandom(1) == 0) {
        cast_spell(a, data.enemy_zoom_boss_other_spells[ActorRandom(3)]);
    }
}

/*
 * @routine C2:85EB EnemyZoomBossAttack
 * WHAT IT DOES: One attack on the farthest character, then back to wandering.
 */
static void attack(Actor *a)
{
    ActorSetAttackWait(a);
    a->boss.rested = 0;
    a->boss.nearest_hero = (u16)ActorFindFarthestHero(a);
    if (a->boss.variant == FIRST_FORM)
        attack_as_first_form(a);
    else
        attack_as_second_form(a);
    a->boss.state--;
}

/* ---- struck and beaten ---- */

/*
 * @routine C2:874A EnemyZoomBossRecover
 * WHAT IT DOES: Stands still for 12 frames after a blow, then begins its end or goes on, with the size that goes with the
 * hit points it has left.
 */
static void recover(Actor *a)
{
    if (a->boss.frames < 12)
        return;
    if (EnemyHasFallen(a)) {
        a->boss.state = DEATH_STARTS;
        return;
    }
    a->boss.state = WANDERS;
    zoom_boss_own(a)->struck = false;
    set_size(a);
}

/*
 * @routine C2:8817 EnemyZoomBossDeathStart
 * WHAT IT DOES: Starts the end every boss has, once nothing is shown over it any more.
 */
static void death_start(Actor *a)
{
    if (a->effect != EFFECT_NONE)
        return;
    a->boss.state = DEATH_SPARKS;
    EnemyDefeatFlash(a);
}

/*
 * @routine C2:8455 EnemyZoomBossUpdate
 * WHAT IT DOES: Runs the boss's state for this frame, and keeps its magic full.
 */
bool EnemyZoomBossUpdate(Actor *a)
{
    a->magic_points = 99;
    a->magic_points_most = 99;
    switch (a->boss.state) {
    case STARTS:
        start(a);
        return false;
    case WANDERS:
        wander(a);
        return false;
    case ATTACKS:
        attack(a);
        return false;
    case RECOVERS:
        recover(a);
        return false;
    case DEATH_STARTS:
        death_start(a);
        return false;
    case DEATH_SPARKS:
        return EnemyDefeatSparks(a);
    default:
        return EnemyDefeatVanish(a);
    }
}
