/* What a press on the ring does: using an item, casting a spell, a setting. */
#include "som.h"

enum { RING_ITEMS = 0, RING_SETTINGS = 2, RING_WEAPONS = 3, RING_HELMETS = 4 };
/* Bits of $1803. */
enum { GEAR_CHANGED = 0x02, GEAR_RINGS = 0x08, FIRST_PICKED = 0x40 };
/* Bits of $1804. */
enum { TOLD_OFF = 0x10 };
enum { MAGIC_ROPE = 6, FLAMMIE_DRUM = 7, MOOGLE_BELT = 8, MIDGE_MALLET = 9 };
enum { ALL_OF_THEM = 0xFFFF };
enum { ENEMIES = 0x80 };                /* $1842: the targets are the enemies */
enum { LAST_ITEM_SLOT = 11, NO_ITEM = 0xFF };

/*
 * @routine C0:71A2 RingPress
 * WHAT IT DOES: Acts on the press of the button on the ring: in a shop the trade, on the item, magic and
 * settings rings what the entry stands for, on the weapon and armour rings the first or the second pick of
 * an exchange.
 * HOW: An entry whose word at $18A0 has bit 14 set is refused. The first pick is only kept, in $185C (the
 * entry) and $185D (whose it is); all else goes through the table at C0:7204 by the ring. The ring also
 * goes to $19F0 as the number of the action.
 * WAITS: as what it goes on to does.
 * Entry: a value that is handed back on some ways. Exit: what was gone on to left; `drop` when the third
 * or a later setting was opened, which ends the whole menu at once.
 */
struct r_a16_y8_drop RingPress(u8 kept)
{
    clear8(ring_pick_flags, GEAR_CHANGED);
    clear8(ring_end_flags, 0xF0);
    if (rd8(ring_menu_kind) != 0) {
        struct r_a16_y8 traded = ShopPress();
        return (struct r_a16_y8_drop){ traded.a, traded.y, false };
    }

    u8 entry = (u8)(rd8(ring_entry) << 1);
    if (rd16(ring_entry_marks + entry) & 0x4000) {
        return (struct r_a16_y8_drop){ ExchangeRefuseAloud(), kept, false };
    }
    if (rd8(ring_kind) >= RING_WEAPONS) {
        RingSoundAccept();
        if (!(rd8(ring_pick_flags) & FIRST_PICKED)) {
            set8(ring_pick_flags, FIRST_PICKED);
            wr8(first_pick, rd8(ring_entry));
            struct r_a8_x8_y8 owner = RingPickEntry();
            wr8(first_pick_owner, owner.a);
            return (struct r_a16_y8_drop){ owner.a, owner.y, false };
        }
    }

    wr8(ring_stays_open, 0);
    u8 ring = rd8(ring_kind);
    if (ring < RING_HELMETS) {
        wr8(menu_action, ring);
    }
    u8 index = (u8)(ring << 1);
    return RingPressTable(index, index, kept);
}

/*
 * @routine C0:7212 RingUseItem
 * WHAT IT DOES: Uses the chosen item: asks for whom, does it, and takes one from the pack.
 * HOW: The pack's bytes at $CC48 hold the item in the low five bits and how many in the upper three. The
 * magic rope and the flammie drum go another way. With no possible target, or when the choice of one is
 * called off, nothing is used. The moogle belt and the midge mallet are not used up.
 * WAITS: while a target is chosen.
 * Entry: a value of which the high byte is handed on, one that may be handed back. Exit: what the last
 * routine leaves.
 */
struct r_a16_y8 RingUseItem(u16 rest, u8 kept)
{
    wr8(menu_action_who, rd8(ring_character));
    u8 slot = rd8(ring_items_entry);
    u8 item = rd8(pack_items + slot) & 0x1F;
    wr8(menu_action_what, item);
    if (item == MAGIC_ROPE || item == FLAMMIE_DRUM) {
        return RingUseRopeOrDrum(W(HI(rest), item), kept);
    }

    wr8(target_kind, 0);
    struct r_a16_x8_y16_z targets = RingListTargets();
    if (targets.z) {
        return (struct r_a16_y8){ RingRefuse_a16(), LO(targets.y) };
    }
    struct r_x8_y16_z chosen = RingChooseTarget(targets.y);
    if (!chosen.z) {
        return (struct r_a16_y8){ RingCallOff(), LO(chosen.y) };
    }
    RingSoundAccept_a16x16();
    RingNoteTarget();
    u16 target = rd16(ring_scratch);
    target = rd16(DP(at_pointer, target)) & 0x0E00;
    struct r_a16_y8 used = StatusDoorEffectOnActor(rd16(menu_action_what), target);
    item = rd8(menu_action_what);
    if (item != MOOGLE_BELT && item != MIDGE_MALLET) {
        used.y = ItemCountChange(0xFF, rd8(ring_items_entry));
    }
    return used;
}

/*
 * @routine C0:7271 RingRefuse
 * WHAT IT DOES: Refuses a choice, with the sound for it.
 * HOW: The sound, then the end that leaves the ring as it was. The other width does the same.
 * WAITS: no.
 * Entry: nothing. Exit: what the end leaves.
 */
u16 RingRefuse(void)
{
    RingSoundRefuse();
    return RingCallOff();
}

u16 RingRefuse_a16(void)
{
    RingSoundRefuse_a16();
    return RingCallOff();
}

/*
 * @routine C0:7275 RingCallOff
 * WHAT IT DOES: Ends a choice without anything done.
 * HOW: Bit 4 of $1804 says so; the action waiting at $19F0 is emptied and the menu stays open.
 * WAITS: no.
 * Entry: nothing. Exit: what the emptying leaves.
 */
u16 RingCallOff(void)
{
    set8(ring_end_flags, TOLD_OFF);
    return RingClearResult();
}

/*
 * @routine C0:727F RingUseRopeOrDrum
 * WHAT IT DOES: Uses the magic rope or the flammie drum, or says why not here.
 * HOW: The place's flags at $011F allow the rope with bit 6 and the drum with bit 7. When not allowed, a
 * text is shown, the item's number and 56 on in the pointers at CA:0B82, and the use is refused. When
 * allowed, only the sound is made; the action stands at $19F0 already. Any other item is let through too.
 * WAITS: while the text is shown.
 * Entry: the item in the low byte, the high one is handed back; another value. Exit: what the last routine
 * left.
 */
struct r_a16_y8 RingUseRopeOrDrum(u16 rest, u8 kept)
{
    u8 item = rd8(menu_action_what);
    u8 allows = item == FLAMMIE_DRUM ? 0x80 : 0x40;

    if ((item != FLAMMIE_DRUM && item != MAGIC_ROPE) || (rd8(place_forbids) & allows)) {
        RingSoundAccept();
        return (struct r_a16_y8){ W(HI(rest), allows), kept };
    }
    u8 text = (u8)((rd8(menu_action_what) + 0x38) << 1);
    struct r_a16_y16 shown = RingRunTextOf(0xCA, rd16(place_name_pointers + text), kept);
    return (struct r_a16_y8){ RingRefuse_a16(), LO(shown.y) };
}

/*
 * @routine C0:72B3 RingCastSpell
 * WHAT IT DOES: Casts the chosen spell: checks the magic points and that the character is free to, asks at
 * whom, and hands the spell to the game.
 * HOW: The spell's number and cost are looked up, and the character's record at $1844 is filled in.
 * Without enough points the ring says no and stays. Without any possible target it says no and waits until
 * the button is up. When the choice is called off the ring stays.
 * WAITS: while a target is chosen; or until the button is let go.
 * Entry: a value that is handed back on some ways. Exit: what the last routine leaves.
 */
struct r_a16_y8 RingCastSpell(u8 kept)
{
    (void)RingRemember();
    wr8(ring_caption + 3, RingChosenSpell());
    struct r_a8_x16_c points = RingCheckMagicPoints();
    if (!points.c) {
        RingSoundRefuse();
        return (struct r_a16_y8){ RingClearResult(), kept };
    }
    wr8(shop_price_code, points.a);
    wr16(ring_first_place, points.x);

    struct r_a16_x8_y16_z targets = RingListTargets();
    if (targets.z) {
        RingSoundRefuse_a16();
        struct r_a16_y8 last = { targets.a, LO(targets.y) };
        do {
            last = RingFrame_a16x16(last.a, last.y);
            last.y = LO(RingMove(last.y).y);
            last.a = rd16(ring_pad) & 0x8000;
        } while (last.a != 0);
        return (struct r_a16_y8){ RingCallOff(), last.y };
    }
    struct r_x8_y16_z chosen = RingChooseTarget(targets.y);
    if (!chosen.z) {
        return (struct r_a16_y8){ RingCallOff(), LO(chosen.y) };
    }
    RingSoundAccept_a16x16();
    wr8(menu_action_what, rd8(ring_character));
    RingNoteTarget();
    u16 last_target = RingWriteSpellOrder(chosen.y);
    u16 record = (u16)((rd16(ring_character) & 3) << 9);
    struct r_a16_x8_y8 cast = StatusDoorPairHit(record, last_target, 0);
    return (struct r_a16_y8){ cast.a, cast.y };
}

/*
 * @routine C0:731F RingWriteSpellOrder
 * WHAT IT DOES: Writes down for the caster which spell it casts and at whom.
 * HOW: The order lies 16 bytes before the part of the character's record at $1844: the spell, at +6 how
 * many targets, at +7 the element's place in the ring, from +8 the targets' numbers, one to three for the
 * party and four to six for the enemies. For one target its record's address gives the number; for all,
 * those of the three at $1812 that are not zero are listed.
 * WAITS: no.
 * Entry: a value that is handed back for one target. Exit: that, or the last of the three targets.
 */
u16 RingWriteSpellOrder(u16 kept)
{
    u16 order = (u16)(rd16(ring_record) + 0xFFF0);

    wr8(at_pointer + order, rd8(ring_spell));
    wr8(at_pointer + 7 + order, rd8(ring_element));
    wr8(at_pointer + 8 + order, 0);
    wr8(at_pointer + 9 + order, 0);
    wr8(at_pointer + 10 + order, 0);
    wr8(ring_scratch_word, 0);
    u16 choice = rd16(ring_scratch);
    u8 record = rd8(DP(at_pointer + 1, choice));
    if (record != 0xFF) {
        wr8(at_pointer + 8 + order, (u8)(((record & 0x0E) >> 1) + 1));
        wr8(at_pointer + 6 + order, 1);
        return kept;
    }

    static const u32 candidates[3] = { ring_motion, ring_step, ring_spin };
    u8 number = (rd8(target_kind) & ENEMIES) ? 4 : 1;
    u16 to = order;
    u16 target = 0;
    for (int i = 0; i < 3; i++, number++) {
        target = rd16(candidates[i]);
        if (target != 0) {
            wr8(at_pointer + 8 + to, number);
            inc8(ring_scratch_word);
            to++;
        }
    }
    wr8(at_pointer + 6 + order, rd8(ring_scratch_word));
    return target;
}

/*
 * @routine C0:73AC RingCheckMagicPoints
 * WHAT IT DOES: Tests whether the character can cast: it is not busy, and has the magic points.
 * HOW: The byte at $60 of its record must be 0 or $40. The points are the girl's at $E386 or the sprite's
 * at $E586; the cost is in $1843.
 * WAITS: no.
 * Entry: nothing. Exit: true in `c` if it can; the points that are left, and where they are kept behind
 * $E200.
 */
struct r_a8_x16_c RingCheckMagicPoints(void)
{
    u16 place = (u16)(rd16(ring_record) + 0xFEE0);
    u8 busy = rd8(at_pointer + place);
    if (busy != 0 && busy != 0x40) {
        return (struct r_a8_x16_c){ busy, place, false };
    }
    place = (rd8(ring_character) & 1) ? 0x0186 : 0x0386;
    u8 points = rd8(girl_state + place);
    u8 cost = rd8(spell_cost);
    return (struct r_a8_x16_c){ (u8)(points - cost), place, points >= cost };
}

/*
 * @routine C0:73DB RingOpenSetting
 * WHAT IT DOES: Opens the chosen setting: the armour rings, the choice of an enemy for the character to go
 * for, or one of the screens.
 * HOW: Who asks goes to $19FD: the player, the character, the flags. The first entry turns to the ring of
 * helmets and keeps to the three armour rings, unless the pack has no armour. The second lets an enemy be
 * picked, notes its number at $2C of the character's record and restarts the character. Any other ends the
 * menu: the screen's program runs, then the stack goes back to where it stood when the menu was opened and
 * the menu returns from there.
 * WAITS: while an enemy is chosen, or as the screen's program does.
 * Entry: a value that is handed on. Exit: what the last routine leaves; `drop` after a screen, when the
 * whole menu has ended and nothing else counts.
 */
struct r_a16_y8_drop RingOpenSetting(u8 kept)
{
    enum { ASKED_BY = 0x19FD };

    wr8(DP(at_pointer, ASKED_BY), rd8(ring_pad_number));
    wr8(DP(at_pointer + 1, ASKED_BY), rd8(ring_character));
    wr8(DP(at_pointer + 2, ASKED_BY), rd8(ring_flags));
    wr8(menu_action, 0xC0);
    u8 setting = rd8(ring_settings_entry);

    if (setting == 0) {
        struct r_x8_y16_z armour = RingAreBagsEmpty(LO(ASKED_BY), kept);
        if (armour.z) {
            return (struct r_a16_y8_drop){ RingRefuse(), LO(armour.y), false };
        }
        RingSoundAccept();
        RingHideSprites();
        u16 rest = RingClearResult();
        set8(ring_pick_flags, GEAR_RINGS);
        wr8(ring_kind, RING_HELMETS);
        return (struct r_a16_y8_drop){ W(HI(rest), RING_HELMETS), LO(armour.y), false };
    }

    if (setting == 1) {
        wr8(menu_action, 0x80);
        wr8(target_kind, ENEMIES);
        struct r_a16_x8_y16_z targets = RingListTargets();
        if (targets.z) {
            return (struct r_a16_y8_drop){ RingRefuse(), LO(targets.y), false };
        }
        struct r_x8_y16_z chosen = RingChooseTarget(targets.y);
        if (!chosen.z) {
            return (struct r_a16_y8_drop){ RingCallOff(), LO(chosen.y), false };
        }
        RingSoundEnemyMarked();
        RingNoteTarget();
        u8 target = rd8(menu_action_target);
        u16 record = rd16(ring_record);
        wr8(ordered_target + record, target);
        struct r_a16_y16 set = ActorDoorScriptInterrupt(0, record & 0x0600);
        wr16(menu_action, 0x01C0);
        return (struct r_a16_y8_drop){ 0x01C0, LO(set.y), false };
    }

    RingSoundAccept();
    MenuDoorOpen((u8)(setting - 1), TextDoorReset());
    struct r_a16_y8 left = ActorDoorMarkGone();
    stack_switch(rd16(ring_stack));
    RingFarReturn();
    return (struct r_a16_y8_drop){ left.a, left.y, true };
}

/*
 * @routine C0:787E RingNoteTarget
 * WHAT IT DOES: Notes for the game at whom the choice goes.
 * HOW: $1822 points at the choice. A record's address becomes a number from 0 to 7 in $19F3. All targets
 * become a bit for each of the three at $1812, with $40 for the enemies.
 * Original: for the whole party, the bits (with $20) are put together but $19F3 gets the byte of $1842
 * instead.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void RingNoteTarget(void)
{
    u16 choice = rd16(ring_scratch);
    u16 record = rd16(DP(at_pointer, choice));

    if (record != ALL_OF_THEM) {
        wr8(menu_action_target, (record & 0x0E00) >> 9);
        return;
    }
    u8 bits = 0;
    if (rd16(ring_motion) != 0) {
        bits |= 1;
    }
    if (rd16(ring_step) != 0) {
        bits |= 2;
    }
    if (rd16(ring_spin) != 0) {
        bits |= 4;
    }
    u8 whom = rd8(target_kind);
    if (whom & ENEMIES) {
        whom = bits | 0x40;
    }
    wr8(menu_action_target, whom);
}

/*
 * @routine C0:78C3 ItemCountChange
 * WHAT IT DOES: Adds one to an item in the pack or takes one away; the last one gone, the slot closes up.
 * HOW: How many there are stands in bits 5 to 7 of the slot's byte at $CC48. An empty slot is overwritten
 * by those behind it, up to the twelfth, which becomes free, and the ring's remembered entry goes back by
 * one, but not below 0.
 * WAITS: no.
 * Entry: a number whose bit 7 means one less; the slot. Exit: the new count, in place.
 */
u8 ItemCountChange(u8 change, u8 slot)
{
    u8 step = (change & 0x80) ? 0xE0 : 0x20;
    u8 item = rd8(pack_items + slot);
    u8 count = (u8)(item + step) & 0xE0;

    wr8(pack_items + slot, (item & 0x1F) | count);
    if (count == 0) {
        for (; slot < LAST_ITEM_SLOT; slot++) {
            wr8(pack_items + slot, rd8(pack_items + 1 + slot));
        }
        wr8(pack_items + slot, NO_ITEM);
        if (dec8(ring_items_entry) & 0x80) {
            wr8(ring_items_entry, 0);
        }
    }
    return count;
}
