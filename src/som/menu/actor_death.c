/* The end of an actor: the reward for it, and what it leaves behind. */
#include "som.h"

enum {
    ENDS_FIGHT = 0x40,          /* $E1FB: the fight is over when this one dies */
    FIGHT_OVER = 0x80,          /* $0380 */
    NOBODY = 0xFF,
    NO_KILLER = 0x0F,
    ACTORS = 6
};

/*
 * @routine C0:4177 StatusEnemyBeaten
 * WHAT IT DOES: Deals with a beaten enemy when the actor code asks for it: reward, chest, clean table.
 * HOW: Takes the actor as both of the pair, clears the message queue, gives out the reward, takes the mark
 * for the end of the fight away, and clears in the three characters the marks of who hit them.
 * WAITS: no.
 * Entry: the actor record. Exit: nothing.
 */
void StatusEnemyBeaten(u16 who)
{
    u16 y;

    (void)StatusTakePair(who, who);
    y = TextQueueReset();
    (void)StatusEnemyReward(rd16(rules_second), y);
    clear8(rules_flags, FIGHT_OVER);
    wr8(menu_actor_hit_by, 0);
    wr8(girl_hit_by, 0);
    wr8(sprite_child_hit_by, 0);
}

/*
 * @routine C0:4203 StatusActorDies
 * WHAT IT DOES: What follows when an actor has lost its last hit point.
 * HOW: Its magic and flags are cleared and nobody aims at it any more. A plain one goes on to the reward.
 * With one whose death ends the fight, the mark for that is set, the three characters lose all ailments
 * but death and bit 9, the dead one keeps only death, and the message queue is cleared; its reward comes
 * later.
 * WAITS: no.
 * Entry: the actor record's offset. Exit: X, the offset, and Y as the last step leaves it.
 */
struct r_x16_y16 StatusActorDies(u16 who)
{
    u16 y;

    wr8(actor_shields + who, 0);
    wr8(actor_magic + who, 0);
    y = StatusForgetActor();
    if (!(rd8(actor_marks + who) & ENDS_FIGHT)) {
        return StatusEnemyReward(who, y);
    }
    set8(rules_flags, FIGHT_OVER);
    wr16(actor_condition_now, rd16(actor_condition_now) & 0x8200);
    wr16(girl_condition, rd16(girl_condition) & 0x8200);
    wr16(sprite_child_condition, rd16(sprite_child_condition) & 0x8200);
    wr16(actor_condition_now + who, 0x8000);
    y = TextQueueReset();
    return (struct r_x16_y16){ rd16(rules_second), y };
}

/* The trap in a chest, by the enemy's level and chance: a place in the table of traps. */
static u8 choose_trap(u16 who)
{
    u8 level;

    wr8(rules_scratch, StatusRandomBelow(3));
    if (rd8(actor_level + who) >= 10) {
        wr8(rules_scratch, 2);
        level = rd8(actor_level + who);
        if (level >= 15) {
            (void)inc8(rules_scratch);
        }
        if (level >= 25) {
            (void)inc8(rules_scratch);
        }
        if (level >= 30) {
            (void)inc8(rules_scratch);
        }
        if (level >= 36) {
            (void)inc8(rules_scratch);
            if (LO(StatusRandom()) < 0x20) {
                (void)inc8(rules_scratch);
            }
        }
    }
    return rd8(chest_trap_table + rd8(rules_scratch));
}

/*
 * @routine C0:4247 StatusEnemyReward
 * WHAT IT DOES: Gives the reward for an enemy and settles whether it leaves a chest.
 * HOW: If one of the three characters did it, weapon skill, experience and money are given. A character, a
 * boss or a kind with bit 0 set leaves nothing. Any other enemy is dead now and takes the kind of a chest,
 * $F9 and up by bits 1 to 4 of $E1CA. The chest stays if bit 6 of its chance ($E1CE) is set or the low six
 * bits reach a random number from 1 to 64; with bit 7 the low byte of the hit points goes from 0 to $FF.
 * What the chest does when opened is given with the enemy ($E1CF), or it is a trap chosen by level: up to
 * level 9 one of the first three, above that a worse one with each step.
 * WAITS: no.
 * Entry: the actor record's offset, and Y, handed through. Exit: X, the offset, and Y as the last step
 * leaves it.
 */
struct r_x16_y16 StatusEnemyReward(u16 who, u16 y)
{
    struct r_a16_x16_y16 done;
    u8 killer = rd8(actor_killer + who);
    u8 chance, trap;

    if (killer < 3) {
        wr8(rules_first_number, killer);
        wr8(rules_first + 1, (u8)(killer << 1));
        y = StatusSkillForAll(who, rd16(rules_first));
        y = StatusExperienceForAll(y);
        StatusMoneyFromEnemy();
        who = rd16(rules_second);
    }
    if (rd8(actor_marks + who) & 0xC1) {
        return (struct r_x16_y16){ who, y };
    }

    wr8(actor_condition_now + 1 + who, 0x80);
    wr8(actor_condition_now + who, 0);
    wr8(member_kind + who, (u8)(((rd8(actor_drop_number + who) & 0x1E) >> 1) + 0xF9));
    wr8(actor_weapon_in_hand + who, 0);
    set8(actor_changes + who, 0x07);
    done = StatusAilmentsEnforce(who, y);
    who = done.x;
    y = done.y;

    wr8(rules_scratch_third, (u8)((StatusRandom() & 0x3F) + 1));
    chance = rd8(actor_chest_chance + who);
    wr8(rules_scratch, chance);
    if (!(chance & 0x40) && (chance & 0x3F) < rd8(rules_scratch_third)) {
        return (struct r_x16_y16){ rd16(rules_second), y };
    }
    if (rd8(rules_scratch) & 0x80) {
        (void)dec8(object_hit_points + who);
    }
    wr8(actor_shields + who, 0x80);
    wr8(actor_magic + who, 0);
    trap = rd8(actor_chest_effect + who);
    if (trap != 0) {
        trap--;
    } else {
        trap = choose_trap(who);
    }
    wr8(actor_money + who, trap);
    wr8(actor_drop_number + who, rd8(actor_name + who));
    wr8(actor_level + who, 0);
    wr8(object_hit_points_most + who, 0);
    return (struct r_x16_y16){ who, y };
}

/* Clears one actor's note of another if it names the dead one. */
static void forget(u8 dead, u32 note, u32 place, u8 nobody)
{
    if (dead == rd8(note)) {
        wr8(place, nobody);
    }
}

/*
 * @routine C0:4315 StatusForgetActor
 * WHAT IT DOES: Makes all six actors forget a dead one as their target or as the one who hit them.
 * HOW: Goes through the records for its number: the two targets become $FF, the killer's place $0F. An
 * original bug: if the attacker ($E1F0) is the dead one, $FF is written to the killer's place $E1EC and
 * not to $E1F0.
 * WAITS: no.
 * Entry: nothing. Exit: Y, the last record's offset.
 */
u16 StatusForgetActor(void)
{
    u16 who;

    wr8(rules_scratch_second, 0);
    wr8(rules_scratch_second + 1, 0);
    wr8(rules_count, ACTORS);
    do {
        u8 dead = rd8(rules_second_number);

        who = rd16(rules_scratch_second);
        forget(dead, menu_actor_targets + who, menu_actor_targets + who, NOBODY);
        forget(dead, menu_actor_targets + 1 + who, menu_actor_targets + 1 + who, NOBODY);
        forget(dead, actor_killer + who, actor_killer + who, NO_KILLER);
        forget(dead, actor_attacker + who, actor_killer + who, NOBODY);
        (void)inc8(rules_scratch_second + 1);
        (void)inc8(rules_scratch_second + 1);
    } while (dec8(rules_count) != 0);
    return who;
}
