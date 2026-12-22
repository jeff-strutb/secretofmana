/* players.h: the players and their heroes: the buttons on a map, changing the hero, joining and leaving. */
#ifndef SOM_ENGINE_PLAYERS_H
#define SOM_ENGINE_PLAYERS_H

#include "system/flow.h"
#include "system/state.h"

/* What keeps a hero from acting, so that no player can take him. */
enum { AILMENTS_OUT_OF_HAND = AILMENT_DEAD | AILMENT_ON_FIRE | AILMENT_BALLOON | AILMENT_PETRIFIED | AILMENT_FROZEN };

/* ---- on a map, each frame ---- */
void PlayerSteerHeroes(void);                   /* each player's buttons to his hero, or all forgotten while nobody may steer */
/* In one frame of five: rings, the change of heroes, joining and leaving. WAITING while a ring it opened is on the screen. */
Progress PlayerObeyMenuButtons(void);
void ObjectActOnButtons(void);                  /* the button for talking and striking, the charge */
void ObjectSteerHero(Actor *hero, u16 held);    /* speed, running and facing from the buttons */
void ObjectTalkOrStrike(Actor *hero);
void PlayerRunAll(void);                        /* who may start to run */

/* ---- between the files of the buttons ---- */
Actor *PlayerHero(int player);                  /* the hero he leads; NULL: none, or his buttons do not count now */

/* ---- who leads whom: takes hold at once, and the marks beside the hit points are written ---- */
void PartyJoinOrLeave(int player);              /* Start: he joins, or leaves unless he is the last. PartyJoinOrLeaveFar too */
bool player_may_join(int player);                /* he leads nobody, and Start would let him in now */
void HeroChangeForPlayer(int player);           /* the next hero whom nobody leads */
Actor *ObjectFindOtherHero(int player);         /* the one whose ring he opens in place of his own; NULL: none is free */
void HeroShowPlayers(void);                     /* the marks alone */

#endif
