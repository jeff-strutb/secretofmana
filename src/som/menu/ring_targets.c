/* Whom a spell or an item goes to: the list of possible targets and the choice among them.
   $1812 to $1816 hold the records of up to three targets, 0 for none, and $1818 says whether all of them
   can be meant at once. $1822 is the address of the entry now chosen. */
#include "som.h"

enum { ALL_AT_ONCE = 0xFFFF, NOT_AT_ONCE = 0xFFFE };
/* $1842: at whom the spell or item can go. */
enum { AT_ALL = 1, AT_ONE_KIND = 0x20, AT_SWORD_BEARER = 0x40, AT_ENEMIES = 0x80 };
enum { RECORD_BOY = 0xE000, RECORD_ENEMIES = 0xE600, RECORD_SIZE = 0x200 };
enum { LIST = 0x1812, LIST_ALL = 0x1818, LIST_END = 0x181A };
enum { RING_ITEMS = 0, RING_MAGIC = 1 };
enum { MEDICAL_HERB = 4, CUP_OF_WISHES = 5, SPELL_FOR_THE_FALLEN = 0x21 };
enum { AILMENTS_HERB_HEALS = 0x73FC, DEAD = 0x80 };
enum { WRITE_CAPTION = 4 };                 /* bit of $1802 */
enum { PICKING_TARGET = 0x20 };             /* bit of $1803 */
/* The pad's high byte. */
enum { PAD_CHOOSE = 0x80, PAD_BACK = 0x40, PAD_LEFT_UP = 0x0A, PAD_RIGHT_DOWN = 0x05, PAD_ANY = 0x8F };

/*
 * @routine D0:DA60 RingListTargets
 * WHAT IT DOES: Makes the list of those a spell or an item can go to.
 * HOW: Looks at the three characters or at the three enemies. With a single target there is no choice of
 * all at once.
 * WAITS: no.
 * Entry: nothing. Exit: how many there are, and whether there is none; two registers as they are left.
 */
struct r_a16_x8_y16_z RingListTargets(void)
{
    wr16(ring_target_all, rd8(target_kind) & AT_ALL ? ALL_AT_ONCE : NOT_AT_ONCE);
    u16 first = rd8(target_kind) & AT_ENEMIES ? RECORD_ENEMIES : RECORD_BOY;
    wr16(ring_target_count, 0);

    struct r_x16_y16 next = { first, LIST };
    for (int i = 0; i < 3; i++) {
        next = RingAddTarget(next.x, next.y);
    }

    u16 count = rd16(ring_target_count) & 0xFF;
    if (count == 1) {
        wr16(ring_target_all, NOT_AT_ONCE);
    }
    return (struct r_a16_x8_y16_z){ count, LO(next.x), next.y, count == 0 };
}

/* Whether one who is in play and on the screen can be a target. */
static bool is_target(u16 record)
{
    enum { ONE_KIND = 0xEA, KIND_ALWAYS_A = 0x54, KIND_ALWAYS_B = 0x55 };

    if (record >= RECORD_ENEMIES) {
        bool special = false;
        if (rd8(target_kind) & AT_ENEMIES) {
            special = (rd8(actor_kind + record) & 0x80) != 0;
        } else {
            special = true;
        }
        if (special) {
            if (!(rd8(target_kind) & AT_ONE_KIND)) {
                return false;
            }
            return rd8(actor_kind + record) == ONE_KIND;
        }
    } else {
        if (rd8(target_kind) & AT_SWORD_BEARER) {
            if (record != RECORD_BOY) {
                return false;
            }
            if ((rd8(weapon_kinds_owned + 1) & 0xC0) != 0x40) {
                return false;
            }
        }
        u8 ring = rd8(ring_kind);
        bool for_the_fallen = false;
        if (ring == RING_ITEMS) {
            u8 item = rd8(menu_action_what);
            if (item == MEDICAL_HERB) {
                return (rd16(actor_condition + record) & AILMENTS_HERB_HEALS) != 0;
            }
            for_the_fallen = item == CUP_OF_WISHES;
        } else if (ring == RING_MAGIC) {
            for_the_fallen = rd8(ring_spell) == SPELL_FOR_THE_FALLEN;
        }
        if (for_the_fallen) {
            return (rd8(actor_condition + 1 + record) & DEAD) != 0;
        }
    }

    u8 kind = rd8(actor_kind + record);
    if (kind == KIND_ALWAYS_A || kind == KIND_ALWAYS_B) {
        return true;
    }
    return !(rd8(actor_condition + 1 + record) & DEAD);
}

/*
 * @routine D0:DAA1 RingAddTarget
 * WHAT IT DOES: Puts a character or an enemy into the list of targets if he can be one.
 * HOW: He must be in play and well on the screen. The medical herb needs an ailment it heals, the cup of
 * wishes and spell $21 one who has fallen, all else one who has not. Bit 6 of $1842 allows only the boy,
 * and only while the weapon at $CC55 is his. An enemy of a kind from $80 on can be a target only with bit
 * 5, and then only kind $EA. The kinds $54 and $55 can be targets even when marked as dead.
 * WAITS: no.
 * Entry: the record, the place in the list. Exit: the next of both.
 */
struct r_x16_y16 RingAddTarget(u16 record, u16 entry)
{
    struct r_x16_y16 next = { (u16)(record + RECORD_SIZE), (u16)(entry + 2) };

    wr16(PTR(at_pointer) + entry, 0);
    u16 column = rd16(at_pointer + 32 + record);
    if (column < 0x08 || column >= 0xF8) {
        return next;
    }
    if (rd16(actor_screen_y + record) >= 0xD8) {
        return next;
    }
    if (rd8(at_pointer + record) != 1) {
        return next;
    }
    if (is_target(record)) {
        (void)inc8(ring_target_count);
        wr16(PTR(at_pointer) + entry, record);
    }
    return next;
}

/*
 * @routine D0:DB58 RingChooseTarget
 * WHAT IT DOES: Lets the player choose a target from the list.
 * HOW: Begins with the character whose ring it is, if he can be one, else with the first in the list.
 * Waits until the button that opened the choice is up, then goes on into the loop for the pad.
 * WAITS: for the vertical blank, until a choice is made or called off.
 * Entry: a value handed on. Exit: whether one was chosen ($1822 is where it stands in the list); two
 * registers as they are left.
 */
struct r_x8_y16_z RingChooseTarget(u16 y)
{
    RingSoundAccept_a16x16();
    RingHideSprites();

    u16 start = 0;
    if (!(rd8(target_kind) & AT_ENEMIES)) {
        u8 own = (u8)(rd8(ring_character) << 1);
        if (rd16(ring_motion + own) != 0) {
            start = (u16)(LIST + own);
        }
    }
    if (start == 0) {
        if (rd16(ring_motion) != 0) {
            start = LIST;
        } else if (rd16(ring_step) != 0) {
            start = LIST + 2;
        } else {
            start = LIST + 4;
        }
    }
    wr16(ring_scratch, start);
    wr16(ring_owner_record, start);
    wr16(ring_opener_record, 0);
    struct r_a16_y8 marked = RingNextTarget(y);
    set8(ring_pick_flags, PICKING_TARGET);
    set8(ring_flags, WRITE_CAPTION);

    u16 pad = W(HI(marked.a), WRITE_CAPTION);
    y = marked.y;
    do {
        y = RingFrameFar_x16(pad, LO(y));
        y = RingMarkTargets(y).y;
        pad = rd16(ring_pad);
    } while (pad & 0x8000);

    struct r_a16_x8_y16_z end = RingTargetButtons(pad, y);
    return (struct r_x8_y16_z){ end.x, end.y, end.z };
}

/*
 * @routine D0:DBB5 RingTargetButtons
 * WHAT IT DOES: One frame of the choice of a target: takes it, calls it off, or goes to the next one.
 * HOW: The choice ends with bit 5 of $1803 clear. Called off, the ring flies in again first. Up and left
 * go back in the list, down and right go on; then the routines behind wait until the pad is let go and
 * come back here.
 * WAITS: for the vertical blank, until a choice is made or called off.
 * Entry: a word of which the high byte is handed on, a value handed on. Exit: whether one was chosen; the
 * low byte of the word is then 0; two registers as they are left.
 */
struct r_a16_x8_y16_z RingTargetButtons(u16 rest, u16 y)
{
    y = RingFrameFar_x16(rest, LO(y));
    struct r_a16_x8_y16 frame = RingMarkTargets(y);

    u8 pad = rd8(ring_pad_high);
    if (pad & PAD_BACK) {
        clear8(ring_pick_flags, PICKING_TARGET);
        frame = RingMakeAndSettle();
        return (struct r_a16_x8_y16_z){ frame.a, frame.x, frame.y, false };
    }
    if (pad & PAD_CHOOSE) {
        clear8(ring_pick_flags, PICKING_TARGET);
        return (struct r_a16_x8_y16_z){ W(HI(frame.a), 0), frame.x, frame.y, true };
    }

    pad = rd8(ring_pad_high);
    u16 step;
    if (pad & PAD_LEFT_UP) {
        step = (u16)-2;
    } else if (pad & PAD_RIGHT_DOWN) {
        step = 2;
    } else {
        return RingTargetAgain(W(HI(frame.a), pad), frame.y);
    }
    RingSoundTarget();
    set8(ring_flags, WRITE_CAPTION);
    wr16(ring_opener_record, step);
    struct r_a16_y8 marked = RingNextTarget(frame.y);
    return RingTargetWaitUp(marked.a, marked.y);
}

/*
 * @routine D0:DC02 RingTargetWaitUp
 * WHAT IT DOES: Waits until the pad is let go and goes back to the choice of a target.
 * HOW: Goes on marking the target in each frame. The button that calls the choice off does not hold it up.
 * WAITS: for the vertical blank, until the pad is let go, and then as the choice does.
 * Entry: a word of which the high byte is handed on, a value handed on. Exit: as the choice.
 */
struct r_a16_x8_y16_z RingTargetWaitUp(u16 rest, u16 y)
{
    u8 pad;
    do {
        y = RingFrameFar_x16(rest, LO(y));
        struct r_a16_x8_y16 frame = RingMarkTargets(y);
        pad = rd8(ring_pad_high) & PAD_ANY;
        rest = W(HI(frame.a), pad);
        y = frame.y;
    } while (pad != 0);
    return RingTargetAgain(rest, y);
}

/*
 * @routine D0:DC12 RingTargetAgain
 * WHAT IT DOES: Goes back to the choice of a target for the next frame.
 * HOW: A single branch to it.
 * WAITS: as the choice does.
 * Entry: a word of which the high byte is handed on, a value handed on. Exit: as the choice.
 */
struct r_a16_x8_y16_z RingTargetAgain(u16 rest, u16 y)
{
    return RingTargetButtons(rest, y);
}

/*
 * @routine D0:DC14 RingNextTarget
 * WHAT IT DOES: Goes to the next target in the list, or the one before, and marks it.
 * HOW: The list is a ring of four entries, the last one for all at once; empty ones are passed over. The
 * step at $1840 is 2, -2, or 0 for the first time. Coming back to an empty entry where the choice began,
 * the original would go into the wait with the wrong return address on the stack; the choice begins at an
 * entry that is not empty, so it never does.
 * WAITS: no.
 * Entry: a value handed on. Exit: what the marking leaves.
 */
struct r_a16_y8 RingNextTarget(u16 y)
{
    for (;;) {
        u16 step = rd16(ring_opener_record);
        u16 place = (u16)(step + rd16(ring_scratch));
        if (place >= LIST_END) {
            place = LIST;
        } else if (place < LIST) {
            place = LIST_ALL;
        }
        wr16(ring_scratch, place);
        u16 target = rd16(DP(at_pointer, place));
        if (target == 0) {
            place = rd16(ring_scratch);
            if (place == rd16(ring_owner_record)) {
                struct r_a16_x8_y16_z end = RingTargetWaitUp(place, y);
                return (struct r_a16_y8){ end.a, LO(end.y) };
            }
        } else if (target != NOT_AT_ONCE) {
            break;
        }
    }
    struct r_a16_x8_y16 marked = RingMarkTargets(y);
    return (struct r_a16_y8){ marked.a, LO(marked.y) };
}

/*
 * @routine D0:DC44 RingMarkTargets
 * WHAT IT DOES: Shows the mark at the chosen target, or at all of them.
 * HOW: Takes the three marks off the screen first. For all at once they are shown in every other frame;
 * $181E counts 0 and 1.
 * WAITS: no.
 * Entry: a value handed on. Exit: the last mark's word or 0; two registers as they are left.
 */
struct r_a16_x8_y16 RingMarkTargets(u16 y)
{
    wr16(ring_sprite_next, PTR(ring_mark_sprite_boy));
    RingHideMarks();

    u16 place = rd16(ring_scratch);
    if (rd16(DP(at_pointer, place)) == ALL_AT_ONCE) {
        u16 blink = (u16)(rd16(ring_radius) + 1);
        if (blink >= 2) {
            wr16(ring_radius, 0);
            return (struct r_a16_x8_y16){ 0, LO(place), y };
        }
        wr16(ring_radius, blink);
        struct r_a16_x16_y16 next = RingMarkTarget(LIST, y);
        next = RingMarkTarget(next.x, next.y);
        place = next.x;
        y = next.y;
    }
    struct r_a16_x16_y16 last = RingMarkTarget(place, y);
    return (struct r_a16_x8_y16){ last.a, LO(last.x), last.y };
}

/*
 * @routine D0:DC74 RingMarkTarget
 * WHAT IT DOES: Puts the mark's sprite beside one target.
 * HOW: Above its head, four dots to the right; near the right edge the mark is turned round and stands on
 * the left. $1832 is where the next sprite goes.
 * WAITS: no.
 * Entry: the place in the list, a value handed on. Exit: the sprite's second word, or 0 without a target;
 * the next place in the list; the mark's tile, or the value handed on.
 */
struct r_a16_x16_y16 RingMarkTarget(u16 place, u16 y)
{
    enum { MARK = 0x0120, MARK_TURNED = 0x4120, MARK_COLORS = 1 };

    u16 word = rd16(DP(at_pointer, place));
    if (word != 0) {
        u16 record = word;
        u8 line = (u8)(rd8(actor_screen_y + record) - 0x16);
        line = (u8)(line - rd8(pads_held + 3 + record));
        u8 column = (u8)(rd8(at_pointer + 32 + record) + 4);
        y = MARK;
        if (column >= 0xF0) {
            column = (u8)(column - 0x18);
            y = MARK_TURNED;
        }
        u16 sprite = rd16(ring_sprite_next);
        wr16(DP(at_pointer, sprite), W(line, column));
        sprite = (u16)(sprite + 2);
        wr16(DP(at_pointer, sprite), RingMarkColoursFar(MARK_COLORS));
        word = (u16)(y + rd16(DP(at_pointer, sprite)));
        wr16(DP(at_pointer, sprite), word);
        wr16(ring_sprite_next, (u16)(sprite + 2));
    }
    return (struct r_a16_x16_y16){ word, (u16)(place + 2), y };
}
