/* What a used item does to the one it is used on: hit points, magic points, ailments. */
#include "som.h"

#if JP
/*
 * @routine_jp C0:568E StatusItemUse
 * WHAT IT DOES: Uses an item on a character.
 * HOW: Marks the record as changed, forgets damage not yet taken, and jumps
 * through a table by the item's number. The routines there get the number times
 * 16, whose place in the table at D0:4152 holds the points the item gives back.
 * WAITS: no.
 * Entry: the item's number (0 to 15) and the record's offset. Exit: only the
 * high byte of the word means anything; the offset's low byte.
 */
struct r_a16_y8 StatusItemUse(u16 item, u16 actor)
{
    wr16(rules_new_conditions, item & 0x0F);
    wr8(actor_rest + actor, 0x10);
    set8(rules_flags, 0x40);
    u8 twice = (u8)(rd8(rules_new_conditions) << 1);
    wr8(actor_damage + actor, 0);
    wr8(actor_damage + 1 + actor, 0);
    wr8(menu_actor_hit_by + actor, 0);
    u16 left = StatusItemEffectTable(twice, (u8)(twice << 3), actor);
    return (struct r_a16_y8){ left, (u8)actor };
}
#endif

/*
 * @routine C0:5536 StatusItemHeal
 * WHAT IT DOES: The items that give back some hit points.
 * HOW: Adds the item's points to those still to be given. Does nothing for one
 * who has no hit points left.
 * WAITS: no.
 * Entry: the item's offset in its table and the record's offset. Exit: the new
 * sum, or 0.
 */
u16 StatusItemHeal(u16 item, u16 actor)
{
    u16 heal = rd16(object_hit_points + actor);
    if (heal != 0) {
        heal = rd16(item_points + item) & 0xFF;
        heal = (u16)(heal + rd16(actor_healing + actor));
        wr16(actor_healing + actor, heal);
    }
    StatusItemReturn();
    return heal;
}

/*
 * @routine C0:554C StatusItemReturn
 * WHAT IT DOES: The common way out of the item routines, and the table's entry
 * for items that do nothing here.
 * HOW: The original pulls the flags, the data bank and the direct page saved at
 * the start. Nothing of that is left in the C.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusItemReturn(void)
{
}

/*
 * @routine C0:5550 StatusItemHealAll
 * WHAT IT DOES: The item that gives back all hit points.
 * HOW: The most hit points the character can have are the points to be given.
 * WAITS: no.
 * Entry: the record's offset. Exit: those points.
 */
u16 StatusItemHealAll(u16 actor)
{
    u16 heal = rd16(object_hit_points_most + actor);
    wr16(actor_healing + actor, heal);
    StatusItemReturn();
    return heal;
}

/*
 * @routine C0:555A StatusItemMagic
 * WHAT IT DOES: The item that gives back magic points.
 * HOW: Adds the item's points to the magic points still to be given, one byte
 * wide. Does nothing for one who has no hit points left.
 * WAITS: no.
 * Entry: the item's offset in its table and the record's offset. Exit: only the
 * high byte means anything, that of the hit points.
 */
u16 StatusItemMagic(u16 item, u16 actor)
{
    u16 life = rd16(object_hit_points + actor);
    if (life == 0) {
        StatusItemReturn();
        return 0;
    }
    u8 points = rd8(item_points + item);
    points = (u8)(points + rd8(actor_magic_gain + actor));
    wr8(actor_magic_gain + actor, points);
    StatusItemReturn();
    return W(HI(life), points);
}

/*
 * @routine C0:5573 StatusItemCure
 * WHAT IT DOES: The item that cures every ailment but death.
 * HOW: Sets the five ailment timers to their last step and clears all status
 * bits except the top one.
 * WAITS: no.
 * Entry: the record's offset. Exit: nothing.
 */
void StatusItemCure(u16 actor)
{
    wr8(actor_ailment_timers + actor, 1);
    wr8(actor_ailment_timers + 1 + actor, 1);
    wr8(actor_ailment_timers + 2 + actor, 1);
    wr8(actor_ailment_timers + 3 + actor, 1);
    wr8(actor_ailment_timers + 4 + actor, 1);
    wr8(actor_condition_now + actor, 0);
    wr8(actor_condition_now + 1 + actor, rd8(actor_condition_now + 1 + actor) & 0x80);
    StatusItemReturnNear();
}

/*
 * @routine C0:5591 StatusItemReturnNear
 * WHAT IT DOES: A step to the common way out, within a branch's reach.
 * HOW: A branch.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusItemReturnNear(void)
{
    StatusItemReturn();
}

/*
 * @routine C0:5593 StatusItemRevive
 * WHAT IT DOES: The item that brings a character back to life.
 * HOW: Clears the death bit, gives all hit points at once and as points to be
 * given, and forgets damage and magic points still to come.
 * WAITS: no.
 * Entry: the record's offset. Exit: 0.
 */
u16 StatusItemRevive(u16 actor)
{
    clear8(actor_condition_now + 1 + actor, 0x80);
    u16 life = rd16(object_hit_points_most + actor);
    wr16(actor_healing + actor, life);
    wr16(object_hit_points + actor, life);
    wr16(actor_damage + actor, 0);
    wr16(actor_magic_loss + actor, 0);
    StatusItemReturn();
    return 0;
}

/*
 * @routine C0:55B2 StatusItemMoogle
 * WHAT IT DOES: The item that turns a character into a moogle, or back.
 * HOW: Flips status bit 12; when it is now set, the ailment's timer is set to
 * its longest.
 * WAITS: no.
 * Entry: the record's offset. Exit: nothing.
 */
void StatusItemMoogle(u16 actor)
{
    wr8(actor_condition_now + 1 + actor, rd8(actor_condition_now + 1 + actor) ^ 0x10);
    if (!(rd8(actor_condition_now + 1 + actor) & 0x10)) {
        StatusItemReturnNear();
        return;
    }
    wr8(actor_ailment_timers + 3 + actor, 0xFF);
}

/*
 * @routine C0:55CA StatusItemPygmy
 * WHAT IT DOES: The item that makes a character tiny, or his own size again.
 * HOW: Flips status bit 9; when it is now set, the ailment's timer is set to
 * its longest.
 * WAITS: no.
 * Entry: the record's offset. Exit: nothing.
 */
void StatusItemPygmy(u16 actor)
{
    wr8(actor_condition_now + 1 + actor, rd8(actor_condition_now + 1 + actor) ^ 0x02);
    if (!(rd8(actor_condition_now + 1 + actor) & 0x02)) {
        StatusItemReturnNear();
        return;
    }
    wr8(actor_ailment_timers + 3 + actor, 0xFF);
    StatusItemReturn();
}

/*
 * @routine C0:55E1 StatusItemBarrel
 * WHAT IT DOES: The item that puts a character into a barrel.
 * HOW: Sets status bit 10.
 * WAITS: no.
 * Entry: the record's offset. Exit: nothing.
 */
void StatusItemBarrel(u16 actor)
{
    set8(actor_condition_now + 1 + actor, 0x04);
    StatusItemReturn();
}
