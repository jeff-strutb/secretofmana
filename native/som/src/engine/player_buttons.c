/* What the players' buttons do on a map. */
#include "engine/objects.h"
#include "engine/party.h"
#include "engine/players.h"
#include "engine/ring_scroll.h"
#include "engine/screen_fades.h"
#include "input/controls.h"
#include "plus/blocking.h"
#include "plus/plus.h"
#include "plus/quick.h"
#include "plus/second_weapon.h"

/* Tells whether a button was newly pressed, and forgets the press. */
static bool take_press(int player, u16 button)
{
    bool pressed = g.pads_pressed[player] & button;

    g.pads_pressed[player] &= (u16)~button;
    return pressed;
}

/* The hero whose bit stands for the player, whether his buttons count or not: the bit is 1, 2 or 4, and half of it his number. */
static Actor *hero_of(int player) { return &g.actors[(g.player_hero_bits[player] & 6) / 2]; }

Actor *PlayerHero(int player)
{
    enum { DOES_NOT_COUNT = 0x80 };
    u8 bits = g.player_hero_bits[player];

    return bits == 0 || bits & DOES_NOT_COUNT ? NULL : hero_of(player);
}

/* Hidden: without an event each new press of R by the first player counts while he holds A and L too, and not X. */
static void count_secret_presses(void)
{
    enum { LOOKED_AT = BUTTON_R | BUTTON_L | BUTTON_X | BUTTON_A };

    if (g.event_state == EVENT_NONE && take_press(0, BUTTON_R)
        && (g.pads_held[0] & LOOKED_AT) == (BUTTON_A | BUTTON_L | BUTTON_R))
        g.secret_presses++;
}

static bool something_else_goes_on(void)
{
    return g.screen_effects & SCREEN_FADES || g.map_arrival_kind & ARRIVAL_ENDS_MAP || g.hold_marks != 0 || g.leave_state != 0
        || g.event_state != EVENT_NONE || g.logo_stage != LOGO_OFF;
}

bool player_may_join(int player)
{
    if (g.player_hero_bits[player] != 0 || g.event_flags[0] == 0 || something_else_goes_on())
        return false;
    for (int i = 0; i < HEROES; i++)
        if (PartyCanLeadAlone(&g.actors[i]) || PartyCanLeadAiling(&g.actors[i]))
            return true;
    return false;
}

static KEEP struct PlayersWish {
    Actor *hero;                            /* NULL: there is none */
    Wish wish;
    u8 waits;                               /* so many frames more */
} wishes[PLAYERS];
KEPT_LINKS(wishes, hero);

void PlayerWish(int player, Wish wish, Actor *hero)
{
    enum { FRAMES = 40 };                   /* a blow and what follows it */

    wishes[player] = (struct PlayersWish){ hero, wish, FRAMES };
}

/* The wish is due: hands back the hero whose ring is to be opened, if it is for that. */
static Actor *take_wish(int player, Actor *own)
{
    Actor *hero = wishes[player].hero;

    wishes[player].hero = NULL;
    if (wishes[player].wish == WISH_LEAD) {
        HeroTakeOver(hero, player, own);
        return NULL;
    }
    if (wishes[player].wish == WISH_LEAVE) {
        PartyJoinOrLeave(player);
        return NULL;
    }
    return hero == own || !ObjectHeroIsTaken(hero) ? hero : NULL;
}

/* A wish waits for the player's hero as a button does not: a tap in the middle of a blow would do nothing. */
static Actor *obey_wish(int player)
{
    Actor *own = PlayerHero(player);

    if (wishes[player].hero == NULL)
        return NULL;
    if (own != NULL && own->deed == DEED_NONE && own->effect == EFFECT_NONE && !(g.pads_held[player] & BUTTON_B))
        return take_wish(player, own);
    if (--wishes[player].waits == 0)
        wishes[player].hero = NULL;
    return NULL;
}

/*
 * @routine C0:B136 PlayerObeyMenuButtons
 * WHAT IT DOES: Obeys the buttons that are not for fighting: Y opens the ring of the player's own hero, X that of another one,
 * Select changes heroes, Start lets a player in or out.
 * HOW: Nothing before the story has begun, and none but the secret while something else goes on. The first player with something
 * to do is the only one served. While he holds B all his new presses but B are thrown away. A player without a hero can only
 * use Start.
 */
Progress PlayerObeyMenuButtons(void)
{
    enum { BEGIN, RING };
    static KEEP Step step;
    static KEEP Actor *asker, *owner;
    KEPT_LINK(asker);
    KEPT_LINK(owner);

    if (step_at(&step) == BEGIN) {
        if (g.event_flags[0] == 0)
            return DONE;
        count_secret_presses();
        if (something_else_goes_on())
            return DONE;

        owner = NULL;
        for (int player = 0; player < PLAYERS && owner == NULL; player++) {
            owner = obey_wish(player);
            asker = PlayerHero(player);
        }
        for (int player = 0; player < PLAYERS && owner == NULL; player++) {
            if (g.pads_held[player] & BUTTON_B) {
                g.pads_pressed[player] &= BUTTON_B;
                continue;               /* the Start among them too */
            }
            if (g.player_hero_bits[player] != 0) {
                asker = hero_of(player);
                if (take_press(player, BUTTON_Y)) {
                    owner = asker;
                    break;
                }
                if (take_press(player, BUTTON_X)) {
                    owner = ObjectFindOtherHero(player);
                    break;
                }
                if (take_press(player, BUTTON_SELECT)) {
                    HeroChangeForPlayer(player);
                    break;
                }
            }
            if (take_press(player, BUTTON_START)) {
                PartyJoinOrLeave(player);
                break;
            }
        }
        if (owner == NULL)
            return DONE;
        step_to(&step, RING);
    }
    if (MenuOpenRingOverMap(asker, owner) == WAITING)
        return WAITING;
    return step_end(&step);
}

/*
 * @routine C0:B69C PlayerSteerHeroes
 * WHAT IT DOES: Hands each player's buttons to his hero, or forgets all buttons while nobody may steer. While an event holds the
 * party neither happens.
 */
void PlayerSteerHeroes(void)
{
    enum { ALL_HELD = 0x40, PARTY_HELD = 0x80 };        /* g.hold_marks */

    plus_quick_step(g.event_flags[0] != 0 && !something_else_goes_on());
    if (!(g.hold_marks & ALL_HELD) && g.hold_marks & PARTY_HELD)
        return;
    if (g.hold_marks & ALL_HELD || g.leave_state != 0 || g.logo_stage != LOGO_OFF || g.screen_effects & SCREEN_FADES
        || g.map_arrival_kind & ARRIVAL_ENDS_MAP) {
        /* "New Game +": the press that makes a hero run waits while the picture changes. */
        bool runs_on = plus(PLUS_RUN_AFTER_AREA_CHANGE) && !(g.hold_marks & ALL_HELD);

        for (int player = 0; player < PLAYERS; player++) {
            g.pads_held[player] = 0;
            g.pads_pressed[player] &= runs_on ? BUTTON_A : 0;
        }
        return;
    }

    if (plus(PLUS_EQUIP_2ND_WEAPON) && !something_else_goes_on())
        plus_swap_step();
    if (plus(PLUS_MANUAL_BLOCK))
        plus_blocking_step();
    ObjectActOnButtons();
    for (int player = 0; player < PLAYERS; player++) {
        Actor *hero = PlayerHero(player);

        if (hero != NULL)
            ObjectSteerHero(hero, g.pads_held[player]);
    }
}
