/* Which hero each player leads: changing him, joining the game and leaving it. */
#include "engine/objects.h"
#include "engine/party.h"
#include "engine/players.h"
#include "input/controls.h"
#include "sprite/script_run.h"
#include "system/step.h"
#include "video/video.h"

/* The bit of a hero in g.player_hero_bits. */
static u8 bit_of(const Actor *hero) { return (u8)(1 << actor_number(hero)); }

/*
 * @routine C0:BDB0 HeroStartOwnAction
 * WHAT IT DOES: Starts what a hero does when nobody leads him.
 */
static void HeroStartOwnAction(Actor *hero) { ActorScriptStart(hero, hero->kind); }

/*
 * @routine C0:BDA4 HeroLetGo
 * @routine C0:BD91 HeroLetGoFirst
 * @routine C0:BD98 HeroLetGoSecond
 * @routine C0:BD9F HeroLetGoThird
 * WHAT IT DOES: Takes a hero from his player and starts his own action.
 */
static void HeroLetGo(Actor *hero)
{
    hero->player = 0;
    hero->player_waits = 0;
    HeroStartOwnAction(hero);
}

/*
 * @routine C0:BF73 HeroShowPlayer
 * WHAT IT DOES: Writes the mark of the player who leads a hero, or waits for him, before his hit points in the status line: a row
 * above the place of his gauge, and a column before it.
 */
static void HeroShowPlayer(const Actor *hero, int gauge)
{
    enum { FIRST_ROW = 24, COLUMNS = 32, FRAME = 0x16, FIRST_PLAYER = 0x21 };
    int cell = gauge - COLUMNS - 1;
    u8 player = hero->player != 0 ? hero->player : hero->player_waits;
    u8 tile = player != 0 ? FIRST_PLAYER + player - 1 : FRAME;

    video_map_tiles(MAP_TEXT, cell % COLUMNS, FIRST_ROW + cell / COLUMNS, 1, 1, &tile);
}

/*
 * @routine C0:BF38 HeroShowPlayers
 * WHAT IT DOES: Writes for each hero in the status line which player leads him; nothing before the story has begun.
 */
void HeroShowPlayers(void)
{
    if (g.event_flags[0] == 0)
        return;
    for (int i = 0; i < HEROES; i++)
        if (g.gauges[i].column != 0)
            HeroShowPlayer(&g.actors[i], g.gauges[i].column);
}

/*
 * @routine C0:BD3D HeroTakeOver
 * WHAT IT DOES: Lets a player lead another hero, if that one is free and well. The old one goes by himself again; one who was only
 * waiting for his player has done so all the time.
 */
bool HeroTakeOver(Actor *hero, int player, Actor *old)
{
    if (!actor_in_play(hero) || hero->condition & AILMENTS_OUT_OF_HAND || hero->player != 0 || hero->player_waits != 0)
        return false;

    bool waited = old->player_waits != 0;
    g.player_hero_bits[player] = bit_of(hero);
    hero->player = (u8)(player + 1);
    hero->slant = 0;
    old->player = 0;
    old->player_waits = 0;
    if (!waited)
        HeroStartOwnAction(old);
    HeroShowPlayers();
    return true;
}

/*
 * @routine C0:BCF3 HeroChangeForPlayer
 * WHAT IT DOES: Gives a player the next hero whom nobody leads: the other two in turn, from the one after his own.
 */
void HeroChangeForPlayer(int player)
{
    u8 bits = g.player_hero_bits[player];
    int own = bits & 1 ? BOY : bits & 2 ? GIRL : SPRITE_CHILD;
    Actor *old = &g.actors[own];

    if (!HeroTakeOver(&g.actors[(own + 1) % HEROES], player, old))
        HeroTakeOver(&g.actors[(own + 2) % HEROES], player, old);
}

/* Does one of the two other players lead a hero? */
static bool another_plays(int player)
{
    for (int other = 0; other < PLAYERS; other++)
        if (other != player && g.player_hero_bits[other] != 0)
            return true;
    return false;
}

/* The first hero who is free and well, or at least free. */
static Actor *find_free_hero(void)
{
    for (int i = 0; i < HEROES; i++)
        if (PartyCanLeadAlone(&g.actors[i]))
            return &g.actors[i];
    for (int i = 0; i < HEROES; i++)
        if (PartyCanLeadAiling(&g.actors[i]))
            return &g.actors[i];
    return NULL;
}

static void join(int player)
{
    enum { WAITS_TO_BE_WELL = AILMENT_ON_FIRE | AILMENT_BALLOON | AILMENT_PETRIFIED | AILMENT_FROZEN };
    Actor *hero = find_free_hero();

    if (hero == NULL)
        return;
    g.player_hero_bits[player] = bit_of(hero);
    g.pads_pressed[player] = 0;
    if (hero->condition & WAITS_TO_BE_WELL) {
        hero->player_waits = (u8)(player + 1);
    } else {
        hero->player = (u8)(player + 1);
        hero->slant = 0;
    }
}

/* Leaving: the hero must not be busy, and the last player cannot go. */
static void leave(int player)
{
    /* A mistake of the original: for the third hero it looks at the record of the second object behind the heroes. In a network game, where
       people come and go, it would keep one from leaving for no reason he can see. */
    static const u8 looked_at[HEROES] = { BOY, GIRL, 4 };
    int hero = g.player_hero_bits[player] / 2;          /* the bit of a hero, and half of it his number */
    const Actor *busy = &g.actors[game_in_net() ? hero : looked_at[hero]];

    if (busy->deed != DEED_NONE || busy->effect != EFFECT_NONE || !another_plays(player))
        return;
    g.player_hero_bits[player] = 0;
    HeroLetGo(&g.actors[hero]);
}

/*
 * @routine C0:BDC5 PartyJoinOrLeave
 * @routine C0:BDBB PartyJoinOrLeaveFar
 * @routine C0:BDCA PartyJoinOrLeaveAndShow
 * @routine C0:BDD0 PartyJoinOrLeaveStep
 * WHAT IT DOES: The start button of one player: he joins the game, if a hero is free, or leaves it. One with certain ailments is
 * only promised to him.
 */
void PartyJoinOrLeave(int player)
{
    enum { DOES_NOT_COUNT = 0x80 };
    u8 bits = g.player_hero_bits[player];

    if (bits & DOES_NOT_COUNT)
        return;
    if (bits == 0)
        join(player);
    else
        leave(player);
    HeroShowPlayers();
}

void PlayerLetGo(int player)
{
    Actor *hero = &g.actors[(g.player_hero_bits[player] & 6) / 2];

    if (g.player_hero_bits[player] == 0)
        return;
    g.player_hero_bits[player] = 0;
    if (actor_in_play(hero) && hero->deed == DEED_NONE && !(hero->condition & AILMENTS_OUT_OF_HAND))
        HeroLetGo(hero);
    hero->player = 0;
    hero->player_waits = 0;
    if (!another_plays(player))
        PartyJoinOrLeave(0);
    HeroShowPlayers();
}
