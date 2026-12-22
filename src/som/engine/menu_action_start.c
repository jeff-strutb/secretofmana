/* Starting on the field what was chosen in the ring menu: an item, a spell, another weapon. */
#include "som.h"

/* The record of the hero whose number is in the low two bits. */
static u16 hero_record(u8 number)
{
    return (u16)((number & 3) << 9);
}

/*
 * @routine C1:DB6B MenuActionStart
 * WHAT IT DOES: Does what the ring menu ended with.
 * HOW: $19F0 says what: 0 an item, 1 magic, 2 other weapons for the heroes whose bits are set in $19F2,
 * $C0 opens a menu with windows. Everything else is nothing.
 * WAITS: as the menu or the loading of the pictures does.
 * Entry: nothing. Exit: nothing.
 */
void MenuActionStart(void)
{
    enum { ITEM = 0, MAGIC = 1, WEAPONS = 2, WINDOWS = 0xC0 };

    switch (rd8(menu_action)) {
    case WINDOWS:
        wr8(text_status, 0);
        ScreenAfterMenu();
        return;
    case ITEM:
        MenuActionItem();
        return;
    case MAGIC:
        MenuActionMagic();
        return;
    case WEAPONS:
        if (rd8(menu_action_who) & 1) {
            MenuActionShowWeapon(0);
        }
        if (rd8(menu_action_who) & 2) {
            MenuActionShowWeapon(2);
        }
        if (rd8(menu_action_who) & 4) {
            MenuActionShowWeapon(4);
        }
        return;
    default:
        return;
    }
}

/*
 * @routine C1:DBAE MenuActionShowWeapon
 * WHAT IT DOES: Loads the look of a hero who was given another weapon.
 * HOW: Only while he is not busy ($060); his own colours go back to those of the kind. A busy hero gets
 * nothing here.
 * WAITS: as the loading does.
 * Entry: a twice the hero's number. Exit: nothing.
 */
void MenuActionShowWeapon(u8 twice)
{
    u16 record = W(twice, 0);
    if (rd8(object_effect + record) != 0) {
        return;
    }
    wr8(object_colours + record, 0);
    wr8(part_cycle_flags + record, 0);
    (void)ObjectLoadLookFar(record);
}

/*
 * @routine C1:DBC6 MenuActionItem
 * WHAT IT DOES: Uses the item chosen in the ring menu.
 * HOW: Item 7, the drum that calls the flying creature, is done here: the hero who beats it is brought to
 * rest and gets its picture, 64 bytes from D4:2850, the heroes stand still, the frame counter gets a certain
 * place in its round, and the event for the place on the world ($0C00 and the number in $DC) is started.
 * The other items go to the hero they are for.
 * WAITS: as the loading does.
 * Entry: nothing. Exit: nothing.
 */
void MenuActionItem(void)
{
    enum { DRUM = 7, DRUM_COLOURS = 0x7F, PICTURE = 0x2850, FLIGHT_EVENTS = 0x0C00 };

    if (rd8(menu_action_what) != DRUM) {
        MenuActionGiveItem();
        return;
    }
    u16 hero = hero_record(rd8(menu_action_who));
    wr16(object_now, hero);
    (void)ObjectBringToRest(hero, hero, 0);
    wr8(object_effect_colours + hero, DRUM_COLOURS);
    wr8(part_cycle_flags + hero, 0);
    wr8(object_set_animation + hero, 5);
    wr8(object_new_frame + hero, 0);
    wr8(object_held_pieces + hero, 0);
    wr8(object_speed_x, 0);
    wr8(object_speed_y, 0);
    wr8(girl_speed_x, 0);
    wr8(girl_speed_y, 0);
    wr8(sprite_child_speed_x, 0);
    wr8(sprite_child_speed_y, 0);
    wr8(frame_counter, (rd8(frame_counter) & 0x1F) | 0x20);
    struct r_a16_x16_y16 coloured = EffectColoursOfEffect();
    wr16(scratch_i, 0x40);
    wr16(scratch_a, 0);
    struct r_c_v fetched = ObjectTilesUnpack(0xD4, coloured.x, PICTURE);
    (void)EventStartFar((rd16(map_number) & 0xFF) | FLIGHT_EVENTS, PICTURE, fetched.v);
}

/*
 * @routine C1:DC38 MenuActionMagic
 * WHAT IT DOES: Lets the hero chosen in the ring menu begin his spell.
 * HOW: Nothing if bit 7 of his number in $19F1 is set.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuActionMagic(void)
{
    u8 number = rd8(menu_action_what);
    if (number & 0x80) {
        return;
    }
    u16 hero = hero_record(number);
    (void)MagicSpellGather(hero, hero, 0);
}

/*
 * @routine C1:DC48 MenuActionGiveItem
 * WHAT IT DOES: Begins the use of an item on a hero.
 * HOW: Only if he is not busy. The item's number goes to $121 of his record and the record of the hero
 * who uses it to $10C, then the item's picture and its colours are loaded by its 16-byte entry.
 * WAITS: as the loading does.
 * Entry: nothing. Exit: nothing.
 */
void MenuActionGiveItem(void)
{
    u16 target = hero_record(rd8(menu_action_target));
    if (rd8(object_effect + target) != 0) {
        return;
    }
    wr8(shot_kind + target, 0);
    wr8(object_spell_waits + target, 0);
    wr8(object_used_item + target, rd8(menu_action_what));
    wr16(object_spell_caster + target, hero_record(rd8(menu_action_who)));
    u16 entry = (u16)((rd16(menu_action_what) & 0xFF) << 4);
    (void)EffectPictureOfItem(entry, target);
    EffectBeginOnTarget(entry, target);
    (void)EffectColoursOfEffect();
}
