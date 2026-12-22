/* What wears off with time in an actor: ailments, magic, poison, the Mana Sword; and the players' pads. */
#include "som.h"

enum {
    RULES_PAGE = 0x0300,        /* the rules' direct page */
    DEAD = 0x80,                /* $E191 */
    IS_HERO = 0x80,             /* $E1FB */
    PARTY_CHANGED = 0x40,       /* $0380 */
    SOUND_POISON = 0x39
};

/* Counts one of the two Mana Magic timers; at its end the hero gets his own weapon back. */
static struct r_x16_y16 count_mana_magic(u32 timer, u16 who, u16 y)
{
    if (rd8(timer) != 0 && dec8(timer) == 0) {
        return StatusManaSwordEnds(who);
    }
    return (struct r_x16_y16){ who, y };
}

/*
 * @routine C0:3C19 StatusTimers
 * WHAT IT DOES: Counts everything in an actor that ends by itself.
 * HOW: $E1B9 goes down each turn. When it reaches 0 for a dead character his look becomes $F1. The fall is
 * looked at each turn, all other ailments and magic every fourth. With the first character the two
 * timers of the Mana Magic on his sword are counted too. A cure that was tried and left an ailment
 * behind is told in a message.
 * WAITS: no.
 * Entry: the actor record's offset, and Y, handed through. Exit: Y as the last step leaves it.
 */
u16 StatusTimers(u16 who, u16 y)
{
    struct r_x16_y16 at;
    u8 flags;

    if (dec8(actor_look_timer + who) == 0 && (rd8(actor_condition_now + 1 + who) & DEAD) && (rd8(actor_marks + who) & IS_HERO)) {
        set8(actor_changes + who, 0x04);
        wr8(actor_weapon_in_hand + who, 0xF1);
    }
    at = StatusFallAndDeath(who, y);
    if (rd8(actor_look_timer + at.x) & 3) {
        return at.y;
    }
    StatusTimerAilments(at.x);
    StatusTimerConfusion(at.x);
    StatusTimerBits3And4(at.x);
    StatusTimerPoison(at.x);
    at = StatusTimerMagic(at.x, at.y);
    if (rd8(rules_second_number) == 0) {
        at = count_mana_magic(mana_magic_timers + 1, at.x, at.y);
        at = count_mana_magic(mana_magic_timers, at.x, at.y);
    }
    flags = rd8(actor_shields + at.x);
    if (flags & 0x04) {
        wr8(actor_shields + at.x, flags & 0xFB);
        if (rd16(actor_condition_now + at.x) != 0) {
            at.y = TextSayRecoveryFailed();
        }
    }
    return at.y;
}

/*
 * @routine C0:3C88 StatusManaSwordEnds
 * WHAT IT DOES: The Mana Magic on the hero's sword ends: he gets the weapon back that he had before.
 * HOW: Puts the kept number back in the first character's record, works his look and values out anew and
 * says in a message that the magic has faded.
 * WAITS: no.
 * Entry: the actor record's offset. Exit: X, the offset, and Y, the message's.
 */
struct r_x16_y16 StatusManaSwordEnds(u16 who)
{
    struct r_a16_x16_y16 done;
    u16 y;

    wr8(actor_first_weapon, rd8(hero_weapon_kept));
    StatusLookSetHeldFar(who);
    set8(actor_changes + who, 0x04);
    /* Y means nothing here; the message replaces it */
    done = StatusActorUpdate(who, 0, RULES_PAGE);
    y = TextSayMagicFaded(done.x);
    return (struct r_x16_y16){ rd16(rules_second), y };
}

/*
 * @routine C0:3CA5 StatusFallAndDeath
 * WHAT IT DOES: Lets an actor get up again after a fall, and settles that one without hit points is dead.
 * HOW: Bits 0 and 1 of $E190 mean that the actor is down. While they are set $E1B4 is counted; it waits at
 * its end while a number is still to be shown. Then they are cleared, and an actor without hit points is
 * dead. One that is not down dies at once: an enemy keeps only the bits of death and of the fall, and its
 * end is dealt with; a character's act is $2F, and the party's points have changed.
 * WAITS: no.
 * Entry: the actor record's offset, and Y, handed through. Exit: X, the offset, and Y, the hit points if
 * they were looked at last.
 */
struct r_x16_y16 StatusFallAndDeath(u16 who, u16 y)
{
    bool hero;

    if (rd8(actor_condition_now + who) & 0x03) {
        if (dec8(actor_ailment_timers + 2 + who) != 0) {
            return (struct r_x16_y16){ who, y };
        }
        if (rd8(actor_show_number + who) != 0) {
            (void)inc8(actor_ailment_timers + 2 + who);
            return (struct r_x16_y16){ who, y };
        }
        wr8(actor_condition_now + who, rd8(actor_condition_now + who) & 0xFC);
        y = rd16(object_hit_points + who);
        if (y != 0) {
            return (struct r_x16_y16){ who, y };
        }
        hero = (rd8(actor_marks + who) & IS_HERO) != 0;
    } else {
        hero = (rd8(actor_marks + who) & IS_HERO) != 0;
        if (rd8(actor_condition_now + 1 + who) & DEAD) {
            return (struct r_x16_y16){ who, y };
        }
        y = rd16(object_hit_points + who);
        if (y != 0) {
            return (struct r_x16_y16){ who, y };
        }
        if (!hero) {
            wr8(actor_condition_now + 1 + who, DEAD);
            set8(actor_changes + who, 0x02);
            wr16(actor_condition_in_force + who, 0);
            wr16(actor_condition_before + who, 0);
            wr16(actor_condition_now + who, rd16(actor_condition_now + who) & 0x8003);
            return StatusActorDies(who);
        }
    }
    if (hero) {
        wr8(actor_act + who, 0x2F);
        set8(rules_flags, PARTY_CHANGED);
    }
    wr8(actor_condition_now + 1 + who, DEAD);
    return (struct r_x16_y16){ who, y };
}

/*
 * @routine C0:3D1C StatusTimerAilments
 * WHAT IT DOES: Counts the time of the ailments in bits 1 to 6 of $E190.
 * HOW: $E1B2 is their common timer; at its end bits 2 to 6 are cleared.
 * WAITS: no.
 * Entry: the actor record's offset. Exit: nothing.
 */
void StatusTimerAilments(u16 who)
{
    if ((rd8(actor_condition_now + who) & 0x7E) && dec8(actor_ailment_timers + who) == 0) {
        wr8(actor_condition_now + who, rd8(actor_condition_now + who) & 0x83);
    }
}

/*
 * @routine C0:3D31 StatusTimerConfusion
 * WHAT IT DOES: Counts the time of the ailments in bit 7 of $E190 and bit 0 of $E191; the first is the one
 * that turns a player's directions round.
 * HOW: $E1B3 is their common timer; at its end both are cleared.
 * WAITS: no.
 * Entry: the actor record's offset. Exit: nothing.
 */
void StatusTimerConfusion(u16 who)
{
    u16 conditions = rd16(actor_condition_now + who);

    if ((conditions & 0x0180) && dec8(actor_ailment_timers + 1 + who) == 0) {
        wr16(actor_condition_now + who, conditions & 0xFE7F);
    }
}

/*
 * @routine C0:3D4D StatusTimerBits3And4
 * WHAT IT DOES: Counts the time of the ailments in bits 3 and 4 of $E191.
 * HOW: $E1B5 is their common timer; at its end both are cleared.
 * WAITS: no.
 * Entry: the actor record's offset. Exit: nothing.
 */
void StatusTimerBits3And4(u16 who)
{
    u8 conditions = rd8(actor_condition_now + 1 + who);

    if ((conditions & 0x18) && dec8(actor_ailment_timers + 3 + who) == 0) {
        wr8(actor_condition_now + 1 + who, conditions & 0xE7);
    }
}

/*
 * @routine C0:3D5F StatusTimerPoison
 * WHAT IT DOES: Takes a hit point at a time from an actor with one of the ailments in bits 5 and 6 of $E191.
 * HOW: $E1B6 is their common timer. Each time one point goes, with a sound, but never the last one: at one
 * point left, or at the timer's end, the ailments are cleared.
 * WAITS: as the sound code does.
 * Entry: the actor record's offset. Exit: nothing.
 */
void StatusTimerPoison(u16 who)
{
    u16 points;

    if (!(rd8(actor_condition_now + 1 + who) & 0x60)) {
        return;
    }
    if (dec8(actor_ailment_timers + 4 + who) != 0) {
        set8(rules_flags, PARTY_CHANGED);
        points = rd16(object_hit_points + who);
        if (points > 1) {
            wr16(object_hit_points + who, (u16)(points - 1));
            StatusPlaySound(SOUND_POISON);
            return;
        }
    }
    wr8(actor_condition_now + 1 + who, rd8(actor_condition_now + 1 + who) & 0x9F);
}

/* Counts one timer of magic if one of its two bits is set; gives the bits that are left. */
static u8 count_magic(u16 who, u8 magic, u8 bits, u32 timer)
{
    if ((magic & bits) && dec8(timer + who) == 0) {
        magic = (u8)(magic & ~bits);
        wr8(actor_magic + who, magic);
    }
    return magic;
}

/*
 * @routine C0:3D91 StatusTimerMagic
 * WHAT IT DOES: Counts the time of the four kinds of magic that raise or lower an actor's values.
 * HOW: Each kind has two bits in $E1B0 and a timer. When the last of them has ended a message says that the
 * magic has faded.
 * WAITS: no.
 * Entry: the actor record's offset, and Y, handed through. Exit: X, the offset, and Y, the message's if
 * there was one.
 */
struct r_x16_y16 StatusTimerMagic(u16 who, u16 y)
{
    u8 before = rd8(actor_magic + who);
    u8 magic = count_magic(who, before, 0x03, actor_defence_magic_time);

    magic = count_magic(who, magic, 0x0C, actor_evade_magic_time);
    magic = count_magic(who, magic, 0x30, actor_hit_magic_time);
    (void)count_magic(who, magic, 0xC0, actor_attack_magic_time);
    if (before != 0 && rd8(actor_magic + who) == 0) {
        y = TextSayMagicFaded(who);
        who = rd16(rules_second);
    }
    return (struct r_x16_y16){ who, y };
}

/*
 * @routine C0:3DDC StatusLeavePlaceMark
 * WHAT IT DOES: Notices when a character has left the place that was marked for him.
 * HOW: The mark holds within 12 dots of the place in each direction. Outside of that $CF03 is cleared and
 * the character loses the flag that he has a mark.
 * WAITS: no.
 * Entry: the actor record's offset, and Y, handed through. Exit: X, the offset, and Y, the place's offset in
 * its table if there was a mark.
 */
struct r_x16_y16 StatusLeavePlaceMark(u16 who, u16 y)
{
    enum { REACH = 12 };
    u16 bound, across, down;

    if (!(rd8(actor_shields + who) & 0x20)) {
        return (struct r_x16_y16){ who, y };
    }
    y = (u8)(rd8(rules_second_number) << 2);
    bound = (u16)(rd16(marked_places + y) + REACH);
    wr16(rules_scratch, bound);
    wr16(rules_scratch_second, (u16)(bound - 2 * REACH));
    bound = (u16)(rd16(marked_places + 2 + y) + REACH);
    wr16(rules_scratch_third, bound);
    wr16(rules_scratch_fourth, (u16)(bound - 2 * REACH));

    across = rd16(object_x + who);
    down = rd16(object_y + who);
    if (across >= rd16(rules_scratch) || across < rd16(rules_scratch_second)
        || down >= rd16(rules_scratch_third) || down < rd16(rules_scratch_fourth)) {
        wr8(event_flags + 3, 0);
        wr8(actor_shields + who, rd8(actor_shields + who) & 0xDF);
    }
    return (struct r_x16_y16){ rd16(rules_second), y };
}

/*
 * @routine C0:3E35 StatusPlaceMark
 * WHAT IT DOES: Marks the place where the character of the first active player stands.
 * HOW: Takes the first of the three players who is active, finds his character from the bit 1, 2 or 4, sets
 * the character's flag and keeps his place across and down.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusPlaceMark(void)
{
    u8 player = rd8(player_hero_bits);
    u8 member;
    u16 who, place;

    if (!(player & 0x80)) {
        player = rd8(player_hero_bits + 1);
        if (!(player & 0x80)) {
            player = rd8(player_hero_bits + 2);
            if (!(player & 0x80)) {
                return;
            }
        }
    }
    member = (u8)((player & 0x0F) - 1);
    if (member == 3) {
        member = 2;
    }
    wr8(rules_scratch, member);
    who = W(member << 1, 0);
    set8(actor_shields + who, 0x20);
    place = (u8)(rd8(rules_scratch) << 2);
    wr16(marked_places + place, rd16(object_x + who));
    wr16(marked_places + 2 + place, rd16(object_y + who));
}

/*
 * @routine C0:3F28 StatusPadsTurnFar
 * WHAT IT DOES: Gives the players their controller setups, turned round for a confused character; the far
 * way in.
 * HOW: A call.
 * WAITS: no.
 * Entry: nothing. Exit: as StatusPadsTurn.
 */
struct r_a16_y16 StatusPadsTurnFar(void)
{
    return StatusPadsTurn();
}

/*
 * @routine C0:3F2C StatusPadsTurn
 * WHAT IT DOES: Gives the players their controller setups, turned round for a confused character.
 * HOW: Copies the three setups the party has chosen to where the pads are read. Then for each character
 * with the top bit of $E190 set whom a player moves, the third to the first, the two low bits of that
 * player's setup are turned over.
 * WAITS: no.
 * Entry: nothing. Exit: A's high byte 0; Y, the last player's number or the first record's offset.
 */
struct r_a16_y16 StatusPadsTurn(void)
{
    u16 y;
    u8 player;

    wr8(pad_layouts, rd8(pad_setups_chosen));
    wr8(pad_layouts + 1, rd8(pad_setups_chosen + 1));
    wr8(pad_layouts + 2, rd8(pad_setups_chosen + 2));
    wr8(rules_seed, 0);
    wr8(rules_seed + 1, 4);
    do {
        y = rd16(rules_seed);
        if (rd8(actor_condition_now + y) & 0x80) {
            player = rd8(object_player + y);
            if (player != 0) {
                player--;
                if (player == 3) {
                    player--;
                }
                y = player;
                wr8(pad_layouts + y, rd8(pad_layouts + y) ^ 3);
            }
        }
        (void)dec8(rules_seed + 1);
    } while (!(dec8(rules_seed + 1) & 0x80));
    return (struct r_a16_y16){ 0, y };
}
