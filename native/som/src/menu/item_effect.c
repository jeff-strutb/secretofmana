/* item_effect.c: what a used item does to the one it is used on: hit points, magic points, ailments. */
#include "menu/item_effect.h"

#include "data/data.h"
#include "menu/actor_values.h"
#include "menu/ring.h"
#include "plus/plus.h"

/*
 * @routine C0:5536 StatusItemHeal
 * WHAT IT DOES: The items that give back some hit points; nothing for one who has none left.
 */
static void heal(Actor *on, int points)
{
    if (on->hit_points != 0)
        on->healing = (u16)(on->healing + points);
}

/*
 * @routine C0:555A StatusItemMagic
 * WHAT IT DOES: The item that gives back magic points; nothing for one who has no hit points left.
 */
static void give_magic(Actor *on, int points)
{
    if (on->hit_points != 0)
        on->magic_gain = (u8)(on->magic_gain + points);     /* a byte, as there: it goes round past 255 */
}

/*
 * @routine C0:5573 StatusItemCure
 * WHAT IT DOES: The item that cures every ailment but death; their timers are at their last step.
 */
static void cure(Actor *on)
{
    for (int i = 0; i < AILMENT_TIMERS; i++)
        on->ailment_timers[i] = 1;
    on->condition &= AILMENT_DEAD;
}

/* "New Game +": what magic has done to him ends, the good and the bad. */
static void take_magic_off(Actor *on)
{
    on->attack_magic_time = 1;
    on->hit_magic_time = 1;
    on->evade_magic_time = 1;
    on->defence_magic_time = 1;
    on->weapon_magic_left = 0;
    on->wall_count = 0;
    on->shields &= plus(PLUS_COMPREHENSIVE_DISPEL) ? ~(SHIELD_SPELL_WALL | SHIELD_BARRIER) : ~SHIELD_SPELL_WALL;
    if (plus(PLUS_COMPREHENSIVE_DISPEL))
        on->sure_criticals = 0;
    on->changes |= CHANGED_LOOK;
    StatusActorUpdate(on);
}

/*
 * @routine C0:5593 StatusItemRevive
 * WHAT IT DOES: The item that brings a hero back to life, with all hit points at once and as many still to be given; what was
 * still to come of damage and magic points is forgotten.
 */
static void revive(Actor *on)
{
    on->condition &= (u16)~AILMENT_DEAD;
    on->healing = on->hit_points_most;
    on->hit_points = on->hit_points_most;
    on->damage = 0;
    on->magic_loss = 0;
    on->magic_gain = 0;
}

/*
 * @routine C0:55B2 StatusItemMoogle
 * @routine C0:55CA StatusItemPygmy
 * WHAT IT DOES: The items that turn a hero into a moogle or make him tiny, or his own self again.
 * HOW: Both set the timer of the shapes, though being tiny has another one.
 */
static void change_shape(Actor *on, u16 shape)
{
    on->condition ^= shape;
    if (on->condition & shape)
        on->ailment_timers[TIMER_SHAPE] = 0xFF;
}

/*
 * @routine_jp C0:568E StatusItemUse
 * @routine C0:5550 StatusItemHealAll
 * @routine C0:554C StatusItemReturn
 * @routine C0:5591 StatusItemReturnNear
 * @routine C0:55E1 StatusItemBarrel
 * WHAT IT DOES: Uses an item on a hero. What was still to come of damage is forgotten, and he rests for 16 turns.
 */
void StatusItemUse(int item, Actor *on)
{
    on->rest = 16;
    g.party_changed = true;
    if (!plus(PLUS_NO_ITEM_DAMAGE_CANCELING)) {
        on->damage = 0;
        on->hit_by = 0;
    }
    switch (item) {
    case ITEM_CANDY:
    case ITEM_CHOCOLATE:
        heal(on, data.item_points[item]);
        break;
    case ITEM_ROYAL_JAM:
        on->healing = on->hit_points_most;
        break;
    case ITEM_FAERIE_WALNUT:
        give_magic(on, data.item_points[item]);
        break;
    case ITEM_MEDICAL_HERB:
        if (plus(PLUS_MAGICAL_HERB))
            take_magic_off(on);
        cure(on);
        break;
    case ITEM_CUP_OF_WISHES:
        revive(on);
        break;
    case ITEM_MOOGLE_BELT:
        change_shape(on, AILMENT_MOOGLE);
        break;
    case ITEM_MIDGE_MALLET:
        change_shape(on, AILMENT_TINY);
        break;
    case ITEM_BARREL:
        on->condition |= AILMENT_BARREL;
        break;
    case ITEM_UNUSED_NUT:
        if (plus(PLUS_FAERIE_COCONUT))
            give_magic(on, data.item_points[item]);
        else if (plus(PLUS_STARDUST_HERB))
            take_magic_off(on);
        break;
    default:                                                /* the rope, the drum and the last two do nothing here */
        break;
    }
}
