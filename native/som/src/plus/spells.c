/* spells.c: "New Game +": spells with other rules than theirs, and the time between two of them. */
#include "plus/spells.h"

#include "engine/spells.h"
#include "menu/status_money.h"
#include "menu/status_random.h"
#include "plus/plus.h"

enum { FAMILY_GHOSTLY = 0x60 };         /* Actor.family: the undead and those who turn the taking of magic points round */

/* ---- values and ailments ---- */

/* Puts magic on values of the target, in the place of its opposite: for each of the four kinds that `magic` has a bit of. */
static void change_values(SpellWork *w, u8 magic)
{
    enum { DEFENCE = MAGIC_DEFENCE_UP | MAGIC_DEFENCE_DOWN, EVADE = MAGIC_EVADE_UP | MAGIC_EVADE_DOWN,
        HIT = MAGIC_HIT_UP | MAGIC_HIT_DOWN };
    enum { ATTACK = MAGIC_ATTACK_UP | MAGIC_ATTACK_DOWN };
    Actor *target = w->target;
    struct { u8 kind, *time; } values[] = {
        { DEFENCE, &target->defence_magic_time }, { EVADE, &target->evade_magic_time },
        { HIT, &target->hit_magic_time }, { ATTACK, &target->attack_magic_time }
    };

    for (int i = 0; i < COUNT(values); i++) {
        if (magic & values[i].kind) {
            *values[i].time = w->effect_time;
            target->magic &= (u8)~values[i].kind;
        }
    }
    target->magic |= magic;
}

/* The earth spirit's that ties the target up: it hits and evades less often too. */
static void slow_down(SpellWork *w)
{
    MagicElement(w);
    MagicStrength(w);
    change_values(w, MAGIC_HIT_DOWN | MAGIC_EVADE_DOWN);
    MagicGiveAilments(w);
}

/* The one that makes fast also unties. */
static void speed_up(SpellWork *w)
{
    MagicSpeedUp(w);
    if (w->target->condition & AILMENT_TANGLED) {
        w->target->condition &= (u16)~AILMENT_TANGLED;
        w->target->ailment_timers[TIMER_LOW] = 1;
    }
}

int plus_stat_defence(const Actor *who)
{
    bool lowered = plus(PLUS_ACID_STORM_MAGIC_DEF_DOWN) && (who->magic & MAGIC_DEFENCE_DOWN);

    return lowered ? who->magic_defence - who->magic_defence / 4 : who->magic_defence;
}

/* ---- the barriers of fire and ice ---- */

void plus_raise_barrier(Actor *who, u16 ailment, int times)
{
    who->barrier_ailments = (u16)(plus_fire_barrier(who) ? who->barrier_ailments | ailment : ailment);
    who->shields |= SHIELD_BARRIER;
    who->fire_barrier = (u8)times;
    who->wall_strength = 0;
    who->wall_points = 0;
}

static void raise_fire_barrier(SpellWork *w)
{
    MagicShareLevel(w);
    plus_raise_barrier(w->target, AILMENT_ON_FIRE, g.magic_level + 1);
}

/* Nothing but what is seen. */
static void only_shown(SpellWork *w) { (void)w; }

bool plus_fire_barrier(const Actor *who) { return (who->shields & SHIELD_BARRIER) && who->fire_barrier != 0; }

/* Whoever struck him begins to burn, or turns into a snowman, a set number of times. */
void plus_fire_barrier_burns(Actor *who)
{
    if (who->attacker >= HEROES + ENEMIES)
        return;
    g.actors[who->attacker].condition |= who->barrier_ailments;
    if (--who->fire_barrier == 0)
        who->shields &= (u8)~SHIELD_BARRIER;
}

/* ---- the moon's many ways ---- */

/* An enemy becomes a chest with teeth, which more often leaves something behind. False: this one cannot. */
static bool becomes_mimic(SpellWork *w)
{
    enum { KIND_MIMIC = 0x2D, CHANCE = 0x7F, FLEES = 0x80 };
    Actor *target = w->target;

    if (target->marks != 0 || target->chest_chance == 0 || target->kind == KIND_MIMIC)
        return false;
    target->kind = KIND_MIMIC;
    target->weapon_in_hand = 0;
    target->changes |= CHANGED_KIND | CHANGED_LOOK;
    MagicShareLevel(w);
    target->chest_chance = (u8)((target->chest_chance & FLEES) | ((g.magic_level + 2) * 8 & CHANCE));
    return true;
}

/* The worst ailment the target can have, and one that keeps it from acting. False when none of them does harm. */
static bool ails(Actor *target)
{
    enum { ALL = AILMENT_ON_FIRE | AILMENT_POISONED | AILMENT_BALLOON | AILMENT_CONFUSED | AILMENT_PETRIFIED
        | AILMENT_ASLEEP | AILMENT_SLOWED };
    u16 guarded = target->guarded_ailments;
    bool healthy = target->hit_points > target->hit_points_most / 2;
    u16 harm = 0, holds = 0;

    if ((guarded & ALL) == ALL)
        return false;
    if (healthy && !(guarded & AILMENT_POISONED))
        harm = AILMENT_POISONED;
    else if (!(guarded & AILMENT_PETRIFIED))
        harm = AILMENT_PETRIFIED;
    else if (!(guarded & AILMENT_ON_FIRE))
        harm = AILMENT_ON_FIRE;
    else if (!(guarded & AILMENT_POISONED))
        harm = AILMENT_POISONED;

    if (harm == AILMENT_POISONED || harm == 0) {
        if (!(guarded & AILMENT_BALLOON))
            holds = AILMENT_BALLOON;
        else if (!(guarded & AILMENT_ASLEEP))
            holds = AILMENT_ASLEEP;
        else
            holds = AILMENT_CONFUSED | AILMENT_SLOWED;
    }
    target->condition |= harm | holds;
    return harm != 0;
}

/* The moon spirit's with an outcome nobody can foresee: damage, an ailment, or an enemy that turns into a chest. */
static void many_ways(SpellWork *w)
{
    enum { DAMAGE_BELOW = 3, AILS_BELOW = 6, OUTCOMES = 8 };

    MagicElement(w);
    MagicStrength(w);
    int outcome = StatusRandomBelow(OUTCOMES);

    if (outcome >= AILS_BELOW && becomes_mimic(w))
        return;
    if (outcome < DAMAGE_BELOW || !ails(w->target))
        MagicDealDamage(w);
}

/* ---- those that go both ways ---- */

/* The dryad's burst costs no magic points but an eighth of the caster's most hit points: half of that if he resists the dryad, and nothing
   if he is one of hers. Who has no magic points left has nothing to resist it with. */
static void burst(SpellWork *w)
{
    Actor *caster = w->caster;
    int part = 8;

    MagicHarmPlain(w);
    if (caster->magic_points != 0) {
        if (w->spell->element & caster->elements)
            return;
        if (w->spell->element & caster->resisted_elements)
            part = 16;
    }
    caster->damage += (u16)((caster->hit_points_most + part / 2) / part);
    caster->killer = (u8)actor_number(caster);
    caster->attacker = ACTOR_NOBODY;
}

/* The one that raises the dead heals the living enemies, and harms those who are not alive at all. */
static void revive_or_turn(SpellWork *w)
{
    Actor *caster = w->caster, *target = w->target;

    if (caster->marks & MARK_HERO ? target->marks & MARK_HERO : caster->marks & MARK_BOSS) {
        MagicRevive(w);
        return;
    }
    g.magic_element_factor = 4;
    MagicStrength(w);
    if ((caster->marks & MARK_HERO) && (target->family & FAMILY_GHOSTLY))
        MagicDealDamage(w);
    else
        target->healing += (u16)w->strength;
}

/* A part of the hit points, whatever the defence: only who resists the element loses no more than 1. */
static void harm_by_part(SpellWork *w)
{
    Actor *target = w->target;

    MagicElement(w);
    target->damage += g.magic_element_factor == 1 ? 1 : (target->hit_points + target->hit_points_most) / 2 / (10 - g.magic_level);
}

/* ---- the shade on a weapon ---- */

/* One point, and one more for every two levels; not more than the loser has. With a ghost or one of the undead it goes the other way. The
   magic on the weapon is used up by as many blows as points were taken. */
void plus_blow_takes_magic(Actor *struck, Actor *attacker)
{
    enum { MOON = 0x40, SHADE = 0x10 };
    bool turned = (struck->family & FAMILY_GHOSTLY) != 0;
    Actor *loser = turned ? attacker : struck;
    int points = (attacker->weapon_magic + 2) / 2;

    if ((attacker->weapon_elements & (MOON | SHADE)) != SHADE || struck->magic_points_most == 0 || loser->magic_points == 0)
        return;
    if (points > loser->magic_points)
        points = loser->magic_points;
    int sum = attacker->magic_points + points;

    loser->magic_loss += (u8)points;
    if (turned)
        struck->magic_gain += (u8)points;
    else
        attacker->magic_points = sum < attacker->magic_points_most ? (u8)sum : attacker->magic_points_most;

    if (attacker->weapon_magic_left != 0)
        attacker->weapon_magic_left = attacker->weapon_magic_left > points - 1 ? (u8)(attacker->weapon_magic_left - (points - 1)) : 1;
}

/* ---- which rule ---- */

/* The shade's that lowers every value, and ails. */
static void black_hex(SpellWork *w)
{
    MagicElement(w);
    MagicStrength(w);
    change_values(w, MAGIC_DEFENCE_DOWN | MAGIC_EVADE_DOWN | MAGIC_HIT_DOWN | MAGIC_ATTACK_DOWN);
    MagicGiveAilments(w);
}

SpellRule plus_spell_rule(int spell)
{
    /* where a feature gives a spell to another spirit, the two have changed places (plus_data.c) */
    static const struct { PlusFeature feature; u8 spell; SpellRule rule; } rules[] = {
        { PLUS_STONE_SABER_NPC_VERSION, SPELL_SABER_EARTH_OF_ENEMIES, MagicSaberEarth },
        { PLUS_BLAZE_WALL_NPC_VERSION, SPELL_WALL_OF_FIRE_OF_ENEMIES, MagicHarmAilment },
        { PLUS_EVIL_GATE_NPC_VERSION, SPELL_GATE_OF_ENEMIES, harm_by_part },
        { PLUS_SPEED_DOWN_HIT_AND_EVADE_DOWN, 0x02, slow_down },
        { PLUS_DUST_FLARE_REPLACES_FIRE_BOUQUET, 0x04, MagicAilment },
        { PLUS_ANALYZER_EARLY_ACCESS, 0x0A, MagicAnalyze },
        { PLUS_HELLFIRE_REPLACES_EXPLODER, 0x0D, harm_by_part },
        { PLUS_BLACK_HEX_REPLACES_EVIL_GATE, 0x0D, MagicTakeOff },
        { PLUS_LAVA_WAVE_ENGULF, 0x0E, MagicHarmAilment },
        { PLUS_DUST_FLARE_REPLACES_FIRE_BOUQUET, 0x10, speed_up },
        { PLUS_INFERNO_BARRIER_REPLACES_BLAZE_WALL, 0x11, raise_fire_barrier },
        { PLUS_ANALYZER_EARLY_ACCESS, 0x17, MagicRemedy },
        { PLUS_LUNAR_MAGIC_CELESTIAL_CASCADE, 0x1A, many_ways },
        { PLUS_HERBAL_BOOST_REPLACES_MOON_ENERGY, 0x1D, revive_or_turn },
        { PLUS_BURST_HEALTH_COST, 0x1F, burst },
        { PLUS_HERBAL_BOOST_REPLACES_MOON_ENERGY, 0x21, MagicMoonEnergy },
        { PLUS_SHADOW_SABER_REPLACES_EVIL_GATE, 0x24, MagicSaberShade },
        { PLUS_BLACK_HEX_REPLACES_EVIL_GATE, SPELL_TAKES_MAGIC_OFF, black_hex },
        { PLUS_KILROY_WATERSPOUT, SPELL_WATERSPOUT, only_shown },
        { PLUS_TONPOLE_TRIO_VENGEANCE, SPELL_BARRIER_OF_ICE, only_shown }
    };

    for (int i = 0; i < COUNT(rules); i++)
        if (rules[i].spell == spell && plus(rules[i].feature))
            return rules[i].rule;
    return NULL;
}

/* ---- the time between two spells ---- */

/* How many frames a hero waits after a spell: those that hurt the longest, those for values and weapons the shortest. */
static int wait_after(int spell)
{
    enum { S = 0xB0, M = 0xC0, L = 0xD0 };
    static const u8 waits[] = {
        L, L, S, S, L, S,   L, L, L, S, S, L,   L, L, L, S, S, L,   L, L, M, S, M, M,
        M, L, M, S, S, L,   M, L, S, M, M, S,   L, L, S, S, L, M
    };

    if (plus(PLUS_BLACK_HEX_REPLACES_EVIL_GATE) && (spell == 0x0D || spell == SPELL_TAKES_MAGIC_OFF))
        return spell == 0x0D ? M : L;
    return spell < COUNT(waits) ? waits[spell] : 0;
}

void plus_spell_wait_begin(Actor *hero)
{
    const int frames = wait_after(hero->spell);

    if (plus(PLUS_MAGIC_RECHARGING))
        hero->spell_wait = (u8)(hero->spell_quick && frames != 0 ? frames - frames / 4 - 1 : frames);
    hero->spell_quick = false;
}

void plus_spell_wait_step(Actor *hero)
{
    enum { SOUND_READY = 0x07 };

    if (hero->spell_wait != 0 && --hero->spell_wait == 0)
        StatusPlaySound(SOUND_READY);
}

bool plus_spell_waits(const Actor *hero) { return hero->spell_wait != 0; }

/* ---- the levels of the spirits ---- */

void plus_spirit_levels(Actor *hero)
{
    enum { EARTH, WATER, FIRE, AIR, MOON, WOOD, SHADE, LIGHT };
    static const u8 begin[SPIRITS] = { [FIRE] = 1, [AIR] = 1, [MOON] = 2, [WOOD] = 3, [SHADE] = 2, [LIGHT] = 2 };

    if (!plus(PLUS_DEFAULT_SPIRIT_LEVELS) || hero == &g.actors[0])
        return;
    int not_his = hero == &g.actors[1] ? SHADE : LIGHT;
    for (int i = 0; i < SPIRITS; i++)
        if (i != not_his && hero->magic_skills[i] < begin[i])
            hero->magic_skills[i] = begin[i];
}
