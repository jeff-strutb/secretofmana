/*
 * state.h: the game's shared state, g, and the record of an actor.
 *
 * A field is one the original kept in work RAM and more than one routine reads, typed by what it holds.
 * docs/som/native/names.csv gives, for each name the reference C uses, the field that stands for it.
 * Not here: scratch (locals and parameters), what one file alone uses (static there), the spell effects'
 * own state (sprite/effects.h), the title program's (title/title.h), the sound driver's (sound/driver.h)
 * and the picture's (video/video.h).
 */
#ifndef SOM_STATE_H
#define SOM_STATE_H

#include "data/tables.h"
#include "system/types.h"
#include "video/video.h"

typedef struct Actor Actor;
typedef struct Place Place;

/* What an actor does: its movement, its start, a command of its script. */
typedef void (*ActorRoutine)(Actor *a);
/* One that answers whether a step is over; as a state routine, whether the actor itself is over and may go. */
typedef bool (*ActorTest)(Actor *a);

/* Tiles that are waiting to be sent for an actor's picture: the picture's data, or NULL for none. */
typedef const u8 *TileRef;

/* A box around a place: its middle from there, with sign, then its size; no size: no box. */
typedef struct Box {
    s8 x, y;
    u8 w, h;                    /* whole width and height */
} Box;

/* The sprites an actor with a program of its own is drawn with, made from its picture; some bosses change them after. */
typedef struct SpritePiece {
    s8 x, y;                           /* corner, from the actor's place */
    u16 look;                          /* tile and attributes, as in Sprite */
} SpritePiece;
typedef struct PieceList {
    int count;                         /* how many are shown */
    SpritePiece piece[32];
} PieceList;

/* What chooses an enemy's next script, one of SET_ENEMY_SCRIPTS; NULL when it has none now. */
typedef const u8 *(*ActorChoice)(Actor *a);

/* What starts the event of an object: a hero who is near, who touches it, who touches it face to face; or a player who speaks
   to it with a hero near, further off, or near and turned to it. The numbers are those of the maps' data. */
typedef enum EventBy {
    EVENT_BY_NOTHING, EVENT_BY_NEAR, EVENT_BY_TOUCH, EVENT_BY_FACING, EVENT_BY_SPEAKING_NEAR, EVENT_BY_SPEAKING_FAR,
    EVENT_BY_SPEAKING_FACING
} EventBy;

/* How far a hero is from an object, less the room their bodies take: 128 dots at most each way. */
typedef struct HeroGap {
    u8 across, down;
    bool hero_left, hero_above;
} HeroGap;

/* Colours of an object that move through sets of the colour table, or turn round among themselves. */
typedef struct ColourCycle {
    u8 flags;                   /* CYCLE_ bits */
    u8 first, last, now;        /* sets; when colours are turned round, the first and the last (now) of them */
} ColourCycle;
enum { CYCLE_RUNS = 0x80, CYCLE_ON_WAY_BACK = 0x40, CYCLE_TURNS_ROUND = 0x20, CYCLE_MARKS_HERO = 0x08, CYCLE_BACK_AND_FORTH = 0x01 };

/* What is to be done with the colours of such an enemy: two orders, the second looked at only
   when there is a first, and carried out before it. It is what
   palette_cycle is for everyone else, and the scripts' orders for colours write it by either name. */
typedef struct ColourOrders {
    u8 order, number;                  /* which change is wanted, 0 for none, and the number that goes with it */
    u8 second_order, second_number;
} ColourOrders;
_Static_assert(sizeof(ColourOrders) == sizeof(ColourCycle), "two names of the same four bytes");

/* What a boss, or another enemy with a program of its own (src/actor), keeps besides. */
enum { BOSS_OWN_SIZE = 128, TILE_SLOTS = 77, TILE_SLOT_FREE = 0x80 };
typedef struct Boss {
    u16 step_time;                     /* enemy's record: how many frames a step lasts at most, 0 for no limit */
    u8 palettes[4];                    /* in the record of an actor of bank C2: the sprite palettes it uses; 0
                                          ends the list */
    u16 body_size;                     /* in the record of an actor of bank C2: number of its body's size, an
                                          index into the tables of half sizes; 0 stands in no character's way */
    s32 place_x;                       /* place on the map across, 16 bits of dots and 16 of a dot */
    u16 pause;                         /* enemy's record: frames it rests before its next attack */
    s32 place_y;                       /* place on the map down, 16.16 */
    u8 struck_marks;                   /* actor record: bit 0 it was struck since its routine last looked */
    u8 second_mark;                    /* a mark a step of an enemy's script can wait for, cleared when it is
                                          found; nothing in the code sets it by itself */
    s32 speed_x;                       /* speed across, 16.16 */
    s32 speed_y;                       /* speed down, 16.16 */
    u16 variant;                       /* enemy's record: which variant of its kind it is */
    ActorRoutine step_routine;         /* run in each frame of a step, NULL for none */
    ActorTest step_condition;          /* says when a step is over, NULL for none */
    const ActorTest *end_routines;     /* its own routines for its end, in the order of its states from the fourth on;
                                          NULL: those all have in common */
    u16 barred_side;                   /* sides on which it was last barred: 1 right, 2 below, 4 left, 8 above */
    u16 touches;                       /* bits 0 to 3 the sides that touched a wall, as in barred_side; above them the
                                          number of a character it met */
    u16 burst_offset;                  /* enemy's record: how far below its place its burst starts */
    s32 altitude;                      /* height over the ground, 16.16 */
    u16 flags;                         /* ACTOR_ bits (actor/actor.h): how it is drawn and what may touch it */
    u16 end_event;                     /* in the record of an actor of bank C2: the event that follows its end, 0
                                          for none */
    const u8 *step_table;              /* enemy's record: address of the table of its steps */
    ActorRoutine vanish_routine;       /* run when a beaten enemy vanishes, NULL for none */
    u16 step;                          /* enemy's record: number of the step being played */
    u16 step_flags;                    /* enemy's record: bit 0 set, the step is not broken off for an attack */
    u16 mode;                          /* enemy's record: a word of its own, mostly the mode it is in, for some an
                                          angle, a side or a place */
    u16 spell_waits;                   /* enemy's record: 1 while a spell is ready to be let go */
    u16 mood;                          /* enemy's record: 0 attacking, 1 moving, 2 struck */
    s8 picture_shift_x, picture_shift_y;    /* added to the place of each of its sprites */
    u8 every_other_frame;              /* not 0 for one that is moved and drawn every second frame; bit 1 changes
                                          each time, and it has its turn while the bit is set */
    ActorTest routine;                 /* runs its state for this frame; true when the actor is to go */
    PieceList pieces;                  /* its sprites */
    ActorRoutine move_routine;         /* moves it each frame, NULL for none */
    u16 state;                         /* in the record of an actor of bank C2: number of its state, an index into
                                          its table of routines */
    u16 frames;                        /* enemy's record: frames counted in its present state */
    u16 look;                          /* LOOK_ bits (actor/actor.h): how its picture is shown, among them turned
                                          across and turned down */
    u16 animation;                     /* actor record: number of its animation */
    const u8 *animation_at;            /* where it goes on, in SET_ACTOR_ANIMATIONS */
    u16 animation_runs;                /* frames its picture is still shown; 0: for ever, the animation is over */
    const u8 *picture;                 /* what it shows now, in SET_ACTOR_PICTURES */
    u16 tile_and_palette;              /* in the record of an actor of bank C2: added to each sprite's look, bytes
                                          changed over and then doubled */
    s16 feet;                          /* in the record of an actor of bank C2: added to its place down when walls
                                          and characters are looked for */
    u16 shadow_size;                   /* actor record: size of its shadow, 0 for none */
    u16 nearest_hero;                  /* enemy's record: number of the character it is after */
    u16 hero_direction;                /* enemy's record: direction in which the character it is after lies */
    u16 rested;                        /* enemy's record: frames since its last attack, held against its pause */
    Actor *owner;                      /* whom a shot, a shadow or a loose part belongs to; whom its blows count for */
    const u8 *script;                  /* the script an enemy is playing, in SET_ENEMY_SCRIPTS */
    u8 spell_last_on_it;               /* number of the spell last cast on it, 0xFF for none; the zooming boss casts
                                          it back */
    u16 script_place;                  /* where in it the next step is read */
    ActorRoutine start_routine;        /* its kind's start, NULL for none */
    ActorChoice move_choice;           /* picks its moves */
    ActorChoice attack_choice;         /* picks its attacks */
    ActorChoice struck_choice;         /* gives the script when it is struck, NULL for none */
    const u8 *first_script;            /* the script it starts with */
    const u8 *struck_script;           /* the script when it is struck, if struck_choice is NULL */
    s32 rise;                          /* upward speed, 16.16 */
    union {
        u8 bytes[BOSS_OWN_SIZE];
        void *aligned;
    } own;                             /* what each kind keeps for itself, under a view of its own: a struct marked
                                          may_alias, held against this size, and an inline function that casts */
} Boss;

/* One sprite of a picture, 16 dots wide and high: its place from the picture's middle, its tile and how it is shown. */
typedef struct Piece {
    s8 x, y;
    u8 tile;                           /* low eight bits of the tile's number */
    u8 look;                           /* bit 0 the number's ninth bit, 1 to 3 palette, 4 and 5 priority, 6 turned over across, 7 down */
} Piece;
static inline u16 piece_look(Piece p) { return (u16)(p.tile | p.look << 8); }  /* as Sprite.look has it */
enum { BODY_PIECES = 12, HELD_PIECES = 10, HELD_TILES = HELD_PIECES * 4 };

/* A weapon in flight: thrown, shot, or on its way back. */
typedef struct Missile {
    u8 kind;                           /* 0 free, 1 straight, 2 of two pieces, from 3 on it turns and comes back */
    u8 wait;                           /* frames until it starts */
    u8 way;                            /* 0 up, 1 down, 2 right, 3 left */
    bool second_layer;                 /* the layer of the map it flies in */
    s16 x, y;                          /* place on the map; the height is already taken away from y */
    u8 height;                         /* over the ground */
    u8 lies_time;                      /* frames for which it still lies where it struck, 0 while it flies */
    u8 time;                           /* in the air, 255 at the end of its way; it slows down with it */
    u8 arc;                            /* place on its arc, from 128 on it sinks */
    u8 time_step;                      /* added to time and arc each frame; on the way back its speed */
    Piece piece;                       /* its sprite, or the first of its two */
    bool rains;                        /* "New Game +": an arrow that comes down from above */
    bool quick;                        /* the same: it turns round at the first hit */
} Missile;
enum { ACTOR_MISSILES = 3 };

/* How the picture of a spell gets to its targets and is shown there (spell_look_flight_kind). */
enum {
    SPELL_LANDS_AT_ONCE = 0,           /* no flight; 5 and more have none either */
    SPELL_WHOLE = 1,                   /* each shot shows the whole held picture */
    SPELL_TURNED = 2,                  /* three sprites, turned the way the shot flies */
    SPELL_SPARKING = 3,                /* the same, with sparks before the caster while the shots are slow */
    SPELL_TRAIL = 4,                   /* one after another at three points that come nearer to the target */
    SPELL_CHAIN = 5,                   /* on the target a chain of pieces comes out and is drawn in */
    SPELL_FROM_ABOVE = 7,              /* begins 64 dots over the target, then as 0 */
    SPELL_FIRST_SHOW = 8               /* from here on a show of its own comes first */
};

/* One of the three shots of a spell, kept with the caster while his effect is $E0. */
typedef struct Shot {
    u8 kind;                           /* SPELL_ kinds; 0 there is none, or it has arrived */
    u8 heading;                        /* 256 steps a circle, 0 to the right, 64 down */
    u8 speed;
    u8 top_speed;
    u8 wait;                           /* frames until it leaves */
    u8 rest_x, rest_y;                 /* eighths of a dot left over from the last step */
    s16 x, y;                          /* place from the caster */
    Actor *target;                     /* NULL for none; for a trail the first shot's is the one it is after */
} Shot;
enum { SPELL_SHOTS = 3 };

/* What a spell of kind SPELL_TRAIL keeps besides: a picture at each of the places of the three shots. */
typedef struct Trail {
    u8 next_point;                     /* 0 to 2: the point that is set next */
    u8 frames_left;                    /* of its script; at 2 and at 0 a point is set */
    struct {
        u8 first;                      /* its first piece among the 16 places for pieces, which are used in turn */
        u8 count;                      /* pieces */
        u8 count_next;                 /* the count it gets in the next frame */
    } part[SPELL_SHOTS];
} Trail;

/* What an actor was at when a spell or an item came over him; it comes back when that is over. */
typedef struct Kept {
    u8 deed, steps_away;
    s8 rise;
    s8 speed_x, speed_y;
    Actor *target;
    const u8 *script_back;             /* where the script goes on that had called another; the original has one word for this and target */
    ColourCycle part_cycle;
} Kept;

/* How the pieces of the picture of a spell on its target move. */
typedef enum HeldMotion {
    HELD_STILL,
    HELD_GLIDES,                       /* each to its place in the next step */
    HELD_IN_CHAIN                      /* SPELL_CHAIN: pieces come out one by one; other kinds: the picture and its double, turned over */
} HeldMotion;

/* A movement of all colours of the picture: what is added to each, or taken away, a step a frame. */
typedef struct ColourShift {
    bool on;                           /* moved_palettes are shown, not screen_palettes and sprite_palettes */
    bool sprites_too;                  /* the sprites' colours move with the layers' */
    bool goes_back;                    /* on the way to nothing, and then it is over */
    bool takes_away;
    struct { u8 red, green, blue; } now, end;       /* 0 to 31 each */
} ColourShift;

/* A hero's part of the status line. */
typedef struct HeroGauge {
    u8 tiles[5];                       /* the gauge of the charge, or how far the weapon has recharged */
    u8 column;                         /* cell of the text's map where his gauge begins, 32 a row from row 24 on: it lies in row 26, and
                                          his hit points a row above it; 0 when he is not shown */
    u8 level_tile, skill_tile;         /* level of the charge and of the skill */
    u16 colours[2][2];                 /* the gauge's two colours in even and in odd frames */
} HeroGauge;

/* Actor.effect: what an actor is under or is at. The highest three bits tell the kind. */
enum {
    EFFECT_NONE = 0,
    EFFECT_GATHERS = 0x20,             /* gathers power for a spell */
    EFFECT_NUMBER = 0x40,              /* a number over the head */
    EFFECT_CASTS = 0x80,               /* a hero, with the casting picture before him */
    EFFECT_ON_TARGET = 0xC0,           /* the picture of a spell or an item is on him */
    EFFECT_SHOTS = 0xE0                /* the shots of his spell are on their way */
};

/* The bits and numbers of the fields the fighting rules keep in an actor's record. */
enum {                                  /* Actor.condition: what ails it */
    AILMENT_FLINCHES = 0x0001,          /* struck, or held by an enemy; no ailment that is told of */
    AILMENT_FALLEN = 0x0002,            /* struck down for a moment; no ailment that is told of */
    AILMENT_TANGLED = 0x0004,           /* walks slowly and hits less often */
    AILMENT_SLOWED = 0x0008,            /* a sixteenth of the agility is gone */
    AILMENT_ASLEEP = 0x0010,
    AILMENT_FROZEN = 0x0020,            /* a snowman */
    AILMENT_PETRIFIED = 0x0040,
    AILMENT_CONFUSED = 0x0080,          /* the player's directions are turned round */
    AILMENT_BALLOON = 0x0100,
    AILMENT_TINY = 0x0200,
    AILMENT_BARREL = 0x0400,
    AILMENT_OTHER_SHAPE = 0x0800,       /* an enemy that has become another one */
    AILMENT_MOOGLE = 0x1000,
    AILMENT_POISONED = 0x2000,          /* this and the next take hit points one by one */
    AILMENT_ON_FIRE = 0x4000,
    AILMENT_DEAD = 0x8000,
    AILMENTS_DOWN = AILMENT_FLINCHES | AILMENT_FALLEN
};
enum {                                  /* Actor.ailment_timers: which ailments share one */
    TIMER_LOW,                          /* tangled to petrified */
    TIMER_CONFUSED,                     /* confused, balloon */
    TIMER_DOWN,                         /* flinches, fallen */
    TIMER_SHAPE,                        /* barrel, other shape, moogle; it does not end the barrel */
    TIMER_DRAIN,                        /* poisoned, on fire */
    AILMENT_TIMERS
};
enum {                                  /* Actor.magic: spells that raise or lower its values */
    MAGIC_DEFENCE_UP = 0x01, MAGIC_DEFENCE_DOWN = 0x02, MAGIC_EVADE_UP = 0x04, MAGIC_EVADE_DOWN = 0x08,
    MAGIC_HIT_UP = 0x10, MAGIC_HIT_DOWN = 0x20, MAGIC_ATTACK_UP = 0x40, MAGIC_ATTACK_DOWN = 0x80
};
enum {                                  /* Actor.shields */
    SHIELD_FELL_ASLEEP = 0x01,          /* the act of falling asleep is still to be told */
    SHIELD_OTHER_ATTACKS = 0x02,        /* an enemy that is attacked with other animations */
    SHIELD_CURE_TRIED = 0x04,           /* a message follows when an ailment is left */
    SHIELD_LIFE_CHANGED = 0x08,         /* died or rose; the act for it is still to be told */
    SHIELD_BARRIER = 0x10,              /* a wall that takes damage: wall_points, wall_strength */
    SHIELD_PLACE_MARKED = 0x20,         /* StatusPlaceMark has marked where he stood */
    SHIELD_SPELL_WALL = 0x40,           /* a wall that throws spells back: wall_count */
    SHIELD_CHEST = 0x80                 /* a beaten enemy that has become a chest */
};
enum {                                  /* Actor.changes: what is to be made anew */
    CHANGED_KIND = 0x01, CHANGED_AILMENTS = 0x02, CHANGED_LOOK = 0x04, CHANGED_ALL = 0x07
};
enum {                                  /* Actor.marks */
    MARK_SPECIAL = 0x01,                /* one of three enemies that hold things and move as the heroes do */
    MARK_ACTED_ON = 0x02,
    MARK_AT_CHEST = 0x04,
    MARK_TELL_SCRIPT = 0x08,            /* a grave ailment has begun and its script is to be broken into */
    MARK_WAITS_FOR_SPELL = 0x10,
    MARK_NO_FIGHTER = 0x20,             /* has no fighting values */
    MARK_BOSS = 0x40,                   /* its weapon is in the bosses' table, and its death ends the fight */
    MARK_HERO = 0x80
};
enum { ACT_NONE = 0xFF };               /* Actor.act; the acts are in menu/actor_acts.h */
enum { ACTOR_NOBODY = 0xFF, KILLER_NONE = 0x0F };   /* attacker and turn_targets; killer */
enum { WEAPON_KINDS = 8, SPIRITS = 8 };

/* Actor.plane: which of the map's grounds an object is on */
enum {
    PLANE_LEVEL = 0x03,                /* 0 to 3; bit 0 is also the drawing list the object is in */
    PLANE_CROSSING = 0x08,             /* it stands on a tile that joins the two levels */
    PLANE_SECOND = 0x80                /* it walks on the map's second layer */
};

/* One frame of an object's animations: which picture of its kind's body it shows, and the picture's own turning. */
typedef struct FrameEntry {
    u8 flips;                          /* bits 6 and 7: turned over across and down */
    u8 picture;
} FrameEntry;

/* Actor.body_traits */
enum {
    TRAIT_GROUND_EVENTS = 0x80,        /* events of the ground work for it */
    TRAIT_FACES_UP = 0x40,             /* it always faces up */
    TRAIT_NO_WALK = 0x20               /* it has no walking animation */
};

/* Everyone and everything on a map: the three heroes, then enemies, people and things. */
struct Actor {
    u8 state;                          /* 0 record not in use, 1 in play and drawn, bit 7 out of play */
    u8 effect_done;                    /* for an enemy whose effect other code looks after: 1 a number is over, 2
                                          a spell is over */
    s16 x;                             /* place on the map in dots, across */
    s16 y;                             /* place on the map in dots, down */
    s8 speed_x;                        /* speed across in dots a frame, to the left below 0 */
    s8 speed_y;                        /* speed down in dots a frame, upwards below 0 */
    s8 rise;                           /* speed upwards, added to lift; it sinks below 0 */
    u8 stun;                           /* frames until the object can act again */
    u8 plane;                          /* which ground it is on: PLANE_ bits */
    u8 new_frame;                      /* not zero when the body has a new frame and what is held must be made anew */
    u8 look_flags;                     /* bit 7 not drawn, 6 the body flickers, 5 what is held flickers, 1 and 0
                                          it trembles */
    u8 hidden;                         /* not zero for an object that is not to act or cast a shadow */
    u8 facing;                         /* the way it faces: FACING_ values (engine/objects.h) */
    u8 animation;                      /* number of the animation, bit 7 from the common list */
    u8 frame_time;                     /* frames until the next step of the animation */
    s8 slant;                          /* walking at a slant: 1 down with right or up with left, -1 the other
                                          two, 0 straight on */
    const u8 *script_next;             /* the animation's next step, in SET_OBJECT_ANIMATIONS */
    const u8 *script_start;            /* the animation's first step */
    u8 charge_step;                    /* in a hero's record: step of the weapon's charge, 0 to $2C; while it goes
                                          on he creeps */
    u8 charge_level;                   /* in a hero's record: level the weapon's charge has reached so far */
    u8 deed;                           /* in an actor's record: 0 free, $20 strikes, $80 strikes the charged blow */
    bool runs;                         /* the hero runs: his player keeps the button held, or he has just started */
    u8 buttons;                        /* BUTTON_X, BUTTON_L and BUTTON_R (input/controls.h) as his player holds them */
    u8 charge_wait;                    /* in a hero's record: frames until the charge's next step */
    s16 screen_x;                      /* place on the screen, across */
    s16 screen_y;                      /* place on the screen, down */
    u8 held_form;                      /* first byte of the held picture's frame data */
    s8 held_shift_x, held_shift_y;     /* shift of the held picture for this frame, -8 to 7; 0 but for the second and third
                                          hero; the original: two digits of a byte, down in the high one */
    u8 frame;                          /* number of the frame shown, in frame_list, shift_list and held_list; the original:
                                          times two */
    u8 flags;                          /* flags of the animation step, one place up: bits 6 and 7 turn the picture
                                          over */
    u8 met_flags;                      /* bits 0 and 1 stopped across and down by another object, 2 and 3 pushed
                                          across and down, 7 it can be pushed */
    const FrameEntry *frame_list;      /* the body's frames for the object's shape */
    u8 player;                         /* 1 to 3: the player who leads this hero, 0 for none (the original has 4 for the third) */
    u8 blocked;                        /* how often a follower could not get on; at 6 a way round is looked for */
    u8 detour_and_hits;                /* for a follower who is stuck, bit 0 the side on which he looks for a way
                                          round; for one whose missiles fly, a bit for each opponent they have met */
    u8 set_animation;                  /* animation that goes before all others, 0 for none */
    u16 animated;                      /* facing in the low and animation in the high byte as they are now
                                          running, to notice a change; ANIMATE_ANEW: whatever comes next is
                                          started */
    bool leaves_for_good;              /* an object that a script called or changed into another: far off the
                                          screen it goes and does not come back */
    u8 body_set;                       /* SET_PERSON_FRAMES or SET_ENEMY_FRAMES: where the frames of its body lie. Given with the
                                          record (heroes, people and MARK_SPECIAL have the first); it stays when the object
                                          turns into another kind */
    Place *place;                      /* its entry in the table of the map's objects */
    u8 pace;                           /* 0, or how many frames pass between two steps */
    u8 pace_count;                     /* counts those frames */
    u8 tremble_time;                   /* frames for which the object still trembles */
    s8 pushed_x;                       /* speed across at which it is pushed: 1 or -1 */
    s8 pushed_y;                       /* speed down at which it is pushed: 1 or -1 */
    u8 place_kind;                     /* its kind as the map's table has it, or what a script turned it into */
    u16 event;                         /* number of the object's event */
    EventBy event_by;                  /* what starts it */
    bool can_be_pushed;                /* a hero who walks into it moves it */
    u8 forced_frame;                   /* frame to show while object_forced_time runs */
    u8 forced_time;                    /* frames for which object_forced_frame is shown */
    bool event_waits;                  /* an event that waits for the actors has to wait for this one */
    bool asleep;                       /* far off the screen: its record may be filled with another */
    bool scriptless;                   /* its script does not run */
    bool stays;                        /* it does not go to sleep off the screen */
    s16 lift;                          /* height over the ground that comes on top of height: 0 to 127, but for enemies with
                                          a program of their own any number their setup gives */
    u8 colour_pace;                    /* frames that pass between two steps of its few moving colours, 0 to 15 */
    u8 colour_wait;                    /* how many of them are left */
    u8 ground;                         /* what the ground of the tile it stands on does: its kind in bits 4 to 7, 2 stairs,
                                          3 carries along, 4 sounds, 13 an event; how in bits 0 to 3 */
    u8 ground_event;                   /* the byte behind it in the tile's ground: the higher digits of the event's number,
                                          whose lowest is bits 0 to 3 of `ground` */
    bool tile_calls;                   /* a led hero has stepped on a tile that takes the party back out of the map */
    u8 tile_new;                       /* tile a led hero has just stepped on */
    u8 tile;                           /* number of the map's tile the object stands on */
    u8 ground_seen;                    /* first byte of the ground under the object when it was last looked at, to
                                          notice a change */
    u8 near_marks;                     /* a bit for each hero who is near, and in bits 3 to 5 for each who touches
                                          it */
    u8 effect_colours;                 /* row of colours in effect_colours for the effect the object is under */
    HeroGap gaps[3];                   /* how far each of the three heroes is from it; made only for those it is
                                          compared with */
    u8 hit_by;                         /* a bit for each opponent who has hit this one */
    u8 has_hit;                        /* a bit for each actor this one has hit; in the high half whose weapon or
                                          second box did */
    Actor *pusher;                     /* record of the hero who pushes this object */
    u8 steps_away;                     /* not zero while the animation goes through steps somewhere else and
                                          will come back */
    const u8 *steps_back;              /* where it comes back to */
    Actor *target;                     /* record of the actor this one attacks */
    u8 effect;                         /* EFFECT_ kinds */
    bool missiles_fly;                 /* while one of the object's missiles is in the air */
    bool effect_tiles_new;             /* the number over a boss, or its effect, has new tiles to send */
    u8 shot_shape;                     /* kind of the missiles its weapon sends out, 0 for none */
    Missile missiles[ACTOR_MISSILES];
    u8 walk_length;                    /* length of the walk the script ordered */
    bool may_run;                      /* in a hero's record: he may run while the button is held */
    u8 figure_time;                    /* in a hero's record: counts to 16 while his recharge figure stays, 0 for none; the
                                          original: the high digit of may_run's byte */
    bool order_done;                   /* the script's order is carried out */
    const u16le *action_list;          /* animations of the object's deeds, three links each as in animation_list; a hero has
                                          his own for each shape */
    bool walking;                      /* it walks by its script */
    u8 shape;                          /* number of the object's shape */
    u8 colours;                        /* number of the object's colours, 0 for those of its kind */
    const u16le *held_list;            /* for each frame the link of what is held: in SET_HELD_FRAMES, but in
                                          SET_CASTING_FRAMES while it casts and SET_SPELL_FRAMES under a spell or with shots flying */
    TileRef held_tiles[HELD_TILES];    /* tiles to send for the held picture, four a piece; NULL for an empty one */
    TileRef body_tiles[BODY_PIECES * 4]; /* tiles to send for the body, four a piece; NULL for an empty one */
    u8 body_traits;                    /* TRAIT_ values of the object's kind */
    const u16le *person_list, *enemy_list;     /* of its kind: for each picture of the body the link of its frame, in either
                                          set; body_set says which counts */
    u8 height;                         /* height over the ground, 0 to 127 */
    bool has_shadow;                   /* such an object is also held up by walls and stands in the way of others */
    const u16le *animation_list;       /* links of the object's animations in SET_OBJECT_ANIMATIONS, three each: up, down and
                                          sideways */
    const u16le *kind_action_list;     /* the same for the deeds of the object's kind; a hero has 40 animations there for each
                                          shape */
    const FrameEntry *frame_list_first; /* an enemy's frame_list while it holds the first of its two weapons */
    const FrameEntry *frame_list_second; /* the same while it holds the second one */
    const u8 *shift_list;              /* in a hero's record the held picture's shift for each frame, two signed digits: down,
                                          across */
    const u8 *body_source;             /* the tiles of the object's kind, from which the body's frames count */
    u8 body_pieces;                    /* number of pieces of the body */
    u8 held_pieces;                    /* number of pieces of the held picture */
    bool charges_alone;                /* a hero whom no player leads charges his weapon by himself */
    u16 held_tile;                     /* first tile and attributes of the held picture */
    u8 flips;                          /* bits 6 and 7: how the body's frame is turned over */
    u8 shadow_size;                    /* size of the shadow, 0 to 3 */
    u16 body_tile;                     /* first tile and attributes of the body */
    u8 player_waits;                   /* number of the player who gets this hero back once he can act again */
    bool held_last_block;              /* the last two pieces of the held picture are to be sent by themselves */
    u8 priority;                       /* 0 as in the tile word, else changes the priority bits */
    Piece body_list_made[BODY_PIECES]; /* the body's pieces */
    Box strike_box;                    /* box that strikes */
    Box body_box;                      /* box that can be struck */
    Box guard_box;                     /* second box of the body; for a boss the one that stops a blow */
    Piece held_list_made[HELD_PIECES]; /* the held picture's pieces */
    u8 colours_at;                     /* where its 15 colours lie: number of the first in sprite_palettes and
                                          sprite_palettes_plain */
    u16 *few_colours_at;               /* where in sprite_palettes the five colours of its weapon or effect lie */
    const u8 *effect_script;           /* the next step of the script of the effect it is under, in SET_SPELL_SCRIPTS */
    const u8 *effect_script_start;     /* where the script of flying shots starts over from */
    union {
        ColourCycle palette_cycle;     /* the movement of all its colours */
        ColourOrders colour_orders;    /* the same of a boss, or another enemy with a program of its own */
    };
    ColourCycle part_cycle;            /* the same for a few colours only, at the pace of colour_pace */
    bool spell_waits;                  /* a spell has landed on it and its picture is still to be shown */
    u8 spell_kind;                     /* kind of the spell that has landed: SPELL_LANDS_AT_ONCE and so on */
    u8 spell_number;                   /* number of the spell that has landed */
    u8 spell_power;                    /* its level, 0 to 8 */
    bool spell_on_several;             /* it went to more than one target */
    Actor *spell_caster;               /* who cast the spell that has landed, or used the item */
    u8 cast_power;                     /* level of the spell the object casts itself, 0 to 8 */
    bool cast_on_several;
    Shot shots[SPELL_SHOTS];           /* the caster's: his spell on its way */
    Trail trail;
    u8 landed_kind;                    /* the target's: kind of the spell whose picture is on it; 0 for an item */
    HeldMotion held_motion;            /* the same: how the pieces of that picture move */
    u8 chain_next;                     /* how many of the waiting pieces have come out */
    u8 chain_shown;                    /* how many pieces are shown, 10 at most */
    u8 chain_left;                     /* how many are still to come */
    u8 chain_place;                    /* which of the ten shown is replaced next */
    s16 free_x;                        /* place of a picture that is apart from its object: an effect's, a number's */
    s16 free_y;
    s8 free_speed_x;                   /* dots it moves */
    s8 free_speed_y;
    u8 free_pause;                     /* frames between two moves */
    u8 free_pause_left;                /* counts those frames down */
    struct {
        u8 pace;                       /* added to the phase each frame */
        u8 height;                     /* of the swing */
        u8 phase;                      /* 256 steps a swing */
        u8 time_left;                  /* counts down once it has come to rest, 0 before */
    } number_swing;                    /* a number over the head */
    u8 used_item;                      /* number of the item used on the object, looked at when its effect is
                                          over; 0 for a spell */
    Kept kept;                         /* while a spell or an item is on it */
    u8 order;                          /* order the object's script gave last, an ActorOrder (sprite/script_run.h) */
    u8 order_values[3];                /* what belongs to that order: an animation or a kind; for a walk the sides,
                                          the animation and the length */
    const u8 *script_at;               /* where its script goes on, in SET_ACTOR_SCRIPTS */
    u8 script_counters[4];             /* the script's four counters, 0 to 15 */
    s16 kept_x;                        /* place across that the script kept, to see whether the actor moved */
    s16 kept_line;                     /* line where it was seen then */
    bool charge_ordered;               /* its script has ordered to charge the weapon and not ended that */
    bool follows;                      /* a hero whose script stands still because he only follows */
    u8 script_depth;                   /* how many returns its script has stacked, 15 at most */
    const u8 *script_returns[16];      /* where they lead */
    /* a "New Game +" alone (plus/strikes.c, plus/blocking.c, engine/weapon_charge.c) */
    u8 strike_shown;                   /* 0, or one more than the PlusScript he strikes with now (that for facing up) */
    bool blocks;                       /* he holds his weapon against blows */
    u8 block_lasts;                    /* frames for which he still does when the button is let go */
    u8 block_left;                     /* frames until holding on tires him */
    u8 charge_skips;                   /* which frames the charge of a middle level leaves out: 2 the next one */
    /* from here to `boss` the part of the fighting rules, which StatusRecordClear() empties as a whole: nothing else may
       stand among these fields */
    u8 spell;                          /* number of the spell it casts */
    u8 spell_level;                    /* in an actor's record: level its spell is cast with, 0 to 8 */
    u8 spell_reached[3];               /* in an actor's record: numbers of those its spell has already worked on,
                                          $FF for a free place */
    u8 show_number;                    /* how the waiting number is shown: $D0 damage, $D8 healing, $E0 magic
                                          points lost, $E8 magic points given, 0 for none */
    u8 spell_target_count;             /* how many its spell is shared among */
    u8 spell_spirit;                   /* spirit of the spell the actor casts; cleared when an enemy prepares one */
    u8 spell_targets[3];               /* whom its spell goes to, in the low three bits 1 for the first record, 0
                                          for nobody */
    u16 number;                        /* the number to show over its head, as show_number says */
    u32 next_level_at;                 /* in a character's record: experience the next level takes */
    u8 kind;                           /* what it is, below $80 a monster, $80 to $82 the heroes, others above */
    u8 level;                          /* in an actor's record: level less one; one that waits for a spell gets
                                          the spell's number here */
    u16 hit_points;                    /* hit points now */
    u16 hit_points_most;               /* hit points when unhurt */
    u8 magic_points;                   /* magic points the actor has */
    u8 magic_points_most;              /* magic points when none are spent */
    u8 strength;                       /* in an actor's record: strength, 1 to 99 */
    u8 agility;                        /* agility */
    u8 constitution;                   /* in an actor's record: constitution */
    u8 intelligence;                   /* in an actor's record: intelligence */
    u8 wisdom;                         /* in an actor's record: wisdom */
    u32 experience;                    /* in a character's record his experience, in an enemy's what it is worth */
    u16 condition;                     /* what ails it: AILMENT_ bits */
    u8 family;                         /* what kind of being it is; bit 5 the undead, bit 6 one that turns the
                                          draining of magic points round */
    u8 elements;                       /* its own elements, which it resists */
    u8 weapon_elements;                /* in an actor's record: elements of its blows in bits 0 to 5; bit 6 drains
                                          hit points, bit 7 the Mana Sword */
    u8 critical;                       /* in an actor's record: chance of a critical hit, in 256 */
    u8 hit_percent;                    /* in an actor's record: hit percentage */
    u8 attack;                         /* in an actor's record: attack, weapon and strength together */
    u16 weapon_ailments;               /* in an actor's record: ailments its weapon can give */
    u8 charge;                         /* how far the actor's weapon is charged for a stronger blow */
    u8 weapon_skill;                   /* in a character's record: skill level with the weapon in hand */
    u8 weapon_magic_left;              /* in an actor's record: blows for which the magic on its weapon lasts */
    u16 condition_before;              /* in an actor's record: the ailments at the last turn */
    u8 weak_elements;                  /* elements that hurt it twice as much, bits 0 to 5; the original's word had
                                          kinds of being below them, always 0 */
    u8 resisted_elements;              /* elements that hurt it half as much; the original's word likewise */
    u8 evade_percent;                  /* in an actor's record: evade percentage */
    u16 defence;                       /* in an actor's record: defence against blows */
    u8 magic_evade_percent;            /* in an actor's record: evade percentage against magic */
    u16 magic_defence;                 /* in an actor's record: defence against magic */
    u16 guarded_ailments;              /* in an actor's record: ailments that cannot take hold */
    u8 turn_targets[2];                /* numbers of the two actors it turns to, $FF for nobody */
    u8 sure_criticals;                 /* how many of its next blows are sure to be critical, 0 to 15; the high half
                                          of the original's byte */
    u8 weapon_magic;                   /* strength of the magic on its weapon, 0 to 9; the low half of that byte */
    u8 blow_sound;                     /* in an actor's record: sound of the blow it was dealt */
    u8 magic;                          /* magic on it, two bits for each of four kinds: MAGIC_ bits */
    u8 shields;                        /* SHIELD_ bits */
    u8 ailment_timers[AILMENT_TIMERS]; /* time left of the ailments, one for each group: TIMER_ */
    u8 attack_magic_time;              /* in an actor's record: time left of the magic on its attack */
    u8 wall_count;                     /* in an actor's record: how many spells the wall around it still throws
                                          back */
    u8 look_timer;                     /* in an actor's record: counted down each turn; at its end a dead
                                          character's look becomes $F1 */
    u8 hit_magic_time;                 /* in an actor's record: time left of the magic on its hit percentage */
    u8 evade_magic_time;               /* in an actor's record: time left of the magic on its evade percentage */
    u8 defence_magic_time;             /* in an actor's record: time left of the magic on its defence */
    u16 wall_points;                   /* in an actor's record: damage the wall around it can still take */
    u8 wall_strength;                  /* in an actor's record: what the wall around it takes off a blow */
    u16 barrier_ailments;              /* what they get from it: AILMENT_ bits */
    u8 fire_barrier;                   /* "New Game +": how many who strike it the barrier of fire around it still burns; 0: the
                                          barrier is one that takes damage */
    u8 spell_wait;                     /* "New Game +": in a hero's record: frames until he can cast again */
    bool spell_quick;                  /* his spell was chosen without the ring: he waits less */
    u8 weapon_skills[WEAPON_KINDS];    /* a hero's skill level with each kind of weapon, 0 to 8; an enemy has one
                                          level, in the first (the original kept two in a byte) */
    u8 magic_skills[SPIRITS];          /* a hero's skill level with each spirit, 0 to 8; an enemy has one level, in
                                          the first (the original kept two in a byte) */
    u8 spells_known[8];                /* in a hero's record: the spells he has of each element, bits 0 to 2 the
                                          sprite child's, 3 to 5 the girl's */
    u8 chest_outcome;                  /* in a chest's record: what happens when it is opened; the original kept it
                                          and drop_weapon in the place of money */
    u16 money;                         /* in an enemy's record: money it is worth */
    u8 drop_weapon;                    /* in a chest's record: the weapon whose orb it holds */
    u8 chest_kind;                     /* in an enemy's record: which look its chest has, 0 to 15 */
    u8 drop_number;                    /* in a chest's record: which of data.drops it holds, the number of the enemy
                                          that left it; the original kept it in the place of chest_kind */
    u8 chest_thing;                    /* "New Game +": in a chest's record: the thing it kept because the pack had no room for it, 0 for
                                          none */
    u8 chest_chance;                   /* in an enemy's record: chance in 64 of leaving a chest; bit 6 always */
    u8 chest_effect;                   /* in an enemy's record: what the chest does, plus 1; 0 leaves it to chance */
    u8 weapon_skill_points[WEAPON_KINDS]; /* in a character's record: points towards the next skill level with each
                                          weapon */
    u8 magic_skill_points[SPIRITS];    /* in a character's record: points towards the next skill level with each
                                          spirit */
    u8 armour[3];                      /* in a character's record: numbers of the three pieces of armour */
    u8 weapon_in_hand;                 /* number of the weapon in hand, or the kind of the object */
    u8 weapon_type;                    /* which of the eight kinds of weapon a hero has in hand; the shape of what an
                                          enemy holds */
    bool second_in_hand;               /* an enemy holds the second of its two weapons; bit 7 of the original's
                                          weapon_type */
    u8 act;                            /* act that waits to be done, $FF for none */
    u8 extra_force;                    /* in an actor's record: its square is added to a blow at full strength */
    u8 name;                           /* number of the actor's name; $80 to $82 are the party */
    u8 first_weapon;                   /* number of its weapon, or of the first of the two an enemy can hold */
    u8 second_weapon;                  /* number of what it holds while second_in_hand is set */
    u8 killer;                         /* in an actor's record: number of the one who gets the reward for it, $0F
                                          for none */
    u8 recharge;                       /* counts down while a hero's weapon recharges */
    u16 condition_in_force;            /* in an actor's record: the ailments that were last put into force */
    u8 attacker;                       /* in an actor's record: number of the one who hit it last, $FF for none;
                                          for one who opens a chest the chest's number */
    u16 damage;                        /* in an actor's record: damage still to be worked in */
    u16 healing;                       /* in an actor's record: hit points still to be given */
    u8 magic_loss;                     /* in an actor's record: magic points still to be taken */
    u8 magic_gain;                     /* in an actor's record: magic points still to be given */
    u8 ailment_chance;                 /* in an actor's record: chance in 100 that its weapon's ailments take hold */
    u8 rest;                           /* in an actor's record: turns for which nothing is worked in */
    u8 changes;                        /* what has changed about it: CHANGED_ bits */
    u8 marks;                          /* what it is and what goes on with it: MARK_ bits */
    u8 effect_turns;                   /* in an actor's record: turns for which object_effect has been $20; at 64
                                          that effect is ended */
    u8 magic_forces[2];                /* in an enemy's record: strength of its spells, first those by
                                          intelligence, then those by wisdom */
    Boss boss;
};

enum { HEROES = 3, ACTORS = 12, ENEMIES = 3 };      /* actors[0 to 2] the heroes, [3 to 5] enemies on a map with fights */
enum { BOY = 0, GIRL = 1, SPRITE_CHILD = 2 };

/* An entry of the table of the map's objects. */
typedef enum PlaceState { PLACE_FREE, PLACE_WAITS, PLACE_IN_PLAY } PlaceState;     /* no object; one that may appear; one that is there */
struct Place {
    PlaceState state;
    Actor *actor;                       /* the object in play */
    u8 flag, flag_least, flag_most;     /* the event flag that decides whether it is there, and for which of its values */
    u8 tile_x, tile_y;                  /* where it appears, in fields of 16 dots, 0 to 127 */
    bool second_plane;                  /* it stands on the map's second layer */
    u8 facing, palette;                 /* how it stands at first; which of the four palettes for objects */
    u8 cover;                           /* whether the layers cover it: 0 to 3 as the ground says, 4 to 7 fixed */
    u8 kind;
    u16 event;                          /* number of its event */
    EventBy event_by;
    bool can_be_pushed;
    bool scriptless;                    /* its script does not run */
    bool stays;                         /* it appears wherever the screen is and does not go to sleep off it */
};
enum { PLACES = 48 };

/*
 * A place in the party's bags. The original has one byte for it, which only the saved game keeps: $FF free, $FE closed;
 * else for armour and weapons the thing in bits 0 to 5 and the wearer in bits 6 and 7, for items the thing in bits 0
 * to 4 and the count in bits 5 to 7.
 */
typedef struct PackPlace {
    u8 thing;                          /* armour: its number, helmets from 1, armour from $16, accessories from $2B;
                                          items: 0 to 11; weapons: how far this kind is forged, 0 to 8; or PACK_FREE
                                          or PACK_CLOSED */
    u8 wearer;                         /* armour and weapons: who wears or holds it, actor number and one; 0 nobody */
    u8 count;                          /* items: how many, 1 to 4, the count itself and not one less */
} PackPlace;
enum {
    PACK_FREE = 0xFF,                  /* nothing there; wearer and count are 0 */
    PACK_CLOSED = 0xFE,                /* the twelfth place of each row of armour, which can never be used and is not
                                          the same as free; wearer and count are 0 */
};
/* Where each kind begins. A row of armour has 11 places to use and the closed one; there is one place for each of
   the eight kinds of weapon. */
enum {
    PACK_HELMETS = 0, PACK_ARMOUR = 12, PACK_ACCESSORIES = 24, PACK_ITEMS = 36, PACK_WEAPONS = 48, PACK_PLACES = 56,
    PACK_ROW_USED = 11, PACK_ITEM_PLACES = 12
};

/* Places among the event flags that have a meaning of their own. */
enum {
    FLAG_AT_MARKED_PLACE = 0x03,           /* cleared when a hero leaves the place StatusPlaceMark has marked */
    FLAG_PACK_OR_MONEY_REFUSAL = 0x0F,     /* 0 when the last thing got or paid for went through, 1 no room for armour or no */
    FLAG_MANA_SEEDS = 0x90,                /* state of the eight Mana Seeds; 1 counts as Mana power */
    FLAG_WEAPON_LEVELS = 0xB0,             /* level each kind of weapon has been forged to, one less than shown; a skill can */
    FLAG_WEAPON_ORBS = 0xB8,               /* orbs found for each kind of weapon, one less than shown; the weapon can be for */
    FLAG_WEAPON_ORBS_MOST = 0xC0,          /* limit of the orbs for each kind of weapon */
    FLAG_SHOW_PLACE_FLAG = 0xF5,           /* not 0: the boy's place on the map is shown in digits while a ring is open */
    FLAG_LEFTOVER_CALL_FLAG = 0xF6,        /* not 0 would call leftover_call_target when a menu that takes the whole screen  */
    FLAG_FRAMELESS_WINDOW_FLAG = 0xF8,     /* not 0 would open windows without a frame and with background pattern 4; nothin */
    FLAG_ENEMY_EXTRA_FORCE = 0xFB,         /* the extra force of enemies; its square is added to a blow */
    FLAG_HERO_EXTRA_FORCE = 0xFC,          /* the extra force of the characters; its square is added to a blow */
    FLAG_ACTORS_HALTED = 0xFF,             /* the last of the story's flags: with bit 0 set the big enemies stand still */
};

/* How a map is left, leave_way. A walk goes to the edge of the screen, steps only a stretch. */
enum {
    LEAVE_BY_FADE,                         /* the screen just darkens */
    LEAVE_BY_WALK_UP, LEAVE_BY_WALK_DOWN, LEAVE_BY_WALK_RIGHT, LEAVE_BY_WALK_LEFT,
    LEAVE_BY_DOOR,                         /* 5 to 10: the kinds of door */
    LEAVE_BY_STEPS_UP = 11, LEAVE_BY_STEPS_DOWN, LEAVE_BY_STEPS_DOWN_LEFT, LEAVE_BY_STEPS_UP_RIGHT,
    LEAVE_BY_STEPS_DOWN_RIGHT, LEAVE_BY_STEPS_UP_LEFT,
    LEAVE_BY_FADE_AFTER_WALK = 30,         /* when the led hero stands still again */
    LEAVE_BY_NOTHING = 31                  /* dealt with, only the fade goes on */
};
enum { ARRIVE_AS_BEFORE = 0xFF };

/* Bits of leave_state; 0 while the party is simply on the map. */
enum {
    LEAVING_FOR_SHOW = 0x01,               /* with LEAVING_FOR_FLIGHT: a flight that goes by itself */
    LEAVING_WALKS = 0x20,                  /* the party walks a stretch by itself */
    LEAVING_MAP = 0x40,
    LEAVING_FOR_FLIGHT = 0x80
};

/* What is noted of a map for the way back to it. */
typedef struct MapReturn {
    u16 scroll_x, scroll_y;                /* of the first layer */
    u16 second_scroll_x, second_scroll_y;
    u16 map;
    struct { u8 x, y; bool second_plane; } places[PLACES];     /* of each entry of g.places, in fields */
} MapReturn;

/* What the running event is doing. It outlives a change of maps. */
typedef enum EventState {
    EVENT_NONE, EVENT_READS, EVENT_WAITS_GATHER, EVENT_WAITS_TEXT, EVENT_WAITS_FRAMES, EVENT_WAITS_BUTTON, EVENT_WAITS_ACTORS,
    EVENT_WAITS_SCROLL
} EventState;

/* Bits of map_arrival_kind. */
enum { ARRIVAL_LOGO = 0x01, ARRIVAL_LANDING = 0x01, ARRIVAL_SCENE = 0x03, ARRIVAL_ENDS_MAP = 0x04, ARRIVAL_AS_NOTED = 0x80 };

/* Bits of blank_wanted: what the end of a frame has to do. A routine that waits sets its bit and returns WAITING; the
   end of the frame does the work and clears all of them, so on its next call the routine goes on. */
enum {
    WANT_FRAME = 0x01,                     /* the frame is ready: colours, sprites and scroll are shown, frame_counter goes on */
    WANT_BLANK = 0x02,                     /* only that a frame has passed */
    WANT_COLOURS = 0x04, WANT_SPRITES = 0x08,
    WANT_FLIGHT = 0x80                     /* with WANT_FRAME: the frame is a flight's */
};

/* Bits of map_header_marks. */
enum {
    MAP_EVENT_FIELDS = 0x03,               /* so many of the last tiles have an event */
    MAP_HAS_ARRIVAL_EVENT = 0x04,          /* the first of the map's events starts on entering it */
    MAP_TEXT_KIND = 0xC0                   /* the kind of text window */
};

/* What the game's logo does. */
typedef enum LogoStage { LOGO_OFF, LOGO_COMES, LOGO_GOES, LOGO_COMES_BACK, LOGO_GOES_BACK } LogoStage;

/* The four small tiles a tile of the map is drawn with, as words of a tile map. */
typedef struct TilePicture { u16 upper_left, upper_right, lower_left, lower_right; } TilePicture;

/* How a layer of the map moves in one direction when the picture is not simply scrolled: after the other layer, and by itself. */
typedef enum FollowWay { FOLLOWS_NOT, FOLLOWS_AT_HALF, FOLLOWS_ALIKE, FOLLOWS_AT_DOUBLE } FollowWay;
typedef enum OwnMotion { MOTION_NONE, MOTION_STEADY, MOTION_SWAYING } OwnMotion;
typedef struct LayerMotion {
    FollowWay follows;                 /* how it goes when the other layer is scrolled */
    u8 half_steps;                     /* counts the steps of a single dot while it follows at half speed: every other one counts */
    OwnMotion own;
    bool backwards;                    /* steady: towards smaller numbers */
    u16 speed;                         /* steady: 256ths of a dot in a frame */
    u8 part;                           /* 256ths of a dot gathered */
    u16 wave_at;                       /* swaying: the angle, 1024 to the full turn */
    u16 wave_speed;                    /* swaying: what the angle grows by in a frame */
    u8 wave_size;                      /* swaying: how far it goes, 1 to 8 */
} LayerMotion;
enum { FIRST_LAYER, SECOND_LAYER, LAYERS };
enum { ACROSS, DOWN, DIRECTIONS };
enum { MAP_FIELDS = 128, MAP_TILES = 256 };    /* a layer's store has 128 rows of 128 fields; a map has 256 tiles for each */

/* Which row or column of the world comes into the ground's picture as the flight moves on. */
typedef enum FieldEdge { NO_EDGE, EDGE_AHEAD, EDGE_BEHIND } FieldEdge;

/* How a flight to a goal goes on across, or down. */
typedef struct FlightWay {
    u16 step;                          /* how far in a frame, in 256ths of a dot */
    u16 part;                          /* 256ths of a dot gathered, less than 256 */
    bool back;                         /* towards smaller numbers */
} FlightWay;

/* A flight that goes by itself (engine/flight_shows.h): in circles, or to a goal with the creature or without it. */
typedef struct FlightShow {
    u16 frames_left;
    FlightWay across, down;            /* to a goal */
    u8 scale;                          /* without the creature: the scale of the ground */
    u16 middle_x, middle_y;            /* in circles: the middle, in dots of the world */
    u8 radius;                         /* in circles: how far from the middle, in dots */
    u16 uncovered_at;                  /* in circles: the dot of flight_ground_shown that came out of the mist last */
} FlightShow;

/* The flight on the creature: how it goes over between the slanted view and the one from above, and how it spins. */
typedef enum FlightFade { VIEW_STAYS, VIEW_DARKENS, VIEW_BRIGHTENS } FlightFade;
typedef enum FlightSpin { SPIN_NONE, SPIN_DOWN, SPIN_UP } FlightSpin;

/* What the text has going on. Others clear all of it when a map or a menu begins. */
typedef struct TextStatus {
    bool runs;                         /* a text is being told */
    bool update;                       /* the window has changed: TextFrameEnd() shows it */
    bool tiles;                        /* new letters are ready; the text rests until they are shown */
    bool map_changed;                  /* the window's map is to be shown; big enemies stand still in that frame */
    bool window_open;                  /* a window is on the screen: its lines are shaded, big enemies hold back */
    bool answered;                     /* an answer was chosen: the text goes on at it */
} TextStatus;

typedef struct Game {
    Actor actors[ACTORS];
    Place places[PLACES];

    /* ---- shared by all parts ---- */
    u8 map_colour_sums;                /* the map's colour sums, for video_sums() */
    u8 player_hero_bits[3];            /* for each player the bit of the hero he controls, 1, 2 or 4; 0 when he
                                          does not play; bit 7 besides while his buttons do not count */
    u8 blank_wanted;                   /* WANT_ bits: what the main loop wants of the end of the frame, which clears them */
    u8 pad_layouts[3];                 /* for each player which buttons change places; 0 none. ScreenReadPads turns them */
    Actor *actor_now;                  /* address of the record of the actor now running */
    bool party_changed;                /* the heroes' points on the screen are out of date; bit 6 of the original's
                                          rules_flags */
    bool fight_over;                   /* a boss has been beaten and its end is still running: no messages; bit 7 of
                                          it */
    u16 rules_ailments_begun;          /* ailments that have just taken hold of the actor being settled */
    u16 screen_palettes[128];          /* the colors of the eight background palettes, on their way to the screen */
    u16 sprite_palettes[128];          /* the colours of the eight sprite palettes, on their way to the screen */
    Sprite sprites[SPRITES];           /* the sprites of the frame being made */
    u8 menu_action;                    /* what the ring menu ended with: 0 an item, 1 magic, 2 other weapons, $80
                                          nothing, $C0 a window menu */
    u8 menu_action_what;               /* item, spell's character or setting of the action */
    u8 menu_action_who;                /* character or characters the action is for */
    u8 menu_action_target;             /* target of the action */
    const u8 *text_pointer;            /* where the text goes on */
    TextStatus text_status;            /* what the text has going on */
    bool text_window_open;             /* a text window is open, or being opened, shown or not */
    u8 text_mode;                      /* the kind of text, a TextMode (menu/text.h) */
    u8 hero_weapon_kept;               /* the first character's weapon while he has the Mana Sword */
    u8 mana_magic_timers[2];           /* time left of the two Mana Magic spells */
    u8 hero_charge_wanted[3];          /* the charge set for each of the three heroes */
    u8 event_flags[256];               /* values 0 to 15 that tell how far the story has gone */
    /* ---- the engine ---- */
    u8 map_mosaic;                     /* copy of the mosaic register for the map */
    u8 map_main_screens;               /* SHOW_ bits: what the map shows */
    u8 map_sub_screens;                /* SHOW_ bits: what is added to it */
    u16 map_back_colour;               /* colour behind all layers of the map */
    u8 map_screen_mode;                /* 1 a map of two layers, 7 a boss's map whose ground turns: no rows and columns
                                          come in at its edges */
    ColourShift colour_shift;          /* all colours of the picture lighter, darker or tinted */
    u8 secret_presses;                 /* counts R pressed while A and L are held; $27 of them open something
                                          hidden */
    u8 map_screen_setting;             /* low six bits: the map's entry in the table of screen settings, from its
                                          header */
    s16 flight_sine;                   /* sine of the heading as the ground was last laid out for it, 256 is 1 */
    s16 flight_cosine;                 /* the cosine */
    s16 flight_matrix_cosine;          /* matrix for the ground seen from above: numbers A and D */
    s16 flight_matrix_sine;            /* matrix for the ground seen from above: number B, and C with the other
                                          sign */
    Actor *event_object;               /* the object whose event was started last, which is not pushed; NULL for
                                          none */
    u16 text_scroll_x;                 /* scroll across of the layer with the text and the logo */
    u16 text_scroll_y;                 /* scroll down of the layer with the text and the logo */
    u16 pads_held[3];                  /* BUTTON_ bits (input/controls.h) each player holds, turned to his layout */
    u8 screen_shake;                   /* shaking of the screen: bit 7 down instead of across, $40 by two dots,
                                          $20 by four, the low five bits the frames left */
    u8 event_field_first;              /* a field of the map with this number or a higher one has an event; a
                                          flight writes a pair of signs here that nothing reads */
    u8 party_gathering;                /* not zero while the two followers walk onto the leader's spot */
    u8 flight_fade_brightness;         /* in a flight the brightness while one view fades to the other */
    LogoStage logo_stage;              /* LOGO_OFF when there is none */
    u8 frame_turn;                     /* counts the frames 0 to 4 on a map, each doing a part of the work that is
                                          not done in every frame */
    bool boss_in_play;                 /* a boss is there: the programs of src/actor have the records behind the
                                          heroes */
    u8 map_shake_x;                    /* the shaking of the map across in this frame: bit 1 the first layer, bit 2 the
                                          second; each by two dots */
    u8 map_shake_y;                    /* the same, down */
    u16 sprite_next;                   /* the next free entry of `sprites`, 0 to 128: 128 when all are in use */
    u8 layer_movement;                 /* number of the way the map's layers move, in data.layer_movements */
    u8 changed_field_layer;            /* not zero after a door or a weapon changed fields of the map that are to
                                          be drawn again: bit 7 the second layer, bit 6 the row above too */
    u8 changed_field_line;             /* line on the screen of the row that is drawn again after such a change,
                                          in dots */
    s16 scroll_step_x;                 /* dots the picture is to scroll across, less than 0 to the left */
    s16 scroll_step_y;                 /* dots it is to scroll down, less than 0 upwards */
    u16 map_x_tile;                    /* the first layer's scroll across, rounded down to 16 dots */
    u16 map_y_tile;                    /* the first layer's scroll down, rounded down to 16 dots */
    u16 map_second_x_tile;             /* the second layer's scroll across, rounded down to 16 dots */
    bool flight_by_itself;             /* the flight goes by itself, as flight_kind says */
    u16 map_second_y_tile;             /* the second layer's scroll down, rounded down to 16 dots */
    FlightShow flight_show;            /* the flight that goes by itself */
    FieldEdge flight_row_wanted;       /* the row of the world that has come in reach of the flight, NO_EDGE when taken */
    FieldEdge flight_column_wanted;    /* the same for the column */
    u8 object_sound;                   /* number of the sound an object asked for; bit 7 it still waits to be
                                          played and is not replaced */
    u16 flight_goal_heading;           /* in a flight to a goal the heading it swings round */
    bool pictures_turned;              /* a turning picture of a map has moved on since the last flight to a goal */
    bool object_palettes_swapped;      /* the map's objects use the first four sprite palettes instead of the
                                          last four; shops there take double prices */
    u8 layer_1_tiles_x;                /* width of the map's first layer in fields of 16 dots, 0 before its first piece is laid */
    u8 layer_1_tiles_y;                /* height of the map's first layer in fields of 16 dots; in a flight
                                          without the creature the high byte of the address of the heroes' set of
                                          pictures */
    u8 layer_2_tiles_x;                /* width of the map's second layer in fields, 0 when it has none */
    u8 layer_2_tiles_y;                /* height of the map's second layer in fields */
    u16 map_scroll_x;                  /* scroll of the map's first layer, across; in a flight that of the near
                                          horizon layer, in 256ths of a dot */
    u16 map_scroll_y;                  /* scroll of the map's first layer, down */
    u16 map_second_scroll_x;           /* scroll of the map's second layer, across; in a flight that of the far
                                          horizon layer, in 256ths of a dot */
    u16 map_second_scroll_y;           /* scroll of the map's second layer, down */
    u16 layer_1_shown_x;               /* scroll of the first layer in its tile map of 512 dots, across */
    u16 layer_1_shown_y;               /* the same, down */
    u16 layer_2_shown_x;               /* scroll of the second layer in its tile map of 512 dots, across */
    u16 layer_2_shown_y;               /* the same, down */
    u8 map_header_marks;               /* MAP_ bits, from the map's header */
    u8 layer_2_scrolls;                /* not 0 when the map has a second layer; one more each time the map is put together */
    Actor *leader_record;              /* record of the hero the others go by; in a flight the place in video
                                          memory of the far horizon layer's new column */
    u8 place_count;                    /* number of objects in the map's table, at most 48 */
    u8 hero_change_turn;               /* bit 0 which of two free heroes a player takes when he changes, turned
                                          over each time */
    bool arrival_second_plane;         /* the heroes arrive in the second plane */
    u16 map_wrap_width;                /* width in dots of a map that joins up with itself */
    u16 map_wrap_height;               /* height in dots of a map that joins up with itself */
    u16 map_second_wrap_width;         /* width in dots at which the second layer joins up with itself */
    u16 map_second_wrap_height;        /* height in dots at which the second layer joins up with itself */
    u16 pads_pressed[3];               /* BUTTON_ bits each player has newly pressed and nobody has taken yet; the
                                          directions are never among them */
    EventState event_state;            /* what the running event is doing, EVENT_NONE when there is none */
    Actor *led_hero;                   /* the hero the party is led by, never NULL: the boy when nobody was */
    u16 map_number;                    /* number of the map, set before it is entered */
    u8 map_next_x;                     /* column where it is entered */
    u8 map_next_y;                     /* row where it is entered, times 2 */
    u8 leave_way;                      /* how the map is left: LEAVE_BY_ */
    u8 arrive_facing;                  /* which way the heroes face on the next map: 0 up, 1 down, 2 right, 3 left, or
                                          ARRIVE_AS_BEFORE */
    u8 map_walk_way;                   /* how the heroes walk off a map and then onto the next: 0 not, 1 to 4
                                          straight over an edge, from 5 on some steps */
    u8 screen_effects;                 /* what is under way: SCREEN_FADES and so on (engine/screen_fades.h) */
    u8 flight_kind;                    /* what kind of flight it is: FLIGHT_ bits of engine/flight_shows.h */
    u8 fade_count;                     /* frames until the next step of the fade */
    u8 fade_pace;                      /* frames between two steps of the fade */
    u8 screen_brightness;              /* 0 dark to 15 */
    u8 fade_goal;                      /* brightness the fade goes to */
    u8 map_arrival_kind;               /* how a map is entered: 0 by a door, 1 after a landing, 3 behind a scene;
                                          bit 0 the logo is up, bit 7 all stand at the places noted; bit 2 the map
                                          is being left for a scene */
    u16 pads_held_before[3];           /* pads_held of the frame before */
    bool map_has_fights;               /* a map with enemies, where weapons can be used */
    bool menu_draws;                   /* the objects are being drawn behind a menu, without what they hold;
                                          map_has_fights is off meanwhile */
    u8 hold_marks;                     /* who is held: bit 7 the party, by an event; bit 6 everybody, by a great
                                          spell; while not 0 nobody follows and no button is obeyed */
    bool flight_from_above;            /* the ground is seen from straight above, not slanted */
    FlightFade flight_fade;            /* the change between these two views */
    u16 frame_counter;                 /* counts frames; flicker and slow effects go by its low bits */
    u16 flight_heading;                /* heading of the flight, 0 to 1023 for the full circle */
    u8 flight_height;                  /* height of the flight over the ground */
    u16 world_x;                       /* place in the world across, in dots, 4096 round */
    u16 world_y;                       /* place in the world down, in dots, 4096 round */
    FlightSpin flight_spin;            /* the view turns round and round while the flight lands or takes off */
    u8 flight_spin_count;              /* frames of it: 0 to 63 on the way down, 63 to 0 on the way up */
    bool flight_show_asked;            /* the flight that begins is to go by itself: FlightBeginShow takes it back */
    u8 leave_state;                    /* what goes on while a map is left or entered: LEAVING_ bits */
    u16 door_kept;                     /* number of a door kept by an event, to come back to it */
    u8 place_now;                      /* what kind of place the map is, the byte of its header: bits 0 to 4 as layer_movement, 5 a dungeon
                                          one can be brought out of, 6 no magic rope here, 7 no Flammie's drum; $FE after loading, $FF in a new game */
    u16 door_number;                   /* number of the door between maps used last */
    u8 flight_goal_x;                  /* goal of a flight by itself, across, in steps of 16 dots */
    u8 flight_goal_y;                  /* the same, down */
    u8 object_sound_side;              /* where across the screen object_sound comes from, the same digit twice */
    u16 sprites_before;                /* sprite_next at the end of the frame before */
    u16 flight_hover_x;                /* place in the world of the thing that hovers in the sky, across */
    u16 flight_hover_y;                /* place in the world of the thing that hovers in the sky, down */
    u8 magic_element_factor;           /* what the element of the last spell or blow made of it, in halves: 1, 2 or 4;
                                          one spell uses what is left here (MagicHarmByHalf) */
    u16 rules_strength;                /* strength of the last spell, blow or trap before a defence is taken away;
                                          ailments that begin get their time from it, whatever they come from */
    u16 rules_ailments_given;          /* ailments a blow, a spell or a trap has just given, not yet put into force */
    u8 magic_level;                    /* level of the last spell, 0 to 8, or twice the charge of the last blow: the
                                          look of a balloon goes by what is left here */
    Actor *draw_list_0[ACTORS];        /* the objects in drawing order, objects with bit 0 of object_plane clear */
    u8 draw_list_0_count;              /* how many that list has */
    Actor *draw_list_1[ACTORS];        /* the objects in drawing order, objects with bit 0 of object_plane set */
    u8 draw_list_1_count;              /* how many that list has */
    HeroGauge gauges[HEROES];          /* the heroes' parts of the status line */
    LayerMotion layer_motion[LAYERS][DIRECTIONS];  /* [FIRST_LAYER][ACROSS] and so on */
    u8 flicker_step;                   /* frames the white flicker still lasts, 0 for without end */
    u8 colour_end_count;               /* steps of four frames until the colour over the picture ends */
    u16 moved_palettes[256];           /* all palettes as they are shown while the colours move */
    MapReturn way_back;                /* noted for the way back to a map */
    u8 return_plane;                   /* noted plane of the led hero; only PLANE_SECOND is looked at */
    MapReturn kept_way_back;           /* a second copy of way_back, for a way back later */
    u8 kept_return_plane;              /* and of return_plane */
    u16 map_colours[256];              /* the palette of the map without its motions */
    u16 sprite_palettes_plain[128];    /* the colours of the sprite palettes as they were loaded */
    u8 flight_ground_hidden[1024];     /* dots of the 16 tiles of the ground that can take the place of
                                          flight_ground_shown */
    u8 flight_ground_shown[1024];      /* dots of the 16 tiles of the ground that are shown */
    u8 flight_moving_pictures[4096];   /* four pictures, 1024 dots each, that 16 tiles of the ground show in turn */
    u8 map_fields[MAP_FIELDS][MAP_FIELDS];         /* the first layer: the number of the tile in each field, [row][column] */
    u8 map_second_fields[MAP_FIELDS][MAP_FIELDS];  /* the second layer */
    TileGround map_tile_grounds[MAP_TILES];        /* what each tile of the first layer is to those who walk on it */
    TileGround map_second_tile_grounds[MAP_TILES]; /* the same for the second layer's tiles */
    TilePicture map_tile_pictures[MAP_TILES];      /* how each tile of the first layer is drawn */
    TilePicture map_second_tile_pictures[MAP_TILES];
    /* ---- the actors ---- */
    u16 body_half_width;               /* half the width of the box that may be struck; also scratch for barred
                                          ways and for a square root */
    const u8 *tile_slot_start_table;   /* what the slots of the shared store are set to at each round, a place in
                                          SET_TILE_SLOT_STARTS; set by commands of the setup scripts */
    struct { s16 a, b, c, d, centre_x, centre_y; } turn; /* how a great enemy on the turning layer is to be shown;
                                          ScreenSendTurnLayer (actor/actor_vblank.h) hands it to the picture */
    u16 setup_variant;                 /* variant given to the big enemy being set up; set by commands of the
                                          setup scripts */
    u8 colour_row_palettes[16];        /* for each row of colours the palette it was loaded with */
    Actor *spell_caster;               /* record of the enemy that lets a spell go */
    bool actor_messages_off;           /* the actors' messages are turned off */
    bool big_enemy_brought_back;       /* the big enemy's pictures were loaded again after another screen, and the
                                          flying boss has not looked since */
    bool actor_taken[ACTORS - HEROES]; /* which records of the actors behind the heroes are in use (actor/actor.h) */
    u8 tile_slot_blocks[TILE_SLOTS];   /* for each slot of the shared store the block of actor_sheet it holds; bit 7
                                          (TILE_SLOT_FREE): none */
    u8 actor_sheet[512][32];           /* the tiles the big enemies' sprites are made of, 16 to a row; a block is two by
                                          two of them, and is sent to a slot when a picture needs it */
    u16 actor_layer_map[16][32];       /* the map of the layer a great enemy is drawn on: tile words */
    u8 actor_turn_map[16][64];         /* the same for one on the turning layer: numbers of tiles */
    u8 setup_enemy;                    /* kind of the big enemy set up last; its pictures are brought back after
                                          another screen */
    u16 setup_enemies_before;          /* how many enemies of the map's list were set up before it */
    const Place *setup_enemy_place;    /* where the map's list has it, while it is set up */
    s16 actor_layer_x;                 /* place on the map, across, of the actor drawn as a layer */
    s16 actor_layer_y;                 /* the same down, with half the height taken off */
    s16 actor_layer_shift_x;           /* what is added to that place, across */
    s16 actor_layer_shift_y;           /* what is added to that place, down */
    u16 actor_layer_screen_y;          /* place of the layer on the screen, down */
    u16 actor_layer_scroll_x;          /* scroll value of the layer, across */
    s32 leap_pull;                     /* pull of the ground, 16.16: added in each frame to the upward speed of
                                          what leaps or falls */
    /* ---- menus, text and the fighting rules ---- */
    u8 menu_pad;                       /* which of the three pads the menu listens to */
    u8 menu_character;                 /* the character a menu is opened for: 0 hero, 1 girl, 2 sprite */
    u16 menu_tilemap[1024];            /* tile map of the big menus' text, 32 words a row */
    u16 window_map[640];               /* tile map of the window layer in the game, 32 words a row */
    Sprite menu_sprites[SPRITES];      /* the sprites of the menu screens */
    u8 action_grid_square;             /* on the action grid's screen the square the cursor is on, 0 to 15 */
    u8 menu_frame_x;                   /* place in dots of the frame that is moved about on the
                                          name screen */
    u8 menu_frame_y;                   /* the same, down */
    u8 weapon_skill_cursor;            /* the weapon skill screen's cursor while the magic screen is open */
    u8 magic_skill_cursor;             /* the magic skill screen's cursor while the weapon screen is open */
    u16 text_free_tile;                /* number of the next free tile for text */
    u16 menu_next_tile;                /* tile word of the next cell a menu screen's window is filled with */
    u8 choice_columns[9];              /* first column of each answer, and the one behind the last */
    struct { u16 cell; u8 rows, columns; } choice_windows[8]; /* windows the cursor of a menu screen can stand on: the
                                          upper left cell in menu_tilemap, and the size without the frame */
    u8 menu_choice_count;              /* how many choices the cursor of a menu screen can stand on */
    s8 menu_pad_wait;                  /* frames counted up to the next look at the pads, which is at 4; from -14 on
                                          for the first repeat of a held direction */
    u8 menu_screen;                    /* the open screen: MenuScreenNumber, menu/menu_screens.h */
    u16 menu_pads_held_before[3];      /* the three pads at the menu's last look */
    bool menu_leave;                   /* the screen is to be left */
    bool menu_map_changed;             /* menu_tilemap is to be shown */
    bool menu_sprites_changed;         /* the menu's sprites and the colour that blinks are to be shown */
    bool menu_keep_inside;             /* the window being drawn leaves its inside alone */
    bool menu_letter_grid;             /* its tiles are laid out as the grid of letters */
    bool menu_next_is_choice;          /* the cursor can stand on the next window */
    bool menu_grid_lit;                /* a choice of the skill screen is lit */
    u8 help_text;                      /* number of the screen's help text; $FF for none */
    u8 menu_next_screen;               /* the screen to open next; MENU_SCREEN_NONE closes the menu */
    u8 menu_choice;                    /* number of the choice, of the save slot, or of the charge */
    bool menu_text_ended;              /* the text being made has no more lines */
    bool menu_files_wanted;            /* the saved games are to be listed */
    bool menu_skills_started;          /* B was pressed once on the skill screen */
    bool menu_dark;                    /* the picture is dark already: it is not faded out */
    bool menu_charge_chosen;           /* the action grid screen is at the charge, not the grid */
    bool menu_button_lit;              /* a round button is lit on the controller screen */
    bool menu_setup_changed;           /* window colour, orders or shoulder buttons changed */
    bool menu_idled_out;               /* nobody touched the game select screen for 1800 frames */
    u8 menu_player;                    /* number of the player the menu belongs to, 0 to 2: the one who leads the
                                          character it was opened for */
    u8 menu_member;                    /* number of the character the screen is about */
    u16 menu_blink_colour;             /* the menus' colour number 30: the main colour of the window skin being edited */
    u8 person_name[13];                /* a character's name copied for the text, with a 0 behind it */
    u16 skin_main_colour[8];           /* main colour of each window skin */
    u8 window_skin;                    /* which of the eight window skins is chosen, 0 to 7 */
    u8 skin_backgrounds[8];            /* number of the background pattern chosen for each window skin */
    u8 member_grid_square[3];          /* for each character the square of the action grid the cursor was left on,
                                          0 to 15 */
    u16 saved_map;                     /* number of the map the game is saved on and goes on from; $75 in a new
                                          game */
    u8 names[HEROES][12];              /* names of the three characters, in the letters of the text; 0 ends a short one */
    PackPlace pack[PACK_PLACES];       /* the party's bags; a place is an index, counted from the first helmet */
    u8 shop_number;                    /* the shop the party buys in: a row of data.shop_goods */
    u32 party_money;                   /* the party's money */
    u8 pad_setups_chosen[3];           /* each player's controller setup as chosen in the menu; it goes into the
                                          saved game */
    u8 member_fighting_ways[3];        /* for each character how he fights by himself, from the square of the
                                          action grid; the menu keeps the top bit as it is */
    u8 mana_sword_strength;            /* added to the charge of each blow with the Mana Sword */
    u8 action_grid_chosen[3];          /* for each character the square of the action grid he is set to */
    /* ---- the sprite code ---- */
} Game;

extern Game g;

/* the whole part of a 16.16 number */
static inline s16 whole(s32 n) { return (s16)(n >> 16); }
/* sets it and keeps the fraction, as the original does where it writes the dots alone */
static inline void set_whole(s32 *n, s16 dots) { *n = (s32)((u32)(u16)dots << 16 | ((u32)*n & 0xFFFF)); }

static inline int actor_number(const Actor *a) { return (int)(a - g.actors); }
static inline bool actor_is_hero(const Actor *a) { return a < &g.actors[HEROES]; }

#endif
