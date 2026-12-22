/* One frame of the actors of this bank: each of the nine records gets its turn. */
#include "som.h"

enum {
    DIRECT_PAGE = 0x0200,
    RECORDS = 9,
    FIRST_RECORD = 0xE600,
    FIRST_PIECES = 0xF800,
    CAPPED = 0x0080,            /* distances are not kept larger than this */
    HERO_TO_THE_RIGHT = 0x80,
    HERO_BELOW = 0x40
};

/* A number with its two bytes changed over: 256 times as much for one below 256. */
static u16 swapped(u16 number)
{
    return W(LO(number), HI(number));
}

/*
 * @routine C2:01F9 ActorRunFrame
 * WHAT IT DOES: Runs all actors for one frame and lets go the spell one of them has ready.
 * HOW: If an actor left its record in $0360 and no picture pieces wait to be sent, bank C0 is asked about the
 * spell; if it answers 0, the actor's $60 is cleared and bank C1 casts it. $0360 is cleared in both cases.
 * WAITS: as the actors' routines do.
 * Entry: y, a leftover. Exit: the registers as they are left; of the first only the high byte counts.
 */
struct r_a16_x8_y8 ActorRunFrame(u16 y)
{
    struct r_x8_y16 run = ActorRunAll(y);
    struct r_a16_x8_y8 left = { 0, run.x, LO(run.y) };
    u16 caster;

    if (rd16(spell_caster) == 0) {
        return left;
    }
    left.a = rd16(tile_copies) & 0x00FF;
    if (left.a != 0) {
        return left;
    }
    left = StatusDoorPairHit(rd16(spell_caster), run.y, DIRECT_PAGE);
    left.a &= 0x00FF;
    if (left.a == 0) {
        caster = rd16(spell_caster);
        wr16(actor_effect + caster, 0);
        left = EffectDoorCastSpell(caster & 0x1FFF, left.y);
    }
    wr16(spell_caster, 0);
    return left;
}

/*
 * @routine C2:0363 ActorBarHeroes
 * WHAT IT DOES: Lets the first three actors keep the characters from walking through them.
 * HOW: Makes each one with a first byte that is not 0 the running actor and calls the routine for one.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorBarHeroes(void)
{
    u16 number;

    for (number = 0; number != 3; number++) {
        u16 self = (u16)((number << 9) + FIRST_RECORD);

        wr16(actor_now, self);
        if ((rd16(actor_in_use + self) & 0x00FF) != 0) {
            ActorStopHeroes(self);
        }
    }
}

/*
 * @routine C2:0DB2 ActorRunAll
 * WHAT IT DOES: Gives each of the nine records its turn.
 * HOW: Notes the number at $56, against which actors compare theirs; when it is 0 the turning layer's
 * table is copied first. The list of picture pieces to send is emptied.
 * WAITS: as the actors' routines do.
 * Entry: y, a leftover. Exit: leftovers.
 */
struct r_x8_y16 ActorRunAll(u16 y)
{
    u8 place;

    wr16(unread_cleared_each_frame, 0);
    place = rd8(actor_hero_distances + 6);
    wr8(actor_place_now, place);
    if (place == 0) {
        y = ActorCopyLineTable();
    }
    wr8(tile_copies, 0);
    return ActorTakeTurn(0, y);
}

/*
 * @routine C2:0DC7 ActorTakeTurn
 * WHAT IT DOES: The turn of one record, then those of the ones after it.
 * HOW: A record in use becomes the running actor: its number goes to $028B, its address to $0287, the address
 * of its picture pieces to $0289. Without flag $4000 it only has a turn if the low two bits of its $99 are
 * those of $02C9. With flag $2000 (shadows and the like) its routine is run at once. Any other one that is
 * past its first state stands still while bit 0 of $CFFF or bit 6 of $1D04 is set; then the distances to
 * the characters and the blows are worked out and its routine is run.
 * WAITS: as the actor's routine does.
 * Entry: number, the record's; y, a leftover. Exit: leftovers.
 */
struct r_x8_y16 ActorTakeTurn(u16 number, u16 y)
{
    u16 self, other;
    bool gone;

    if (rd8(actor_taken + number) == 0) {
        return ActorNextTurn(number, y);
    }
    wr16(actor_now_number, number);
    self = (u16)((swapped(number) << 1) + FIRST_RECORD);
    wr16(actor_now, self);
    wr16(actor_pieces_now, (u16)((swapped(rd16(actor_now_number)) >> 1) + FIRST_PIECES));
    if ((rd16(actor_look + self) & 0x4000) == 0) {
        other = rd16(actor_look + 1 + self);
        other ^= rd16(actor_place_now);
        if ((other & 0x0003) != 0) {
            return ActorTurnOver(y, number);
        }
    }
    if ((rd16(actor_look + self) & 0x2000) == 0) {
        if (rd16(actor_state + self) != 0) {
            if ((rd16(actors_halted) & 0x0001) != 0) {
                return ActorTurnOver(y, number);
            }
            if ((rd16(text_status) & 0x0040) != 0) {
                return ActorTurnOver(y, number);
            }
        }
        y = ActorNoteDistances(self);
        y = EnemyCheckBlows(y);
        self = rd16(actor_now);
    }
    gone = ActorRunRoutine(self, y);
    return ActorEndTurn(y, gone, number);
}

/*
 * @routine C2:0E21 ActorEndTurn
 * WHAT IT DOES: What follows an actor's own routine: it is taken out of play or its picture goes on.
 * HOW: If the routine said the actor is done, the first word of the record, $8C and the mark at $0E60 are
 * cleared. If not, the animation and the layer's place are seen to.
 * WAITS: no.
 * Entry: y, a leftover; gone, what the routine said; number, the record's. Exit: leftovers.
 */
struct r_x8_y16 ActorEndTurn(u16 y, bool gone, u16 number)
{
    u16 self = rd16(actor_now);

    if (gone) {
        wr16(actor_in_use + self, 0);
        wr16(actor_every_other_frame + self, 0);
        wr8(actor_taken + number, 0);
        return ActorNextTurn(number, y);
    }
    y = ActorAfterRoutine(self, y);
    return ActorTurnOver(y, number);
}

/*
 * @routine C2:0E36 ActorTurnOver
 * WHAT IT DOES: Goes on to the next record after an actor's turn.
 * HOW: The original gets the record's number back from the stack.
 * WAITS: as the actors that follow do.
 * Entry: y, a leftover; number, the record's. Exit: leftovers.
 */
struct r_x8_y16 ActorTurnOver(u16 y, u16 number)
{
    return ActorNextTurn(number, y);
}

/*
 * @routine C2:0E39 ActorNextTurn
 * WHAT IT DOES: Gives the next record its turn, or ends after the ninth.
 * HOW: Counts up; the rest of the loop is in the routine for one record.
 * WAITS: as the actors that follow do.
 * Entry: number, the record's; y, a leftover. Exit: 9 and a leftover.
 */
struct r_x8_y16 ActorNextTurn(u16 number, u16 y)
{
    number++;
    if (number != RECORDS) {
        return ActorTakeTurn(number, y);
    }
    return (struct r_x8_y16){ RECORDS, y };
}

/*
 * @routine C2:0E42 ActorAfterRoutine
 * WHAT IT DOES: Notes the place of an actor drawn as a layer and lets the animation go on.
 * HOW: With flag 8 its place, with half its height taken off, goes to $0FB0 and $0FB2. With flag $800 it
 * has an animation.
 * WAITS: no.
 * Entry: self, the actor's record; y, a leftover. Exit: a leftover.
 */
u16 ActorAfterRoutine(u16 self, u16 y)
{
    if ((rd16(actor_look + self) & 0x0008) != 0) {
        u16 height, down;

        wr16(actor_layer_x, rd16(actor_map_x + self));
        height = rd16(actor_altitude + self) >> 1;
        height = (u16)((height ^ rd16(word_ones)) + 1);
        down = rd16(actor_map_y + self);
        wr16(actor_layer_y, (u16)(height + down));
    }
    if ((rd16(actor_look + self) & 0x0800) != 0) {
        y = ActorAnimate(self, y);
    }
    return y;
}

/*
 * @routine C2:0E6A ActorCopyLineTable
 * WHAT IT DOES: Copies the table of 77 bytes that $02CB points to, in bank C1, to $0F55.
 * HOW: Through the work RAM port. Afterwards $0FA8 is 0 and $0FAA is $30.
 * WAITS: no.
 * Entry: nothing. Exit: 77, a leftover.
 */
u16 ActorCopyLineTable(void)
{
    enum { TABLE_SIZE = 0x4D };
    u16 i;

    wr8(actor_script + 2, 0xC1);
    wr8(WMADDH, 0x00);
    wr16(WMADDL, 0x0F55);
    wr16(actor_script, rd16(tile_slot_start_table));
    for (i = 0; i != TABLE_SIZE; i++) {
        wr8(WMDATA, rd8(rd24(actor_script) + i));
    }
    wr8(tile_slots_first_end, 0);
    wr8(tile_slots_second_end, 0x30);
    return i;
}

/* A distance without its sign, no larger than $80. */
static u8 capped(u16 distance)
{
    if ((distance & 0x8000) != 0) {
        distance = (u16)-distance;
    }
    return LO(distance < CAPPED ? distance : CAPPED);
}

/*
 * @routine C2:0E9B ActorNoteDistances
 * WHAT IT DOES: Notes in an actor's record how far and in which direction each of the three characters is.
 * HOW: Three bytes a character from $50 on: the distance across, the one down, both $80 at most, and the
 * side: bit 7 the character is to the right, bit 6 it is further down.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: $600, a leftover.
 */
u16 ActorNoteDistances(u16 self)
{
    u16 hero;

    wr16(actor_hero_distances + 2 + self, 0);
    wr16(actor_hero_distances + 5 + self, 0);
    wr16(multiply_a, rd16(actor_map_x + self));
    wr16(multiply_b, rd16(actor_map_y + self));
    for (hero = 0; hero < 0x0600; hero = (u16)(hero + 0x0200)) {
        u16 distance = rd16(multiply_a);

        distance = (u16)(distance - rd16(object_x + hero));
        wr8(actor_hero_distances + self, capped(distance));
        if ((distance & 0x8000) != 0) {
            wr8(actor_hero_distances + 2 + self, HERO_TO_THE_RIGHT);
        }
        distance = rd16(multiply_b);
        distance = (u16)(distance - rd16(object_y + hero));
        wr8(actor_hero_distances + 1 + self, capped(distance));
        if ((distance & 0x8000) != 0) {
            set8(actor_hero_distances + 2 + self, HERO_BELOW);
        }
        self = (u16)(self + 3);
    }
    return hero;
}

/*
 * @routine C2:0F27 EnemyCheckBlows
 * WHAT IT DOES: Finds who strikes whom around the running actor and settles what follows.
 * HOW: Looks first for a character it strikes, then for one that strikes it, and asks bank C0 for the
 * outcome: 1 a routine of bank C1 is given the actor and the two numbers that came with it, 2 the actor may
 * show that it was struck. Anything else is nothing.
 * WAITS: as the routines of the other banks do.
 * Entry: y, a leftover. Exit: a leftover.
 */
u16 EnemyCheckBlows(u16 y)
{
    struct r_a8_x16_y16 struck;
    struct r_a16_x16_y16 outcome;
    u16 self, second;

    y = EnemyCheckStrikes(y);
    struck = EnemyCheckStruck(y);
    outcome = StatusDoorActorStruck(struck.a, struck.x, struck.y);
    wr16(product_low, outcome.a);
    switch (LO(outcome.a)) {
    case 1:
        wr16(multiply_a, outcome.x);
        wr16(multiply_b, outcome.y);
        self = rd16(actor_now) & 0x1FFF;
        second = rd16(multiply_a);
        return EffectShowNumber(LO(second), self, outcome.y);
    case 2:
        EnemyShowStruck();
        break;
    default:
        break;
    }
    return outcome.y;
}

/*
 * @routine C2:0F59 EnemyShowStruck
 * WHAT IT DOES: Marks the running actor as struck and lets its colours flash.
 * HOW: Only when the outcome's high byte is 8 or 9. Bits 4 to 6 of $34 are copied one place up, bit 0 is
 * set for the actor's own routine to find, and $C0 at $0100 of the record orders the colours.
 * WAITS: no.
 * Entry: nothing; $0256 is the outcome. Exit: nothing.
 */
void EnemyShowStruck(void)
{
    u8 detail = HI(rd16(product_low));

    if (detail == 8 || detail == 9) {
        u16 self = rd16(actor_now);
        u8 bits = (u8)((rd8(actor_struck_marks + self) & 0x70) << 1) | 0x01;

        set8(actor_struck_marks + self, bits);
        wr8(actor_colour_order + self, 0xC0);
    }
}

/*
 * @routine C2:0F83 ActorRunRoutine
 * WHAT IT DOES: Runs an actor's state routine.
 * HOW: Counts up its two frame counters, $96 and $AD, and jumps through the address at $8E of the record.
 * WAITS: as the actor's routine does.
 * Entry: self, the actor's record; y, a leftover. Exit: true if the actor is done with.
 */
bool ActorRunRoutine(u16 self, u16 y)
{
    (void)inc16(actor_frames + self);
    (void)inc16(actor_rested + self);
    wr16(actor_script, rd16(actor_routine + self));
    return ActorStateRoutineJump(rd16(actor_script), self, y);
}
