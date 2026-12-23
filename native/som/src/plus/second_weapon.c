/* second_weapon.c: see second_weapon.h. */
#include "plus/second_weapon.h"

#include "engine/menu_call.h"
#include "engine/objects.h"
#include "engine/players.h"
#include "input/told.h"
#include "menu/ring_exchange.h"
#include "plus/plus.h"

/* The kind and one, for each hero; 0: none. */
static KEEP u8 second[HEROES];

u8 plus_second_weapon(const Actor *hero)
{
    const u8 kept = second[actor_number(hero)];

    return kept == 0 ? NO_SECOND : (u8)(kept - 1);
}

void plus_set_second_weapon(const Actor *hero, u8 kind) { second[actor_number(hero)] = kind < WEAPON_KINDS ? kind + 1 : 0; }

void plus_forget_second_weapons(void)
{
    for (int i = 0; i < HEROES; i++)
        second[i] = 0;
}

/* Nobody in the party holds it, and the sword of the Mana Magic stays where it is. */
static bool is_free(const Actor *hero, u8 kind)
{
    enum { SWORD = 1 };

    if (kind == NO_SECOND || g.pack[PACK_WEAPONS + kind].thing == PACK_FREE)
        return false;
    if (g.mana_magic_timers[0] != 0 && (hero == &g.actors[BOY] || kind == SWORD))
        return false;
    for (int i = 0; i < HEROES; i++)
        if (g.actors[i].state != 0 && g.actors[i].weapon_type == kind)
            return false;
    return true;
}

bool plus_can_swap(const Actor *hero)
{
    enum { AILMENTS_PREVENT = 0xDF73, BLOCKS = 0x11 /* the animation */ };

    return g.map_has_fights && hero->deed == DEED_NONE && hero->effect == EFFECT_NONE && hero->charge_step == 0 && hero->charge_level == 0
        && (hero->set_animation == 0 || hero->set_animation == BLOCKS) && !(hero->condition & AILMENTS_PREVENT)
        && is_free(hero, plus_second_weapon(hero));
}

static void swap(Actor *hero)
{
    const u8 kind = plus_second_weapon(hero);

    plus_set_second_weapon(hero, hero->weapon_type);
    GearTakeWeapon(hero, kind);
    MenuActionShowWeapon(hero);
}

void plus_swap_step(void)
{
    const u16 strafe = plus(PLUS_REVERSE_L_AND_R_HOTKEYS) ? BUTTON_L : BUTTON_R;

    for (int player = 0; player < PLAYERS; player++) {
        Actor *hero = PlayerHero(player);
        const bool pressed = g.pads_pressed[player] & BUTTON_X && (!plus(PLUS_SWITCH_REQUIRES_R) || g.pads_held[player] & strafe);

        if (hero == NULL || !plus_can_swap(hero) || !(pressed || told_piece(player, TOUCH_SECOND)))
            continue;
        swap(hero);
        if (pressed)
            g.pads_pressed[player] &= (u16)~BUTTON_X;
    }
}
