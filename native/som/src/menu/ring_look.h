/* ring_look.h: how a ring looks and moves: its colours, icons, caption and flight. The ring itself is `ring` in
   menu/ring.h, which includes this file. */
#ifndef SOM_MENU_RING_LOOK_H
#define SOM_MENU_RING_LOOK_H

#include "data/tables.h"
#include "system/flow.h"
#include "system/state.h"
#include "video/video.h"

/* ---- motion (ring_motion.c) ---- */
/* where ring.motion (menu/ring.h) stands; the original's numbers */
typedef enum RingMotion {
    RING_AT_REST,
    RING_GROWS_OPEN,                    /* a new ring grows from the middle */
    RING_GROWS_AWAY,                    /* up was pressed: the old ring leaves outwards, and the next one grows open */
    RING_COMES_IN,                      /* a new ring comes in from outside */
    RING_SHRINKS_AWAY,                  /* down was pressed: the old ring closes, and the next one comes in */
    RING_OPENS,                         /* the menu's first ring, from outside */
    RING_CLOSES                         /* the menu's last, outwards */
} RingMotion;
enum { RING_FULL_RADIUS = 36, RING_FULL_TURN = 1024 };

/* The sprites a ring uses: the marks of the three wearers, the frame's four corners, twelve entries. */
enum { RING_MARK_SPRITES = 11, RING_FRAME_SPRITES = 14, RING_ENTRY_SPRITES = 18, RING_SPRITES_END = 30 };
enum { RING_LINE_HIDDEN = SPRITE_OFF }; /* the line of what is not shown */

/* A ring that comes from outside or goes there begins and ends out of sight. In a view larger than the original's screen that is so many
   steps further away. */
enum { RING_STEP_RADIUS = 10, RING_STEP_TURN = 18 };
int RingFurtherSteps(void);

/* Moves the ring on by one frame and draws it, opens the next ring when one has gone, and lets the icons glow. It waits
   where a held direction makes the ring pause at an entry, and for a frame when the menu's last ring has gone. */
Progress RingMove(void);

/* ---- icons (ring_icons.c) ---- */
/* sends the pictures of the entries in the list, or the three spells of an open element */
void RingSendIcons(void);
/* the frame and the marks */
void RingSendFrameTiles(void);
/* Up to twelve icons for the skill screens, by number: 0 to 7 the elements, from 8 on the weapons; NO_RING_ICON ends the
   list. The pictures go to TILES_MENU_SPRITES, in the ring's order from `tile` on, the colours to the last four sprite
   palettes. */
enum { NO_RING_ICON = 0xFF };
void RingLoadTwelveIcons(const u8 icons[12], int tile);

/* ---- colours (ring_colors.c) ---- */
/* the colours of the entries' icons, grey for those that cannot be chosen */
void RingColors(void);
/* the same for a list of icons that are on no ring, in the last four sprite palettes; shown at once */
void RingColorsOfTwelve(const RingIcon *icons, int count);
/* the glow of the magic ring; every frame */
void RingGlow(void);
/* the colours of the ring's own sprites or the shopkeeper, and the darkened screen */
void RingShopkeeperAndDarken(void);
/* The darkening alone: keeps the screen's colours and halves them. The first palette, the text window's, is halved
   only in its first colour. */
void RingDarkenScreen(void);
/* the kept colours back, but for the first palette's other than the first */
void RingLightenScreen(void);

/* ---- caption (ring_caption.c) ---- */
/* every frame of a ring menu: writes the caption when it is wanted, and lets a text that runs go on */
void RingCaptionFrame(void);
/* opens the text window for the menu, and closes it unless it was open before */
Progress RingOpenWindow(void);
Progress RingCloseWindow(void);
/* runs a text to its end */
Progress RingRunTextOf(const u8 *text);
/* waits until the text that runs has ended, one frame at least */
Progress RingWaitTextEnd(void);
/* gives the text engine a new text; one that is still running is broken off */
void RingStartText(const u8 *text);
/* the party's money, written anew in its window */
Progress ShopRingWriteMoney(void);
/* the place in its row of the bags of the entry at the top of an armour ring */
int RingEntryPlace(void);

/* ---- the caption's text (ring_numbers.c, shop_price_text.c), written at `to` with its end ---- */
/* what belongs behind the name of the entry at the top */
void RingCaptionNumbers(u8 *to);
void ShopRingWritePrice(u8 *to);
/* One digit, or a blank for a zero in front: `*started` is whether zeros count, and the first other digit sets it. Returns
   where the text goes on. */
u8 *RingWriteDigit(u8 *to, int digit, bool *started);

/* ---- a help for the game's makers (menu_place_digits.c) ---- */
/* the boy's place on the map in digits, if the event flag FLAG_SHOW_PLACE_FLAG asks for it */
Progress MenuShowPlace(void);

#endif
