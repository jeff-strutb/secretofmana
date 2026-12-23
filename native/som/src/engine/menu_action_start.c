/* menu_action_start.c: starting on the field what was chosen in the ring menu: an item, a spell, another weapon. */
#include "engine/menu_call.h"

#include "data/data.h"
#include "engine/effect_pictures.h"
#include "engine/events.h"
#include "engine/map_screen.h"
#include "engine/object_animate.h"
#include "engine/object_rest.h"
#include "engine/object_tiles.h"
#include "engine/spells.h"
#include "plus/plus.h"

static Actor *hero_of(u8 number)
{
    return &g.actors[number & 3];
}

/*
 * @routine C1:DBAE MenuActionShowWeapon
 * WHAT IT DOES: Loads the look of a hero who was given another weapon, unless he is under an effect.
 */
void MenuActionShowWeapon(Actor *hero)
{
    if (hero->effect != EFFECT_NONE)
        return;
    if (!plus(PLUS_PERSISTENT_SABER_BUFFS) || hero->weapon_magic_left == 0)
        hero->colours = 0;
    hero->part_cycle.flags = 0;
    ObjectLoadLook(hero);
}

/* The drum that calls the flying creature: the hero who beats it gets its picture, all stand still, and the event for this
   place on the world starts. */
void MenuActionBeatDrum(Actor *hero)
{
    enum { DRUM_COLOURS = 0x7F, BEATS_DRUM = 5, DRUM_TILE = 430, DRUM_TILES = 64 };

    ObjectBringToRest(hero);
    hero->effect_colours = DRUM_COLOURS;
    hero->part_cycle.flags = 0;
    hero->set_animation = BEATS_DRUM;
    hero->new_frame = 0;
    hero->held_pieces = 0;
    for (int i = 0; i < HEROES; i++) {
        g.actors[i].speed_x = 0;
        g.actors[i].speed_y = 0;
    }
    /* a certain place in the round of what goes by the frames, but only to 32 of them */
    g.frame_counter = (g.frame_counter & 0xFF1F) | 0x20;
    EffectColoursOfEffect(hero);
    ObjectTilesUnpack(hero, 0, data_item(SET_HELD_TILES, DRUM_TILE, PACKED_TILE), DRUM_TILES);
    EventStart((g.map_number & 0xFF) | EVENT_PLACES);
}

/*
 * @routine C1:DC48 MenuActionGiveItem
 * WHAT IT DOES: Begins the use of an item on a hero, unless he is under an effect.
 */
void MenuActionGiveItem(Actor *user, Actor *target, int item)
{
    if (target->effect != EFFECT_NONE)
        return;
    target->landed_kind = SPELL_LANDS_AT_ONCE;
    target->spell_waits = false;
    target->used_item = item;
    target->spell_caster = user;
    EffectPictureOpen(target, &data.item_effects[item].picture);
    EffectBeginOnTarget(target, item);
    EffectColoursOfEffect(target);
}

/*
 * @routine C1:DB6B MenuActionStart
 * @routine C1:DBC6 MenuActionItem
 * @routine C1:DC38 MenuActionMagic
 * WHAT IT DOES: Does what the ring menu ended with. After a menu with windows the field's screen is made again.
 */
void MenuActionStart(void)
{
    enum { ITEM = 0, MAGIC = 1, WEAPONS = 2, WINDOWS = 0xC0 };
    enum { ITEM_DRUM = 7, NO_SPELL = 0x80 };

    switch (g.menu_action) {
    case WINDOWS:
        g.text_status = (TextStatus){ 0 };
        ScreenAfterMenu();
        break;
    case ITEM:
        if (g.menu_action_what == ITEM_DRUM)
            MenuActionBeatDrum(hero_of(g.menu_action_who));
        else
            MenuActionGiveItem(hero_of(g.menu_action_who), hero_of(g.menu_action_target), g.menu_action_what);
        break;
    case MAGIC:
        if (!(g.menu_action_what & NO_SPELL))
            MagicSpellGather(hero_of(g.menu_action_what));
        break;
    case WEAPONS:
        for (int i = 0; i < HEROES; i++) {
            if (g.menu_action_who & 1 << i)
                MenuActionShowWeapon(&g.actors[i]);
        }
        break;
    default:                            /* nothing was chosen */
        break;
    }
}
