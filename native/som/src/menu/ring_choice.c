/* ring_choice.c: what a press on the ring does: using an item, casting a spell, a setting. */
#include "menu/ring_buttons.h"

#include "actor/actor.h"
#include "audio/orders.h"
#include "engine/spell_levels.h"
#include "engine/spells.h"
#include "input/controls.h"
#include "menu/item_effect.h"
#include "menu/menu_loop.h"
#include "menu/ring_exchange.h"
#include "menu/ring_list.h"
#include "menu/ring_open.h"
#include "menu/ring_targets.h"
#include "menu/ring_wait.h"
#include "menu/shop.h"
#include "menu/text.h"
#include "plus/plus.h"
#include "plus/spells.h"
#include "sprite/script_run.h"

/*
 * @routine C0:7275 RingCallOff
 * WHAT IT DOES: Ends a choice without anything done.
 */
void RingCallOff(void)
{
    ring.refused = true;
    RingClearResult();
}

/*
 * @routine C0:7271 RingRefuse
 * WHAT IT DOES: Refuses a choice, with the sound for it.
 */
static Progress refuse(void)
{
    RingSoundRefuse();
    RingCallOff();
    return DONE;
}

/*
 * @routine C0:787E RingNoteTarget
 * WHAT IT DOES: Notes for the game at whom the choice goes: an actor's number, or for all enemies a bit for each and bit 6.
 * HOW: Original: for all heroes the bits are put together too, but what is noted is at whom the spell can go, `targets`.
 */
static void note_target(u8 targets)
{
    enum { ALL_ENEMIES = 0x40 };

    if (ring.targets.chosen != RING_ALL_TARGETS) {
        g.menu_action_target = (u8)actor_number(ring.targets.who[ring.targets.chosen]);
        return;
    }
    g.menu_action_target = targets;
    if (targets & TARGET_ENEMIES) {
        g.menu_action_target = ALL_ENEMIES;
        for (int i = 0; i < 3; i++)
            if (ring.targets.who[i] != NULL)
                g.menu_action_target |= (u8)(1 << i);
    }
}

/* ---- items ---- */

/*
 * @routine C0:78C3 ItemCountChange
 * WHAT IT DOES: Takes one of an item out of the pack. The last one gone, those behind it move up, and the ring of items
 * goes back by an entry. The original can add one as well, which nobody asks of it.
 */
void PackTakeOne(int slot)
{
    PackPlace *items = &g.pack[PACK_ITEMS];

    items[slot].count--;
    if (items[slot].count != 0)
        return;
    for (; slot < PACK_ITEM_PLACES - 1; slot++)
        items[slot] = items[slot + 1];
    items[slot] = (PackPlace){ .thing = PACK_FREE };
    if (ring.items_left_at > 0)
        ring.items_left_at--;
}

/*
 * @routine C0:727F RingUseRopeOrDrum
 * WHAT IT DOES: Uses the magic rope or the flammie drum, or tells that it cannot be used here. The rest is the game's, once
 * the menu has closed.
 */
static Progress use_rope_or_drum(int item)
{
    enum { DRUM_WORKS = 0x80, ROPE_WORKS = 0x40 };          /* bits of g.place_now */
    enum { TEXT_NOT_HERE = 62 };                            /* in data.place_name_pointers: the rope's, then the drum's */
    enum { ASK, TELL };
    static KEEP Step step;

    if (step_at(&step) == ASK) {
        if (g.place_now & (item == ITEM_FLAMMIE_DRUM ? DRUM_WORKS : ROPE_WORKS)) {
            RingSoundAccept();
            return DONE;
        }
        step_to(&step, TELL);
    }
    if (RingRunTextOf(data_at(SET_PLACE_NAMES, data.place_name_pointers[TEXT_NOT_HERE + item - ITEM_MAGIC_ROPE])) == WAITING)
        return WAITING;
    refuse();
    return step_end(&step);
}

TargetUse TargetUseOfItem(int item)
{
    if (item == ITEM_MEDICAL_HERB && !plus(PLUS_MAGICAL_HERB))
        return FOR_THE_AILING;
    if (plus(PLUS_BOY_DISLIKES_NUTS) && (item == ITEM_FAERIE_WALNUT || (item == ITEM_UNUSED_NUT && plus(PLUS_FAERIE_COCONUT))))
        return FOR_CASTERS;
    return item == ITEM_CUP_OF_WISHES ? FOR_THE_FALLEN : FOR_THE_LIVING;
}

/* The item goes to the target that was chosen. The moogle belt and the midge mallet are not used up. */
static void give_item(int item)
{
    RingSoundAccept();
    note_target(0);
    StatusItemUse(item, ring.targets.who[ring.targets.chosen]);
    if (item != ITEM_MOOGLE_BELT && item != ITEM_MIDGE_MALLET)
        PackTakeOne(ring.items_left_at);
}

/*
 * @routine C0:7212 RingUseItem
 * WHAT IT DOES: Uses the chosen item: asks for whom, does it, and takes one from the pack.
 * HOW: Original: after items were sold the ring can stand at an empty place of the pack (RingEntryNumber). The original
 * reads that as item 31, asks for whom, and then jumps by a table of 13 entries into the middle of a routine that has
 * nothing to do with items, from which it does not come back in order. Here the choice is refused.
 */
static Progress use_item(void)
{
    enum { LOOK, ROPE_OR_DRUM, CHOOSE };
    static KEEP Step step;
    int item = g.pack[PACK_ITEMS + ring.items_left_at].thing;

    if (step_at(&step) == LOOK) {
        if (item == PACK_FREE)
            return refuse();
        g.menu_action_who = (u8)ring.hero;
        g.menu_action_what = (u8)item;
        if (item == ITEM_MAGIC_ROPE || item == ITEM_FLAMMIE_DRUM) {
            step_to(&step, ROPE_OR_DRUM);
        } else {
            if (!RingListTargets(0, TargetUseOfItem(item)))
                return refuse();
            step_to(&step, CHOOSE);
        }
    }
    if (step_at(&step) == ROPE_OR_DRUM) {
        if (use_rope_or_drum(item) == WAITING)
            return WAITING;
        return step_end(&step);
    }
    switch (RingChooseTarget()) {
    case CHOICE_WAITING:
        return WAITING;
    case CHOICE_MADE:
        give_item(item);
        break;
    case CHOICE_CALLED_OFF:
        RingCallOff();
        break;
    }
    return step_end(&step);
}

/* ---- magic ---- */

/*
 * @routine C0:73AC RingCheckMagicPoints
 * WHAT IT DOES: Tests whether the hero can cast: nothing is under way with him but a number over his head, and he has the
 * magic points.
 */
bool RingCheckMagicPoints(int cost)
{
    const Actor *hero = RingHero();

    return (hero->effect == 0 || hero->effect == EFFECT_NUMBER) && hero->magic_points >= cost && !plus_spell_waits(hero);
}

TargetUse TargetUseOfSpell(int spell) { return spell == MagicReviver() ? FOR_THE_FALLEN : FOR_THE_LIVING; }

/*
 * @routine C0:731F RingWriteSpellOrder
 * WHAT IT DOES: Writes down for the hero which spell he casts and at whom.
 */
void SpellOrderWrite(Actor *hero, int spell, int spirit, const RingTargets *targets)
{
    int count = 0;

    hero->spell = (u8)spell;
    hero->spell_spirit = (u8)spirit;
    hero->spell_quick = false;
    for (int i = 0; i < 3; i++)
        hero->spell_targets[i] = 0;
    for (int i = 0; i < 3; i++) {
        bool meant = targets->chosen == RING_ALL_TARGETS || targets->chosen == i;

        if (meant && targets->who[i] != NULL)
            hero->spell_targets[count++] = (u8)(actor_number(targets->who[i]) + 1);
    }
    hero->spell_target_count = (u8)count;
}

/* The spell goes to the targets that were chosen. */
static void cast_at_chosen(int spell)
{
    RingSoundAccept();
    g.menu_action_what = (u8)ring.hero;
    note_target(ring.targets.at_enemies ? TARGET_ENEMIES : data.spells[spell].targets & TARGET_ALL);
    SpellOrderWrite(RingHero(), spell, RingMagicElement(), &ring.targets);
    MagicSpellCast(RingHero());
}

/*
 * @routine C0:72B3 RingCastSpell
 * WHAT IT DOES: Casts the chosen spell: checks that the hero can, asks at whom, and hands the spell to the game.
 * HOW: When he cannot cast, the ring is made anew. When there is nobody it could go to, it stays, and the button must be
 * let go first.
 */
static Progress cast_spell(void)
{
    enum { LOOK, NOBODY, CHOOSE };
    static KEEP Step step;
    int spell = RingChosenSpell();

    if (step_at(&step) == LOOK) {
        RingRemember();
        spell = RingChosenSpell();
        if (!RingCheckMagicPoints(data.spells[spell].cost)) {
            RingSoundRefuse();
            RingClearResult();
            return DONE;
        }
        if (RingListTargets(data.spells[spell].targets, TargetUseOfSpell(spell))) {
            step_to(&step, CHOOSE);
        } else {
            RingSoundRefuse();
            step_to(&step, NOBODY);
        }
    }
    if (step_at(&step) == NOBODY) {
        if (RingWaitButtonsUp(BUTTON_B, true) == WAITING)
            return WAITING;
        RingCallOff();
        return step_end(&step);
    }
    switch (RingChooseTarget()) {
    case CHOICE_WAITING:
        return WAITING;
    case CHOICE_MADE:
        cast_at_chosen(spell);
        break;
    case CHOICE_CALLED_OFF:
        RingCallOff();
        break;
    }
    return step_end(&step);
}

/* ---- settings ---- */

/* The first setting: the rings of armour, unless there is no armour. */
static void open_armour(void)
{
    if (RingAreBagsEmpty()) {
        refuse();
        return;
    }
    RingSoundAccept();
    RingHideSprites();
    RingClearResult();
    ring.armour_only = true;
    ring.kind = RING_HELMETS;
}

/* The second setting: an enemy for the hero to go for. */
static Progress mark_enemy(void)
{
    enum { LIST, CHOOSE };
    static KEEP Step step;

    if (step_at(&step) == LIST) {
        g.menu_action = ACTION_NONE;
        if (!RingListTargets(TARGET_ENEMIES, FOR_THE_LIVING))
            return refuse();
        step_to(&step, CHOOSE);
    }
    switch (RingChooseTarget()) {
    case CHOICE_WAITING:
        return WAITING;
    case CHOICE_MADE:
        RingSoundEnemyMarked();
        note_target(TARGET_ENEMIES);
        RingHero()->turn_targets[0] = g.menu_action_target;
        ActorScriptInterrupt(RingHero(), SCRIPT_HERO_SENT);
        g.menu_action = ACTION_SCREEN;
        g.menu_action_what = 1;
        break;
    case CHOICE_CALLED_OFF:
        RingCallOff();
        break;
    }
    return step_end(&step);
}

/*
 * @routine C0:73DB RingOpenSetting
 * WHAT IT DOES: Opens the chosen setting: the rings of armour, the choice of an enemy for the hero to go for, or one of the
 * screens, after which the whole ring menu is over.
 */
static RingResult open_setting(void)
{
    enum { ARMOUR, ENEMY, FIRST_SCREEN };                   /* the settings */
    enum { LOOK, MARK, SCREEN };
    static KEEP Step step;

    if (step_at(&step) == LOOK) {
        g.menu_pad = (u8)ring.player;
        g.menu_character = (u8)ring.hero;
        g.menu_action = ACTION_SCREEN;
        if (ring.settings_left_at == ARMOUR) {
            open_armour();
            return RING_GOES_ON;
        }
        if (ring.settings_left_at == ENEMY) {
            step_to(&step, MARK);
        } else {
            RingSoundAccept();
            TextResetSteps();
            step_to(&step, SCREEN);
        }
    }
    if (step_at(&step) == MARK) {
        if (mark_enemy() == WAITING)
            return RING_WAITING;
        step_end(&step);
        return RING_GOES_ON;
    }
    if (MenuRun((MenuDoor)(MENU_STATUS + ring.settings_left_at - FIRST_SCREEN), 0) == WAITING)
        return RING_WAITING;
    ActorMarkGone();
    step_end(&step);
    return RING_LEFT;
}

/* ---- the press ---- */

/* What a press stands for in a hero's menu. */
static RingResult act(void)
{
    Progress done;

    switch (ring.kind) {
    case RING_ITEMS:
        done = use_item();
        break;
    case RING_MAGIC:
        done = cast_spell();
        break;
    case RING_SETTINGS:
        return open_setting();
    case RING_WEAPONS:
        done = ExchangePressWeapon();
        break;
    default:
        done = ExchangeSecondPick();
        break;
    }
    return done == DONE ? RING_GOES_ON : RING_WAITING;
}

/*
 * @routine C0:71A2 RingPress
 * WHAT IT DOES: Acts on the press of the button on the ring: in a shop the trade, on the items, magic and settings what the
 * entry stands for, on the weapons and armour the first or the second pick of an exchange.
 */
RingResult RingPress(void)
{
    enum { LOOK, TRADE, ACT };
    static KEEP Step step;

    if (step_at(&step) == LOOK) {
        ring.gear_changed = false;
        ring.refused = false;
        ring.swaps = false;
        ring.trading = false;
        ring.text_stays = false;
        step_to(&step, ring.menu == RING_MENU_CHARACTER ? ACT : TRADE);
        if (step_at(&step) == ACT) {
            if (ring.list[ring.entry].refused) {
                ExchangeRefuseAloud();
                step_end(&step);
                return RING_GOES_ON;
            }
            if (ring.kind >= RING_WEAPONS) {
                RingSoundAccept();
                if (!ring.first_picked) {
                    ring.first_picked = true;
                    ring.first_pick = ring.entry;
                    ring.first_owner = RingPickEntry();
                    step_end(&step);
                    return RING_GOES_ON;
                }
            }
            ring.stays_open = false;
            if (ring.kind < RING_HELMETS)
                g.menu_action = (u8)ring.kind;
        }
    }

    RingResult result;

    if (step_at(&step) == TRADE)
        result = ShopPress() == DONE ? RING_GOES_ON : RING_WAITING;
    else
        result = act();
    if (result != RING_WAITING)
        step_end(&step);
    return result;
}
