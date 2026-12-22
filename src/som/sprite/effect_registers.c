/* Spell effects: values for the picture registers, kept in a list until the vertical blank.
 *
 * A change is a node of 4 bytes: +0 the register, counted from $2100, +1 the next node as an
 * offset in the block (0 for none), +2 the value, 16 bits. A free node has the address of the
 * next free one in +0. There are two lists. Each has a head shaped like a node, so that the
 * first node's offset is at head + 1, and behind the head the address of the last node.
 *
 * What was sent is noted in the shadow, $60 bytes: a byte for each register from 0 on, and from
 * $40 on the 16-bit values of the registers that are written twice.
 */
#include "som.h"

enum { NODES = 64, NODE_SIZE = 4, SHADOW_SIZE = 0x60, DARK = 0x80 };

/* The table at DC:FC8E tells what a register's high byte is for: 0 nothing, 1 it goes to the
   next register, else it goes to the same one, and the number is the value's place in the
   shadow. */
enum { ONE_BYTE = 0, REGISTER_PAIR = 1 };

/* Finds the node behind `node`. Says whether there is one. */
static bool next_node(u16 node, u16 *next)
{
    u16 offset = rd16(record_head + 1 + node) & 0x00FF;

    if (offset == 0) {
        return false;
    }
    *next = (u16)(offset + rd16(register_nodes));
    return true;
}

/* Puts a node at the front of the free ones. */
static void free_node(u16 node)
{
    wr16(record_head + node, rd16(register_node_free));
    wr16(register_node_free, node);
}

/* Writes a list's values to the registers. Hands back the last register, or `last`. */
static u16 send_list(u16 node, u16 last)
{
    u16 number, value, offset;
    u8 low, kind;

    while ((offset = rd16(record_head + 1 + node) & 0x00FF) != 0) {
        node = (u16)(offset + rd16(register_nodes));
        number = rd16(record_head + node) & 0x00FF;
        value = rd16(record_head + 2 + node);
        low = LO(value);
        if (number == 0) {
            wr8(record_head + rd16(register_shadow), low);
            low |= DARK;
        }
        wr8(INIDISP + number, low);
        kind = rd8(register_high_places + number);
        if (kind == REGISTER_PAIR) {
            wr8(INIDISP + number + 1u, HI(value));
        } else if (kind != ONE_BYTE) {
            wr8(INIDISP + number, HI(value));
        }
        last = number;
    }
    return last;
}

/* Notes a node's value in the shadow. */
static void note_value(u32 shadow, u16 node)
{
    u16 number = rd16(record_head + node) & 0x00FF;
    u16 value = rd16(record_head + 2 + node);
    u16 wide;
    u8 kind, low;

    wr8(shadow + number, LO(value));
    kind = rd8(register_high_places + number);
    if (kind == REGISTER_PAIR) {
        wr8(shadow + number + 1, HI(value));
    } else if (kind != ONE_BYTE) {
        low = rd8(shadow + number);
        wide = rd16(register_high_places + number) & 0x00FF;
        wr16(shadow + wide, W(HI(value), low));
    }
}

/*
 * @routine C1:43F1 EffectRegistersOpen
 * WHAT IT DOES: Takes the memory for the shadow and the nodes, and empties both lists.
 * HOW: The shadow starts with full brightness, $30 at $2130 and $E0 at $2132 (no colour added).
 * The nodes are chained one after the other; the first is left out, as offset 0 means none.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectRegistersOpen(void)
{
    u16 shadow = EffectMemoryTakeFilled(0, SHADOW_SIZE);
    u16 block, node, left;

    wr16(register_shadow, shadow);
    wr8(record_head + shadow, 0x0F);
    wr8(shadow_blend_select + shadow, 0x30);
    wr8(shadow_blend_colour + shadow, 0xE0);
    block = EffectMemoryTake(NODES * NODE_SIZE);
    wr16(register_nodes, block);
    node = (u16)(block + NODE_SIZE);
    wr16(register_node_free, node);
    for (left = NODES - 2; left != 0; left--) {
        wr16(record_head + node, (u16)(node + NODE_SIZE));
        node = (u16)(node + NODE_SIZE);
    }
    wr16(record_head + node, 0);
    wr16(register_list_once, 0);
    wr16(register_list_once_last, PTR(register_list_once));
    wr16(register_list_steady, 0);
    wr16(register_list_steady_last, PTR(register_list_steady));
}

/*
 * @routine C1:445D EffectRegistersReset
 * WHAT IT DOES: Was to give 38 picture registers their starting values; nothing calls it.
 * HOW: Pairs of register and value at DC:FCC2, each put on the list. A lack of nodes is not
 * looked for.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectRegistersReset(void)
{
    enum { STARTING_VALUES = 0xDCFCC2, PAIRS = 38 };
    u32 pair = STARTING_VALUES;
    u16 node;
    u8 left;

    for (left = PAIRS; left != 0; left--) {
        node = EffectRegisterTake(rd8(pair));
        wr8(record_head + 2 + node, rd8(pair + 1));
        wr8(record_head + 3 + node, 0);
        EffectRegisterAdd(node);
        pair += 2;
    }
}

/*
 * @routine C1:44A1 EffectRegistersShadow
 * WHAT IT DOES: Tells where the values are that the picture registers have now.
 * HOW: Reads the shadow's address.
 * WAITS: no.
 * Entry: nothing. Exit: the address.
 */
u16 EffectRegistersShadow(void)
{
    return rd16(register_shadow);
}

/*
 * @routine C1:44B3 EffectRegisterTake
 * WHAT IT DOES: Takes a node for a change to a picture register.
 * HOW: The first of the free ones. It is given the value that the register has now, from the
 * shadow, so that the caller may change one byte of it.
 * WAITS: no.
 * Entry: the register, counted from $2100. Exit: the node, or 0 if none is free.
 */
u16 EffectRegisterTake(u8 number)
{
    u16 node = rd16(register_node_free);
    u16 place;

    if (node == 0) {
        return 0;
    }
    wr16(register_node_free, rd16(record_head + node));
    wr16(record_head + node, number);
    place = rd16(register_high_places + number) & 0x00FF;
    if (place == ONE_BYTE || place == REGISTER_PAIR) {
        place = number;
    }
    place = (u16)(place + rd16(register_shadow));
    wr16(record_head + 2 + node, rd16(record_head + place));
    return node;
}

/*
 * @routine C1:44F7 EffectRegisterGive
 * WHAT IT DOES: Was to give a node back unused; nothing calls it.
 * HOW: Puts it at the front of the free ones.
 * WAITS: no.
 * Entry: the node, or 0 for none. Exit: nothing.
 */
void EffectRegisterGive(u16 node)
{
    if (node != 0) {
        free_node(node);
    }
}

/*
 * @routine C1:4514 EffectRegisterAdd
 * WHAT IT DOES: Puts a change to a register on the list for the next vertical blank.
 * HOW: Links it behind the last node.
 * WAITS: no.
 * Entry: the node, or 0 for none. Exit: nothing.
 */
void EffectRegisterAdd(u16 node)
{
    u16 offset, last;

    if (node == 0) {
        return;
    }
    offset = (u16)(node - rd16(register_nodes));
    last = rd16(register_list_once_last);
    wr8(record_head + 1 + last, LO(offset));
    wr8(record_head + 1 + node, 0);
    wr16(register_list_once_last, node);
}

/*
 * @routine C1:453C EffectRegistersSend
 * WHAT IT DOES: Writes both lists' values to the picture registers, in the vertical blank.
 * HOW: The low byte first, then the high one to the next register or to the same one. The
 * brightness is noted in the shadow and written with the screen still dark.
 * WAITS: no.
 * Entry: X, handed back if there is nothing to write. Exit: the last register written.
 */
u16 EffectRegistersSend(u16 given)
{
    u16 last = send_list(PTR(register_list_steady), given);

    return send_list(PTR(register_list_once), last);
}

/*
 * @routine C1:45E0 EffectRegistersNote
 * WHAT IT DOES: Notes in the shadow what was sent, and empties the second list.
 * HOW: The first list stays as it is and is sent again every time; nothing in the game puts
 * anything on it. The second list's nodes are freed one by one, each once the next is known.
 * WAITS: no.
 * Entry: X, not used. Exit: only A's high byte: that of the second list's address.
 */
u16 EffectRegistersNote(u16 given)
{
    u32 shadow = record_head + rd16(register_shadow);
    u16 node = PTR(register_list_steady);
    u16 next;

    (void)given;
    while (next_node(node, &next)) {
        node = next;
        note_value(shadow, node);
    }
    node = PTR(register_list_once);
    while (next_node(node, &next)) {
        if (node != PTR(register_list_once)) {
            free_node(node);
        }
        node = next;
        note_value(shadow, node);
    }
    if (node != PTR(register_list_once)) {
        free_node(node);
    }
    wr16(register_list_once, 0);
    wr16(register_list_once_last, PTR(register_list_once));
    return PTR(register_list_once);
}
