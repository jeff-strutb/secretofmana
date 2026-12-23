/* battle_messages.h: the one-line messages shown over the field, and the queue in which they wait. */
#ifndef SOM_BATTLE_MESSAGES_H
#define SOM_BATTLE_MESSAGES_H

#include "system/state.h"

/* The entries of data.battle_texts. */
typedef enum BattleText {
    TEXT_LEVEL_OF_SPELL,        /* " Lv" */
    TEXT_REACHES_LEVEL,         /* " reaches Lv" */
    TEXT_LEVEL_END,
    TEXT_WEAPON_SKILL_UP,
    TEXT_MAGIC_SKILL_UP,
    TEXT_HP,
    TEXT_MP,
    TEXT_MONEY_INSIDE,
    TEXT_THING_FOUND,
    TEXT_MAGIC_REPELLED,
    TEXT_GETS_WHACKED,
    TEXT_THING_NO_ROOM,         /* " won't fit" */
    TEXT_EXPERIENCE,
    TEXT_MONEY_TOTAL,
    TEXT_RECOVERY_FAILED,
    TEXT_MAGIC_FADED,
    TEXT_STILL_ALIVE,
    TEXT_NO_WALL_UNDO,
    TEXT_WINDOW_OPEN,           /* the scripts for the messages' window */
    TEXT_WINDOW_CLOSE,
    BATTLE_TEXTS
} BattleText;

/* ---- the queue ---- */
void TextQueueShowNext(void);                   /* once a frame: runs the text and shows the next message when it is time */
bool TextQueueEmpty(void);
void TextQueueReset(void);                      /* after a fight: empties the queue and settles the three heroes */
/* As a map starts and the fighting rules' variables are cleared: the count starts over, but only the first seven of the
   twelve places are emptied. A message that waited in a later one is shown when the queue comes to its place. */
void TextQueueStartMap(void);

/* ---- what is told; nobody whose name has a number above $82 gets a message of his strength, ailments or analysis ---- */
void TextSayRecoveryFailed(void);
void TextSayMagicFaded(const Actor *who);
void TextSayMoneyInside(int money);             /* in a chest */
void TextSayThingFound(int thing_name);         /* in a chest; the number of the thing's name */
void TextSayThingNoRoom(int thing_name);
void TextSayTrapName(const Actor *chest);
void TextSayStrengthChanges(const Actor *who, u8 changes);     /* a bit for each entry of data.strength_texts */
void TextSayMagicRepelled(void);                /* not while the same message waits */
void TextSayGetsWhacked(const Actor *who);
void TextSayAnalyzed(const Actor *who);         /* points, reward and weak elements */
void TextSayAilments(Actor *who, u16 begun);    /* the ailments that have just begun; no death of an enemy */
void TextSaySpellCast(const Actor *caster, int level);
void TextSayLevelUp(const Actor *who);
void TextSayWeaponSkillUp(const Actor *who);
void TextSayMagicSkillUp(const Actor *who, int level);
void TextSayRandomEffect(int outcome);          /* 0 to 8 */
void TextSayNoWallUndo(void);
void TextSayStillAlive(void);
void TextSayEnemyAttack(int attack);            /* 0 to 30 */

/* ---- what the tiles of the big enemies leave behind ----
   The line "sees the reaper!" is kept or dropped by two fields of the map's second layer (battle_messages.c). The original
   unpacked the tiles of the big enemies over them, and cleared them in the picture of a burst. SD2 has no such line. */
void TextTilesUnpacked(int number);             /* one of data.actor_tile_loads has been unpacked, the flyer's two too */
void TextBurstWiped(void);                      /* the picture of a burst has been cleared */

#endif
