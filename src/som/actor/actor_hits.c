/* Who has hit whom: the marks two actors leave in each other's records. */
#include "som.h"

enum { ACTOR_RECORDS = 0xE000, ENEMY_RECORDS = 0xE600 };

/* The two bytes of a word the other way round. */
static u16 swapped(u16 word)
{
    return (u16)(word << 8 | word >> 8);
}

/* Where a character's record of $200 bytes stands. */
static u16 hero_record(u16 hero)
{
    return (u16)((u16)(swapped(hero) << 1) + ACTOR_RECORDS);
}

/* The number of a record, counted from the first one of its kind. */
static u16 number_of(u16 record, u16 first)
{
    return swapped((u16)((u16)(record - first) >> 1));
}

/* Sets an actor's bit in another's record; `bit` is where the bit stands in the ROM table. */
static void mark(u32 place, u32 bit)
{
    u8 bits = rd8(bit);

    bits |= rd8(place);
    wr8(place, bits);
}

/*
 * @routine C2:3CAB ActorMarkHitOnHero
 * WHAT IT DOES: Notes that this enemy hits the character it looks at.
 * HOW: The enemy's bit goes into the character's $59 (hit by), the character's bit into the enemy's $5A (has
 * hit). The bits come from a table of the powers of two.
 * WAITS: no.
 * Entry: self, the enemy's record. Exit: nothing.
 */
void ActorMarkHitOnHero(u16 self)
{
    u16 hero = hero_record(rd16(actor_nearest_hero + self));

    mark(actor_hit_by + hero, bit_of_number + number_of(self, ENEMY_RECORDS));
    self = rd16(actor_now);
    mark(actor_has_hit + self, bit_of_number + number_of(hero, ACTOR_RECORDS));
}

/*
 * @routine C2:3CE8 ActorOwnerHitsHero
 * WHAT IT DOES: Looks whether the actor now running touches a character, and if so counts it as a hit by its
 * owner, once for each character.
 * HOW: The search leaves the character's number in $0224. If the owner ($B0) has that character's bit in its
 * $5A already nothing happens; else the bit is set there and the owner's bit in the character's $59.
 * WAITS: no.
 * Entry: nothing. Exit: true if a new hit was noted; with it the actor's record, or after a hit that was
 * noted before the character's number.
 */
struct r_x16_c ActorOwnerHitsHero(void)
{
    struct r_x16_y16_c touch = EnemyFindStruckHero(0);
    u16 self = touch.x;
    u16 owner;
    u16 hero;
    u8 bits;

    if (!touch.c) {
        return (struct r_x16_c){ self, false };
    }
    owner = rd16(actor_owner + self);
    hero = rd16(strike_hero);
    bits = rd8(bit_of_number + hero);
    if (bits & rd8(actor_has_hit + owner)) {
        return (struct r_x16_c){ hero, false };
    }
    mark(actor_has_hit + owner, bit_of_number + hero);
    hero = hero_record(rd16(strike_hero));
    self = rd16(actor_now);
    mark(actor_hit_by + hero, bit_of_number + number_of(rd16(actor_owner + self), ENEMY_RECORDS));
    return (struct r_x16_c){ rd16(actor_now), true };
}

/*
 * @routine C2:3F64 ActorMissileIsOver
 * WHAT IT DOES: Tells whether something an enemy has thrown is done: its owner has fallen or it hits a
 * character.
 * HOW: The owner's record is in $B0; the top bit of its $190 says it has fallen.
 * WAITS: no.
 * Entry: self, the record. Exit: true if it is done, with the owner's record if that has fallen and the
 * missile's own if it hit; else false and the missile's own.
 */
struct r_x16_c ActorMissileIsOver(u16 self)
{
    u16 owner = rd16(actor_owner + self);
    struct r_x16_c hit;

    if (rd16(actor_conditions + owner) & 0x8000) {
        return (struct r_x16_c){ owner, true };
    }
    hit = ActorOwnerHitsHero();
    if (hit.c) {
        return hit;
    }
    return (struct r_x16_c){ rd16(actor_now), false };
}
