/* blocking.c: see blocking.h. */
#include "plus/blocking.h"

#include "engine/objects.h"
#include "engine/players.h"
#include "engine/weapon_touch.h"
#include "input/controls.h"
#include "input/told.h"
#include "menu/actor_acts.h"
#include "plus/plus.h"

enum { HOLDS_WEAPON_UP = 0x11, BEATS_DRUM = 5 };        /* Actor.set_animation */
enum {
    LASTS = 14,                         /* frames for which he goes on when the button is let go */
    FRESH = 24,                         /* frames before it tires him */
    MOST_TIRED = 49                     /* of a->recharge, by blocking */
};

/* He can go on as he is, whatever is held. */
static bool may_block(const Actor *hero)
{
    enum { AILMENTS_PREVENT = 0xDF73 };

    return g.map_has_fights && actor_in_play(hero) && hero->set_animation != BEATS_DRUM && hero->effect == EFFECT_NONE
           && !(hero->condition & AILMENTS_PREVENT);
}

/* He begins only when he has rested. */
static bool may_begin(const Actor *hero)
{
    return hero->block_lasts == 0 && !(plus(PLUS_BLOCKING_REQUIRES_FULL_STAMINA) && hero->recharge != 0);
}

bool plus_can_block(const Actor *hero) { return may_block(hero) && hero->deed == DEED_NONE && (hero->blocks || may_begin(hero)); }

static void put_down(Actor *hero)
{
    if (!hero->blocks)
        return;
    hero->blocks = false;
    if (hero->set_animation == HOLDS_WEAPON_UP)
        hero->set_animation = 0;
}

/* While he holds it up already he turns to where the directions say. */
static void face_by_directions(Actor *hero, u16 held)
{
    if (hero->animation != HOLDS_WEAPON_UP)
        return;
    if (held & BUTTON_RIGHT)
        hero->facing = FACING_RIGHT;
    else if (held & BUTTON_LEFT)
        hero->facing = FACING_RIGHT | FACES_LEFT;
    else if (held & BUTTON_DOWN)
        hero->facing = FACING_DOWN;
    else if (held & BUTTON_UP)
        hero->facing = FACING_UP;
}

/* One frame with the button held. False: he cannot. */
static bool hold_up(Actor *hero, u16 held)
{
    if (hero->deed != DEED_NONE)
        return false;
    if (!hero->blocks) {
        if (!may_begin(hero))
            return false;
        hero->block_left = FRESH;
    }
    hero->set_animation = HOLDS_WEAPON_UP;
    face_by_directions(hero, held);
    hero->blocks = true;
    hero->block_lasts = LASTS;
    if (hero->block_left != 0) {
        hero->block_left--;
    } else if (plus(PLUS_BLOCKING_DRAINS_STAMINA)) {
        if (hero->recharge > MOST_TIRED)
            return false;
        if (!(hero->magic & MAGIC_EVADE_UP))            /* the spell that makes him fast */
            hero->recharge++;
    }
    return true;
}

/* One frame without it: he goes on for a moment. */
static bool let_go(Actor *hero)
{
    if (hero->block_lasts == 0)
        return false;
    if (!hero->blocks) {
        hero->block_lasts = 0;
        return false;
    }
    hero->block_lasts--;
    hero->block_left = FRESH;
    hero->set_animation = HOLDS_WEAPON_UP;
    return true;
}

/* By touch one thumb blocks and strikes: a tap on the weapon while he still goes on holding it up counts as soon as he is done, where a
   button's press is lost. */
static KEEP bool strikes_next[PLAYERS];

void plus_blocking_step(void)
{
    enum { DIRECTIONS = BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT };
    bool led[HEROES] = { false };

    for (int player = 0; player < PLAYERS; player++) {
        Actor *hero = PlayerHero(player);

        if (hero == NULL || !may_block(hero)) {
            strikes_next[player] = false;
            continue;
        }
        const bool asked = g.pads_held[player] & BUTTON_R && hero->deed == DEED_NONE;

        led[actor_number(hero)] = true;
        if (asked)
            strikes_next[player] = false;
        else if (hero->blocks && g.pads_pressed[player] & BUTTON_B && told_flag(player, TOLD_BY_TOUCH))
            strikes_next[player] = true;
        if (!(asked ? hold_up(hero, g.pads_held[player]) : let_go(hero))) {
            put_down(hero);
            if (strikes_next[player])
                g.pads_pressed[player] |= BUTTON_B;
            strikes_next[player] = false;
            continue;
        }
        /* he neither walks nor does anything else, but his weapon can be charged */
        g.pads_held[player] &= plus(PLUS_CHARGE_WHILE_BLOCKING) ? (u16)~DIRECTIONS : (u16)~(DIRECTIONS | BUTTON_B);
        g.pads_pressed[player] = 0;
    }
    for (int i = 0; i < HEROES; i++) {
        if (!led[i] && g.actors[i].blocks) {
            put_down(&g.actors[i]);
            g.actors[i].block_lasts = 0;
        }
    }
}

bool plus_blocking(const Actor *hero) { return hero->blocks && hero->animation == HOLDS_WEAPON_UP; }

/* His back is turned to the one who strikes. */
static bool looks_away(const Actor *hero, const HeroGap *gap)
{
    if (gap->across == 0 && gap->down == 0)
        return false;
    if (gap->across < gap->down)
        return (hero->facing & ~FACES_LEFT) == (gap->hero_above ? FACING_UP : FACING_DOWN);
    return hero->facing == (gap->hero_left ? FACING_RIGHT | FACES_LEFT : FACING_RIGHT);
}

/* Both turn so that they stand face to face, as the throws are drawn: one who faces down or up is seen from the side of the other. */
static void face_for_throw(Actor *hero, Actor *enemy)
{
    enum { WAY = (u8)~FACES_LEFT };

    if (enemy->facing & FACING_RIGHT) {
        hero->facing = (hero->facing & WAY) | (enemy->facing & FACES_LEFT ? 0 : FACES_LEFT);
        return;
    }
    bool turned;

    if (hero->facing & FACING_RIGHT) {
        turned = !(hero->facing & FACES_LEFT);
    } else {
        turned = !(hero->facing & FACING_DOWN);
        hero->facing = (hero->facing & WAY) | (turned ? 0 : FACES_LEFT);
    }
    enemy->facing = (enemy->facing & WAY) | (turned ? FACES_LEFT : 0);
}

/* With gloves: one of four throws, by the charge. */
static bool throws(Actor *hero, Actor *enemy, const HeroGap *gap)
{
    enum { NEAR = 25, FIRST_THROW = 0x24, THROWS = 4, GLOVE = 0 };

    if (hero->weapon_type != GLOVE || gap->across >= NEAR || gap->down >= NEAR)
        return false;
    if (enemy->marks != 0 || (enemy->shields & SHIELD_OTHER_ATTACKS) || enemy->missiles_fly)
        return false;
    hero->target = enemy;
    hero->animated = ANIMATE_ANEW;
    hero->deed = DEED_STRIKES;
    hero->charge_step = 1;
    hero->pace = 0;
    hero->speed_x = 0;
    hero->speed_y = 0;
    hero->animation = FIRST_THROW + hero->charge % THROWS;
    hero->strike_shown = 0;
    hero->charge = 0;
    face_for_throw(hero, enemy);
    return true;
}

bool plus_blocks_blow(Actor *struck, Actor *attacker)
{
    enum { SOUND_TURNED_AWAY = 0x80 };

    if (!actor_is_hero(struck) || !plus_blocking(struck))
        return false;

    const HeroGap *gap = &attacker->gaps[actor_number(struck)];

    if (looks_away(struck, gap))
        return false;
    if (!throws(struck, attacker, gap)) {
        ObjectAskSound(struck, SOUND_TURNED_AWAY);
        struck->act = ACT_HERO_TURNS_AWAY;
    }
    return true;
}
