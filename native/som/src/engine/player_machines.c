/* player_machines.c: the players who are at other machines of a network game: coming and going. Joining and leaving otherwise is Start's (player_change.c). */
#include "engine/objects.h"
#include "engine/players.h"
#include "input/told.h"
#include "system/step.h"

static KEEP u8 machine_before[PLAYERS];
static KEEP bool comes[PLAYERS];                /* he has come, and has no hero yet */
static KEEP u8 goes[PLAYERS];                   /* he is gone: so many steps more until his hero is let go whatever happens; 0: he is not */

int PartySize(void)
{
    int size = 0;

    for (int i = 0; i < HEROES; i++)
        size += actor_in_play(&g.actors[i]);
    return size;
}

/* Not in the middle of a blow, a ring or a menu: until then nobody would guide what he has begun. */
static bool can_go(int player)
{
    const Actor *hero = PlayerHero(player);

    return touch_scene(player) == SCENE_MAP && (hero == NULL || (hero->deed == DEED_NONE && hero->effect == EFFECT_NONE));
}

static void go(int player)
{
    if (g.player_hero_bits[player] == 0)
        goes[player] = 0;
    else if (can_go(player) || --goes[player] == 0) {
        goes[player] = 0;
        PlayerLetGo(player);
    }
}

void PlayersCome(const struct Seats *seats, bool in_net)
{
    enum { MOST_WAITS = 240 };

    for (int player = 0; player < PLAYERS; player++) {
        if (player > 0 && seats->machine[player] == OWN_MACHINE && goes[player] == 0 && g.player_hero_bits[player] != 0 && in_net
            && !told_flag(player, TOLD_THERE))
            goes[player] = MOST_WAITS;          /* a saved game he played in, and he does not */
        if (seats->machine[player] != machine_before[player]) {
            goes[player] = seats->machine[player] == OWN_MACHINE ? MOST_WAITS : 0;
            comes[player] = seats->machine[player] != OWN_MACHINE;
            machine_before[player] = seats->machine[player];
        }
        if (goes[player] != 0)
            go(player);
        if (g.player_hero_bits[player] != 0)
            comes[player] = false;
        else if (comes[player] && player_may_join(player))
            PartyJoinOrLeave(player);
    }
}
