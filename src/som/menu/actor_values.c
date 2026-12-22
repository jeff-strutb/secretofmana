/* An actor's values worked out anew: which kind of actor it is, and the order of the steps for each kind. */
#include "som.h"

enum {
    RECORD_BITS = 0x1FFF,       /* offsets of the records in their 8 KB */
    IS_HERO = 0x80,             /* $E1FB */
    IS_BOSS = 0x40,
    IS_OTHER = 0x20,
    WAITS_FOR_SPELL = 0x10,
    IS_SPECIAL = 0x01,
    LOOK_CHANGED = 0x04,        /* $E1FA */
    ENEMY_GUARD = 0x12,         /* $E1AB */
    NAME_HERO = 0x80,           /* $E1E7: $80 to $82 the characters */
    NAME_AFTER_HEROES = 0x83,
    NAME_FIRST_BOSS = 0x57,
    NAME_FIRST_WAITING = 0x55,
    BOSS_WEAPON_SIZE = 7,
    /* fields of the weapon table, as offsets from the pointer at $03C0 */
    WEAPON_CRITICAL = 0x1006,
    WEAPON_AILMENT_CHANCE = 0x100B
};

/* A byte of the record of the weapon in hand. */
static u8 weapon_byte(u16 field)
{
    return rd8(rd24(weapon_pointer) + field);
}

/*
 * @routine C0:4518 StatusBeginActor
 * WHAT IT DOES: Notes which actor the routines that follow work on.
 * HOW: The record's offset, cut to the 8 KB that the records take, goes to $03BD, and the actor's number,
 * half the offset's high byte, to $03BA. The original also turns to the rules' direct page and to bank $7E
 * here.
 * WAITS: no.
 * Entry: an actor record. Exit: its offset.
 */
u16 StatusBeginActor(u16 actor)
{
    u16 who = actor & RECORD_BITS;

    wr16(update_actor, who);
    wr8(update_number, HI(who) >> 1);
    return who;
}

/* The steps for one of the three characters: level, weapon, armour, limits. */
static struct r_a16_x16_y16 work_out_hero(u16 who)
{
    struct r_x16_y16 at;
    u16 a, y;
    u8 chance;

    who = StatusHeroAbilities(who);
    StatusFindEquipment(who);
    StatusWeaponSkill(who);
    who = StatusArmourBonuses(who);
    at = StatusWeaponBonuses(who);
    who = StatusLimitAbilities(at.x);
    StatusAttackValues(who);
    StatusCriticalChance(who);
    StatusHeroElements(who);
    y = StatusHeroDefence(who);
    a = StatusLimitDefence(who);
    chance = weapon_byte(WEAPON_AILMENT_CHANCE);
    wr8(actor_ailment_chance + who, chance);
    StatusUpdateReturn();
    return (struct r_a16_x16_y16){ W(HI(a), chance), who, y };
}

/* What follows once the kind of actor is known. */
static struct r_a16_x16_y16 work_out(struct r_a16_x16 at, u16 y)
{
    u8 marks = rd8(actor_marks + at.x);

    if (marks & IS_OTHER) {
        StatusUpdateReturn();
        return (struct r_a16_x16_y16){ W(HI(at.a), marks), at.x, y };
    }
    if (!(rd8(actor_marks + at.x) & IS_HERO)) {
        return StatusEnemyWorkOut(at.x);
    }
    return work_out_hero(at.x);
}

/*
 * @routine C0:4530 StatusActorUpdate
 * WHAT IT DOES: Works out all fighting values of an actor from its level, weapon and armour.
 * HOW: Finds out first what kind of actor it is. One with a number after the characters' has no values. For a
 * character: the abilities of his level, where his weapon's and armour's data lie, his skill, what armour and
 * weapon add to the abilities, then attack, critical hits, elements, defence, and the limits. Anything else
 * goes on as an enemy. One caller comes in with a 16-bit A. The first routine called sets the width to 8
 * bits, so that the same is done; the only difference is that the caller gets its width back at the end.
 * WAITS: no.
 * Entry: an actor record, Y, handed through for an actor without values, and the caller's direct page, which
 * is put back. Exit: A, whose low byte is the last value read, X, the record's offset, and Y.
 */
struct r_a16_x16_y16 StatusActorUpdate(u16 actor, u16 y, u16 dp)
{
    u16 who = StatusBeginActor(actor);

    (void)dp;
    return work_out(StatusActorTellKind(who), y);
}

void StatusActorUpdate_a16(u16 actor, u16 dp)
{
    u16 who = StatusBeginActor(actor);

    (void)dp;
    (void)work_out(StatusActorTellKind_a16(who), 0);
}

/*
 * @routine C0:4576 StatusUpdateReturn
 * WHAT IT DOES: The common way out for an actor without values.
 * HOW: The original pulls the flags, the data bank and the direct page saved at the start. Nothing of that is
 * left in the C.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusUpdateReturn(void)
{
}

/*
 * @routine C0:457C StatusEnemyUpdate
 * WHAT IT DOES: Works out the values of an enemy that has just been set up, and has its look made anew.
 * HOW: As the update of any actor, but one with a number after the characters' or one that waits for a spell
 * is left as it is. There is no way to the steps for a character here.
 * WAITS: no.
 * Entry: an actor record and the caller's direct page, which is put back. Exit: the record's offset.
 */
u16 StatusEnemyUpdate(u16 actor, u16 dp)
{
    struct r_a16_x16 at = StatusActorTellKind(StatusBeginActor(actor));

    (void)dp;
    if (rd8(actor_marks + at.x) & (IS_OTHER | WAITS_FOR_SPELL)) {
        StatusUpdateReturn();
        return at.x;
    }
    set8(actor_changes + at.x, LOOK_CHANGED);
    return StatusEnemyWorkOut(at.x).x;
}

/*
 * @routine C0:4597 StatusEnemyWorkOut
 * WHAT IT DOES: Works out the values of an enemy that uses one of the common weapons.
 * HOW: A boss goes to its own routine. For the others: skill, the abilities from the enemy table, where the
 * weapon's data lie, what the weapon adds to the abilities, attack, and elements. Critical hits and the
 * chance of an ailment come straight from the weapon. Bits 1 and 4 of the high byte of the ailments that
 * cannot take hold are always set.
 * WAITS: no.
 * Entry: the record's offset. Exit: A as the limits leave it, X, the offset, and Y, the offset too.
 */
struct r_a16_x16_y16 StatusEnemyWorkOut(u16 who)
{
    struct r_x16_y16 at;
    u16 a;

    if (rd8(actor_marks + who) & IS_BOSS) {
        return StatusBossWorkOut(who);
    }
    StatusWeaponSkill(who);
    who = StatusEnemyAbilities(who);
    StatusFindEquipment(who);
    at = StatusWeaponBonuses(who);
    who = StatusLimitAbilities(at.x);
    StatusAttackValues(who);
    wr8(actor_critical + who, weapon_byte(WEAPON_CRITICAL));
    wr8(actor_ailment_chance + who, weapon_byte(WEAPON_AILMENT_CHANCE));
    StatusEnemyElements(who);
    set8(actor_guarded_ailments + 1 + who, ENEMY_GUARD);
    a = StatusLimitDefence(who);
    return (struct r_a16_x16_y16){ a, who, at.y };
}

/*
 * @routine C0:45D6 StatusActorSetWeapon
 * WHAT IT DOES: Gives a boss another weapon and works out its values with it.
 * HOW: The number is kept in two places, $E1E3 and $E1E8; the boss's routine reads the first.
 * WAITS: no.
 * Entry: the weapon and the actor record. Exit: nothing.
 */
void StatusActorSetWeapon(u8 weapon, u16 actor)
{
    u16 who = StatusBeginActor(actor);

    wr8(actor_weapon_in_hand + who, weapon);
    wr8(actor_first_weapon + who, weapon);
    (void)StatusBossWorkOut(who);
}

/*
 * @routine C0:45E6 StatusBossWorkOut
 * WHAT IT DOES: Works out the values of a boss, whose weapons stand in a table of their own.
 * HOW: The abilities come from the enemy table. The weapon's 7 bytes are: what it is made against, elements,
 * hit percentage, attack, to which the strength is added, ailments (2) and their chance. The skill level is
 * also the charge of every blow.
 * WAITS: no.
 * Entry: the record's offset. Exit: A as the limits leave it, X and Y, the offset.
 */
struct r_a16_x16_y16 StatusBossWorkOut(u16 who)
{
    u16 weapon, a;
    u8 attack, skill;

    who = StatusActorTellKind(who).x;
    who = StatusEnemyAbilities(who);
    StatusFindEquipment(who);
    who = StatusLimitAbilities(who);
    StatusEnemyElements(who);
    set8(actor_guarded_ailments + 1 + who, ENEMY_GUARD);

    wr8(WRMPYA, rd8(actor_weapon_in_hand + who));
    wr8(WRMPYB, BOSS_WEAPON_SIZE);
    weapon = rd16(RDMPYL);
    wr16(actor_weapon_ailments + who, rd16(boss_weapon_ailments + weapon));
    wr16(actor_weapon_against + who, rd16(boss_weapon_elements + weapon));
    wr8(actor_hit_percent + who, rd8(boss_weapon_hit + weapon));
    attack = rd8(boss_weapon_attack + weapon);
    attack = (u8)(attack + rd8(actor_strength + who));
    wr8(actor_attack + who, attack);
    wr8(actor_ailment_chance + who, rd8(boss_weapon_ailment_chance + weapon));
    skill = rd8(actor_weapon_skills + who);
    wr8(actor_weapon_skill + who, skill);
    wr8(actor_charge + who, skill);
    a = StatusLimitDefence(who);
    return (struct r_a16_x16_y16){ a, who, who };
}

/* The rest of telling the kinds of actors apart; `kind` is the actor's kind times 16. */
static struct r_a16_x16 tell_kind(u16 kind)
{
    u8 sound = rd8(object_kinds + 15 + kind);
    u16 who = rd16(update_actor);
    struct r_a16_x16 done = { kind, who };
    u8 name;

    wr8(actor_blow_sound + who, sound);
    wr8(actor_marks + who, rd8(actor_marks + who) & 0x0E);
    name = rd8(actor_name + who);
    if (name & NAME_HERO) {
        if (rd8(actor_name + who) >= NAME_AFTER_HEROES) {
            set8(actor_marks + who, IS_OTHER);
            return done;
        }
        set8(actor_marks + who, IS_HERO);
        wr8(actor_extra_force + who, rd8(hero_extra_force));
        return done;
    }
    if (name == 0x2E || name == 0x3F || name == 0x20) {
        set8(actor_marks + who, IS_SPECIAL);
        return done;
    }
    wr8(actor_extra_force + who, rd8(enemy_extra_force));
    name = rd8(actor_name + who);
    if (name >= NAME_FIRST_BOSS) {
        set8(actor_marks + who, IS_BOSS);
    } else if (name >= NAME_FIRST_WAITING) {
        set8(actor_marks + who, WAITS_FOR_SPELL);
        wr8(actor_condition_now + who, 0x20);
    }
    return done;
}

/*
 * @routine C0:47DD StatusActorTellKind
 * WHAT IT DOES: Finds out what kind of actor this is, and notes it in the marks at $E1FB.
 * HOW: The sound of its blows is the last of 16 bytes in a table by its kind. Of the marks bits 1 to 3 stay.
 * By its name number: $80 to $82 are the characters, above that others without values; $20, $2E and $3F are
 * special; $55 and $56 wait for a spell and get ailment bit 5; from $57 on they are bosses. The extra force
 * of characters is at $CFFC, that of the rest at $CFFB; the three special ones get none. Entered with a
 * 16-bit A it reads the kind as a word and throws the high byte away: the same result.
 * WAITS: no.
 * Entry: the record's offset. Exit: A, whose high byte is that of the kind times 16 (the low byte means
 * nothing), and X, the offset.
 */
struct r_a16_x16 StatusActorTellKind(u16 who)
{
    return tell_kind((u16)(rd8(member_kind + who) << 4));
}

struct r_a16_x16 StatusActorTellKind_a16(u16 who)
{
    return tell_kind((u16)((rd16(member_kind + who) & 0xFF) << 4));
}
