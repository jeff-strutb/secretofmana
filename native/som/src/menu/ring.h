/*
 * ring.h: the ring menus: what their logic (rings) and their picture and text (ring-look) share.
 *
 * A ring menu holds the game until it closes: RingOpenMember, RingShopBuy, RingShopSell or RingForge is called each
 * frame until it is DONE. A routine below them that waits says WAITING and is called again in the next frame; what
 * it does first after a wait is RingFrame (menu/ring_wait.h).
 *
 * The original leaves the menu from deep inside by putting the stack back, when a setting opened a screen of its own.
 * Here that is the result RING_LEFT, which every routine on the way out hands up at once, its own step ended
 * (step_end) as if it were done. RingOpenMember is over with it: nothing that follows a closed ring is done.
 */
#ifndef SOM_MENU_RING_H
#define SOM_MENU_RING_H

#include "system/flow.h"
#include "system/state.h"
#include "data/data.h"
#include "menu/ring_look.h"
#include "menu/ring_menu.h"

typedef enum RingResult { RING_WAITING, RING_GOES_ON, RING_LEFT } RingResult;

/* What a shopkeeper says: only told, or asked. */
typedef enum RingTalk { RING_TALK_NONE, RING_TALK_TELLS, RING_TALK_ASKS } RingTalk;

typedef enum RingKind {
    RING_ITEMS, RING_MAGIC, RING_SETTINGS, RING_WEAPONS, RING_HELMETS, RING_ARMOUR, RING_ACCESSORIES, RING_KINDS
} RingKind;

/* data.ring_icons: where each kind begins */
enum {
    ICONS_SPELLS = 0,                   /* as data.spells */
    ICONS_ELEMENTS = 42, ICONS_WEAPONS = 50, ICONS_HELMETS = 122, ICONS_ARMOUR = 143, ICONS_ACCESSORIES = 164,
    ICONS_ITEMS = 185, ICONS_SETTINGS = 197, ICON_BIN = 204,
    ICONS_SHOP_CODES = -1               /* a shop's code for a thing, counted from 1, plus this */
};
enum { WEAPON_FORMS = 9 };

/* An entry of the ring's list: what stands there. */
typedef struct RingListed {
    RingIcon icon;                      /* the number of the picture alone, without a spell's bit 7 */
    u8 wearer;                          /* who has it equipped, the hero's number and one; 0 nobody */
    bool refused;                       /* it cannot be chosen now, and is grey */
    bool two_pictures;                  /* a spell whose icon changes between two pictures */
} RingListed;

/* An entry as it is on the screen. */
typedef struct RingEntry {
    s16 x, y;                           /* y RING_LINE_HIDDEN while it is outside */
    u16 look;                           /* as Sprite.look */
    u16 angle;                          /* a full turn is RING_FULL_TURN, 0 the top, clockwise */
    u8 mark;                            /* whose mark it bears, the hero's number and one; 0 none */
    bool blinks;                        /* picked, or asked about in a shop */
    bool two_pictures;
} RingEntry;

enum {
    RING_PLACES = 16,                   /* of the list: the marking of what is refused goes past the last entry */
    RING_ENTRIES = 12
};

/* whose an entry is, besides a hero's number */
enum { RING_NOBODYS = -1, RING_THE_BIN = -2 };

/* The targets of a spell or an item: up to three, and all of them at once. */
enum { RING_ALL_TARGETS = 3 };
typedef struct RingTargets {
    Actor *who[3];                      /* the heroes or the enemies, NULL for one who cannot be a target */
    int count;
    bool all_allowed;
    bool at_enemies;                    /* they are the enemies */
    int chosen;                         /* 0 to 2, or RING_ALL_TARGETS */
} RingTargets;

typedef struct Ring {
    RingMenuKind menu;
    bool stays_open;
    bool upper_palettes;                /* the icons use the sprite palettes 4 to 7, the marks 0 to 3; else the other way */

    /* whose it is */
    int player;                         /* who guides the menu */
    u16 pad;                            /* his buttons in this frame, BUTTON_ bits */
    u16 pad_before;                     /* and in the frame before */
    u16 pressed_early;                  /* the last press while the ring moved, obeyed when it stands still */
    int hero;                           /* whose ring is shown, BOY to SPRITE_CHILD */
    int opener;                         /* the hero of the player who opened the menu */
    int other_hero;                     /* the last one shown who was not the opener */
    Actor *keeper;                      /* the shopkeeper */
    const u8 *goods;                    /* the shop's list of codes */

    /* the ring shown */
    RingKind kind;
    RingListed list[RING_PLACES];       /* `count` entries; behind them, and only for ring_list.c, the end mark */
    RingEntry entries[RING_ENTRIES];
    int count;                          /* of entries */
    int entry;                          /* the place of the one at the top */
    bool no_controller_edit;            /* the ring of settings was made without it */
    bool no_action_grid;                /* and without this one */
    int turned;                         /* how far the list was turned when the ring opened */
    int smith_entry;                    /* the entry the smith's ring opens at */

    /* how it moves */
    RingMotion motion;
    int step;                           /* to the next kind of ring, 1, or the one before, -1 */
    int turn;                           /* -1 right, 1 left, 0 at rest */
    bool between;                       /* it stands between two entries */
    int turn_delay;                     /* frames a direction is still to be held before the ring turns on */
    int radius;
    s16 middle_x, middle_y;
    int blink;                          /* counts the frames of a picked entry's blinking, which is hidden from 5 to 9 */
    int picture_shift;                  /* added to the tiles of the spells with two pictures: 0 the first, 32 the second */
    int glow_shade;                     /* which of the ten colours of data.element_glow_colors the elements have; looking in
                                           vain for another hero's menu makes it 4, as the original counts in the same place */

    /* what is going on */
    bool caption_wanted;                /* the text of the chosen entry is to be written */
    bool window_was_open;               /* the text window stood before the menu, and stays after it */
    bool gear_changed;                  /* the ring stays as it is after a change of gear, or a no in a shop */
    bool armour_only;                   /* only the rings of armour, opened from the settings */
    bool spells_open;                   /* an element's spells, on the ring of magic */
    bool picking_target;
    RingTargets targets;                /* while picking_target */
    bool back_held;                     /* the button that goes back is down since the menu opened */
    bool refused;                       /* the choice was refused or called off */
    bool trading;                       /* a trade in a shop leaves the ring as it is */
    bool text_stays;                    /* the shopkeeper's text is not followed by the entry's */
    RingTalk talk;
    bool talk_waits;                    /* it is written, and the next press is for it */
    bool lets_go;                       /* only whether the buttons are up is looked at */

    /* the two picks of an exchange */
    bool first_picked;
    int first_pick;                     /* the entry's place on the ring */
    int first_owner;                    /* a hero's number, RING_NOBODYS or RING_THE_BIN */
    bool swaps;                         /* two heroes change what they have: the icons fly across */
    Actor *swap_first, *swap_second;    /* who had the first and the second pick */

    /* where each ring was left, kept from menu to menu */
    RingKind kind_left[HEROES];
    int items_left_at;
    int settings_left_at;
    int magic_left_at[HEROES];          /* counted among the elements the hero has spells of; none for the boy */
    u8 spell_left_at[HEROES][8];        /* for each element, 0 to 2 */
} Ring;
extern Ring ring;

static inline Actor *RingHero(void) { return &g.actors[ring.hero]; }

/* g.menu_action: what the menu ended with, and what g.menu_action_what, _who and _target then hold */
enum {
    ACTION_ITEM = 0,                    /* the item; the hero who uses it; the number of the actor it is for */
    ACTION_MAGIC = 1,                   /* the hero who casts */
    ACTION_WEAPONS = 2,                 /* who: a bit for each hero with another weapon */
    ACTION_NONE = 0x80,                 /* also the empty value of the other three */
    ACTION_SCREEN = 0xC0                /* a screen of its own was open */
};

/* the items the menu itself knows */
enum {
    ITEM_CANDY = 0, ITEM_CHOCOLATE, ITEM_ROYAL_JAM, ITEM_FAERIE_WALNUT, ITEM_MEDICAL_HERB, ITEM_CUP_OF_WISHES, ITEM_MAGIC_ROPE,
    ITEM_FLAMMIE_DRUM, ITEM_MOOGLE_BELT, ITEM_MIDGE_MALLET, ITEM_BARREL,
    ITEM_UNUSED_NUT             /* the game never gives it; the "New Game +" does (faerie coconut, stardust herb) */
};

#endif
