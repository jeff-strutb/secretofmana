/* Whose ring menu it is: finding the character it opens for, and the next one. */
#include "som.h"

enum { MEMBERS = 3, RECORD_SIZE = 0x200, DEAD = 0x8000 };

/*
 * @routine C0:6986 RingNextMember
 * WHAT IT DOES: Goes on to the next character whose menu may be opened.
 * HOW: Tries the three one after the other, from the one noted at $1877 on, but
 * not the one shown now, one not in play, one who is dead, or one whom another
 * pad guides.
 * WAITS: no.
 * Entry: nothing. Exit: 1 if there is one (now at $1808) and 0 if not, the last
 * one tried, and z when there is none.
 */
struct r_a16_y16_z RingNextMember(void)
{
    wr8(ring_scratch_word, 0);
    u8 member = (u8)(rd8(ring_other_character) - 1);
    for (;;) {
        member++;
        if (member >= MEMBERS) {
            member = 0;
        }
        u8 tried = rd8(ring_scratch_word);
        inc8(ring_scratch_word);
        if (tried == MEMBERS) {
            return (struct r_a16_y16_z){ 0, member, true };
        }
        if (member == rd8(ring_character)) {
            continue;
        }
        u16 record = (u16)(member * RECORD_SIZE);
        if ((rd16(member_in_use + record) & 0xFF) != 1) {
            continue;
        }
        if (rd16(actor_condition_now + record) & DEAD) {
            continue;
        }
        u8 member_bit = (u8)(1 << member);
        if (RingDrivenCharacters() & member_bit) {
            continue;
        }
        wr8(ring_character, member);
        return (struct r_a16_y16_z){ 1, member, false };
    }
}

/*
 * @routine C0:69F0 RingFindMember
 * WHAT IT DOES: Works out whose menu opens, for whose pad and with which ring.
 * HOW: The high bytes of the two record addresses given, 0, 2 or 4, are the
 * character and the one whose pad was pressed. The ring is the one that
 * character had open last.
 * WAITS: no.
 * Entry: the two addresses at $183E and $1840. Exit: only the high byte of the
 * word means anything; the number the choice of pad left; z when the character
 * is alive.
 */
struct r_a16_y8_z RingFindMember(void)
{
    u8 member = HI(rd16(ring_owner_record));
    u8 opener = HI(rd16(ring_opener_record));
    RingNoteFirstOwner();

    u8 member_number = member == 0 ? 0 : member == 2 ? 1 : 2;
    u8 opener_number = opener == 0 ? 0 : opener == 2 ? 1 : 2;
    wr8(ring_character, member_number);
    wr8(ring_opener, opener_number);
    u8 left = RingPickOther(member, opener);
    RingFindPad((u8)(1 << opener_number));

    u16 shown = rd16(ring_character) & 0xFF;
    wr8(ring_kind, rd8(ring_remembered + shown));
    struct r_a16_z state = RingMemberDead();
    return (struct r_a16_y8_z){ state.a, left, state.z };
}

/*
 * @routine C0:6A41 RingMemberDead
 * WHAT IT DOES: Notes where the numbers of the menu's character lie, and tells
 * whether he is dead.
 * HOW: The address is $E180 and $200 for each character. Death is the top bit
 * of the status word 16 bytes on.
 * WAITS: no.
 * Entry: the character's number at $1808. Exit: the top bit of the status
 * word, and z when it is clear.
 */
struct r_a16_z RingMemberDead(void)
{
    enum { NUMBERS = 0xE180 };

    u16 numbers = (u16)(NUMBERS + (rd16(ring_character) & 0xFF) * RECORD_SIZE);
    wr16(ring_record, numbers);
    u16 dead = rd16(at_pointer + 16 + numbers) & DEAD;
    return (struct r_a16_z){ dead, dead == 0 };
}
