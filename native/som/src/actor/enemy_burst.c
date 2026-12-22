/* enemy_burst.c: the burst of dots when a great enemy is beaten: drawn dot by dot into a picture. */
#include "actor/actor_defeat.h"

#include <string.h>

#include "actor/actor.h"
#include "actor/actor_math.h"
#include "actor/actor_vblank.h"
#include "actor/boss_scripts.h"
#include "actor/color_sets.h"
#include "audio/orders.h"
#include "menu/battle_messages.h"
#include "sprite/script_run.h"

/*
 * The dots and their picture lie in g.actor_sheet, as in the original, and spoil the tiles that were there. It shows with
 * several enemies in one fight, when one that still stands needs such a tile anew: the first 64 are then dots, the last 256
 * empty.
 */
enum { DOTS = 256, PICTURE_FIRST = 256, PICTURE_COLUMNS = 16, WIPED_TILES = 256 };

/* Places and speeds have 8 bits of fraction. */
typedef struct __attribute__((may_alias)) Dot {
    u16le x, y;
    u16le speed_x, speed_y;
} Dot;
_Static_assert(DOTS * sizeof(Dot) == 64 * sizeof(g.actor_sheet[0]), "the dots take 64 tiles");

static Dot *dots(void)
{
    return (Dot *)g.actor_sheet[0];
}

/*
 * @routine C2:3B98 EnemyBurstMakeDots
 * WHAT IT DOES: Puts all dots in the corner and gives each a speed: a random way, and a random length up to 2.75 dots. Both
 * random angles are within the first quarter of a turn, so the picture is a quarter of the burst.
 */
static void make_dots(void)
{
    for (int i = 0; i < DOTS; i++) {
        int angle = ActorRandom(0);
        u32 length = (u32)ActorCosine(ActorRandom(0)) * 0x2C0 >> 8;
        u32 across = length * (u32)ActorCosine(angle);
        u32 down = length * (u32)ActorSine(angle);

        dots()[i] = (Dot){ .speed_x = (u16)(across >> 8), .speed_y = (u16)(down >> 8) };
        walk_on_mark_word(down);                                /* a walking script can test what this leaves */
    }
}

/*
 * @routine C2:3C0E EnemyBurstDrawDot
 * WHAT IT DOES: Draws a dot into the picture: every other one in colour 15, the others in colour 14.
 */
static void draw_dot(int x, int y, bool bright)
{
    u8 *row = g.actor_sheet[PICTURE_FIRST + y / 8 * PICTURE_COLUMNS + x / 8] + y % 8 * 2;
    u8 bit = data.dot_bits[x % 8];

    if (bright)
        row[0] |= bit;
    row[1] |= bit;
    row[16] |= bit;
    row[17] |= bit;
}

/*
 * @routine C2:3AE7 EnemyBurstStart
 * WHAT IT DOES: First frame of the burst: its colours, red and white, which change places in every frame; its picture, its
 * dots and its sound.
 */
static void EnemyBurstStart(Actor *a)
{
    enum { BURST_SET = 15, SOUND_BURST = 0x15 };

    EffectColourSet(BURST_SET)[14] = 0x001F;
    EffectColourSet(BURST_SET)[15] = 0x7FFF;
    a->colour_orders.order = 0xB4;
    a->colour_orders.number = 0xEF;
    a->boss.palettes[0] = BURST_SET;
    a->boss.palettes[1] = 0;
    boss_show(a, true);
    a->screen_y = 0x7FF;
    ActorSetAnimation(a, 1);
    a->boss.state = 1;
    make_dots();
    ActorSendBurst(g.actor_sheet[PICTURE_FIRST]);
    SoundPlayEffect(SOUND_BURST, true, 0);
}

/*
 * @routine C2:3B2A EnemyBurstFly
 * WHAT IT DOES: One frame of the burst: moves every dot and draws it, three dots fewer each frame. A dot that would go out of
 * the picture, 128 dots wide and 64 high, stays in it that way and is not drawn. True when the burst is over.
 */
static bool EnemyBurstFly(Actor *a)
{
    enum { FLIGHT = 75, PAST_RIGHT = 128 << 8, PAST_BOTTOM = 64 << 8 };

    if (a->boss.frames >= FLIGHT)
        return true;
    for (int i = 0; i < DOTS - 3 * a->boss.frames; i++) {
        Dot *dot = &dots()[i];
        u16 x = (u16)(dot->x + dot->speed_x);
        u16 y = (u16)(dot->y + dot->speed_y);

        if (x >= PAST_RIGHT)
            continue;
        dot->x = x;
        if (y >= PAST_BOTTOM)
            continue;
        dot->y = y;
        draw_dot(x >> 8, y >> 8, i & 1);
    }
    ActorSendBurst(g.actor_sheet[PICTURE_FIRST]);
    return false;
}

/*
 * @routine C2:3ADB EnemyBurstUpdate
 * WHAT IT DOES: The state routine of the actor that shows the dots.
 */
static bool EnemyBurstUpdate(Actor *a)
{
    if (a->boss.state != 0)
        return EnemyBurstFly(a);
    EnemyBurstStart(a);
    return false;
}

/*
 * @routine C2:3C78 EnemyBurstWipeUpdate
 * @routine C2:3C84 EnemyBurstWipeStart
 * @routine C2:3C89 EnemyBurstWipe
 * WHAT IT DOES: The state routine of the actor that wipes the picture each frame, so that the dots leave no trail; it ends
 * 9 frames later than the burst.
 */
static bool EnemyBurstWipeUpdate(Actor *a)
{
    enum { WIPES = 84 };

    if (a->boss.frames >= WIPES)
        return true;
    memset(g.actor_sheet[PICTURE_FIRST], 0, WIPED_TILES * sizeof(g.actor_sheet[0]));
    TextBurstWiped();
    return false;
}

/*
 * @routine C2:3A9A EnemyBurstMake
 * WHAT IT DOES: Turns a beaten enemy into the burst of dots: its own picture becomes empty, and two actors are made, the one
 * that shows the dots and the one that wipes the picture.
 */
void EnemyBurstMake(Actor *a)
{
    enum { BURST_LOOK = LOOK_HELPER | LOOK_ANIMATED | 0x0200 | LOOK_OWN_LINE | 1, WIPE_LOOK = LOOK_HELPER | 0x0100 };
    enum { ANIMATION_EMPTY = 0, ANIMATION_EMPTY_LAYER = 0x133 };
    Actor *burst;

    ActorSetAnimation(a, a->boss.look & LOOK_IS_LAYER ? ANIMATION_EMPTY_LAYER : ANIMATION_EMPTY);
    burst = ActorMake(EnemyBurstUpdate, BURST_LOOK);
    /* Without a free actor the original wrote the place into variables that are worked out anew before anything reads them. */
    if (burst != NULL) {
        set_whole(&burst->boss.place_x, whole(a->boss.place_x));
        set_whole(&burst->boss.place_y, (s16)(whole(a->boss.place_y) + a->boss.burst_offset));
    }
    ActorMake(EnemyBurstWipeUpdate, WIPE_LOOK);
}
