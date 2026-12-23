/* The small sprites that drift over the screen in a changing wind, up to 24 of them, drawn over the game's own. */
#include "sprite/effect_wanderers.h"

#include <stdlib.h>
#include <string.h>

#include "data/data.h"
#include "sprite/effect_sprites.h"
#include "sprite/effects.h"
#include "system/state.h"
#include "video/video.h"

enum { WANDERERS = 24, WINDS = 3 };

typedef struct Wind { s16 speed_x, speed_y; } Wind;     /* 256ths of a dot a frame */

typedef struct Wanderer {
    EffectSprite *sprite;
    s32 x, y;                   /* in 256ths of a dot */
    u8 wind;                    /* which of the three carries it */
} Wanderer;

static KEEP struct {
    Wanderer all[WANDERERS];
    Wind winds[WINDS];
    u8 count;                   /* how many there are */
    u8 next;                    /* which is sent out next */
    u16 wait;                   /* frames until then */
    u8 gust_wait;               /* frames until the next gust */
} wanderers;
KEPT_LINKS(wanderers.all, sprite);

/*
 * @routine C1:481F EffectWanderersOpen
 * @routine D3:F4F1 EffectWanderersMake
 * WHAT IT DOES: Gets everything ready for the wandering sprites. None is sent out yet, and the first gust is due in a
 * frame.
 * HOW: Sprites are handed out from the last to the first, so it takes 40 and forgets them, to get the 24 at the front.
 */
void EffectWanderersOpen(void)
{
    enum { SPRITES_BEHIND = EFFECT_SPRITES - WANDERERS, FIRST_WAIT = 0xFFFF };

    EffectSpritesOpen(true);
    memset(&wanderers, 0, sizeof wanderers);
    wanderers.wait = FIRST_WAIT;
    wanderers.gust_wait = 1;
    for (int i = 0; i < SPRITES_BEHIND; i++) {
        (void)EffectSpriteTake();
    }
    for (int i = 0; i < WANDERERS; i++) {
        wanderers.all[i].sprite = EffectSpriteTake();
    }
}

/*
 * @routine D3:F567 EffectWindPush
 * WHAT IT DOES: Adds a gust to one wind: down 1 dot and the gust's fraction, across up to half a dot to either side.
 * HOW: The original also has a case for a wind that blew up; none ever does, as every gust pushes down.
 */
static void push_wind(Wind *wind, int gust_x, int gust_y)
{
    wind->speed_y = (s16)(wind->speed_y + 0x100 + gust_y);
    wind->speed_x = (s16)(wind->speed_x + gust_x);
}

/*
 * @routine D3:F5B8 EffectWindSlow
 * WHAT IT DOES: Slows one wind down, the more the faster it blows.
 * HOW: Its strength is taken as half of the larger speed and a quarter of the smaller. That times the factor, divided by
 * 64, is how many 128ths of both speeds are lost. Original bug: what is kept is cut to 7 bits, so when the loss comes to
 * 0, nothing is kept in place of everything, and the wind dies down at once.
 */
static void slow_wind(Wind *wind, int factor)
{
    int across = abs(wind->speed_x), down = abs(wind->speed_y);
    int larger = down >= across ? down : across;
    int smaller = down >= across ? across : down;
    int strength = ((smaller >> 1) + larger) >> 1;
    int kept = -(strength * factor >> 6) & 0x7F;

    wind->speed_x = (s16)(wind->speed_x * 2 * kept >> 8);
    wind->speed_y = (s16)(wind->speed_y * 2 * kept >> 8);
}

/*
 * @routine D3:F6C9 EffectWindsChange
 * WHAT IT DOES: Changes the three winds now and then.
 * HOW: Every 1 to 16 frames a random gust pushes all three alike; then each is slowed by a factor of its own, 5, 4 and 3,
 * so the winds differ in strength.
 */
static void change_winds(void)
{
    enum { LONGEST_GUST = 16, FIRST_FACTOR = 5 };
    int gust_x, gust_y;

    if (--wanderers.gust_wait != 0) {
        return;
    }
    wanderers.gust_wait = (u8)(EffectRandomBelow(LONGEST_GUST) + 1);
    gust_x = (s8)EffectRandomBelow(256);
    gust_y = EffectRandomBelow(256);
    for (int i = 0; i < WINDS; i++) {
        push_wind(&wanderers.winds[i], gust_x, gust_y);
        slow_wind(&wanderers.winds[i], FIRST_FACTOR - i);
    }
}

/*
 * @routine D3:F747 EffectWandererSend
 * WHAT IT DOES: Sends a wanderer out from above the screen.
 * HOW: Line -16 and a random place across. One of four pictures; the first three each have their own wind, the fourth
 * takes one by chance.
 */
static void send(Wanderer *wanderer)
{
    enum { ABOVE = -16, PICTURES = 4, FIRST_TILE = DOTS_FIRST_TILE };
    int number;

    wanderer->y = (ABOVE - view.y) * 256;
    wanderer->x = (EffectRandomBelow(256) * (SCREEN_ACROSS + 2 * view.x) / SCREEN_ACROSS - view.x) * 256
        + (wanderer->x & 0xFF);         /* the fraction stays */
    number = EffectRandomBelow(PICTURES);
    wanderer->sprite->tile = (u16)(number * 2 + FIRST_TILE);
    wanderer->wind = (u8)(number < WINDS ? number : EffectRandomBelow(WINDS));
}

/*
 * @routine D3:F683 EffectWandererMove
 * WHAT IT DOES: Moves one wanderer by its wind's speed and draws it.
 * HOW: One that is not sent out again for very long comes round after 65536 dots, as in the original.
 */
static void move(Wanderer *wanderer)
{
    const Wind *wind = &wanderers.winds[wanderer->wind];

    wanderer->x += wind->speed_x;
    wanderer->y += wind->speed_y;
    EffectSpriteShow(wanderer->sprite, (s16)(wanderer->x >> 8), (s16)(wanderer->y >> 8));
}

/*
 * @routine D3:F79F EffectWanderersStep
 * WHAT IT DOES: Moves the wandering sprites on by a frame.
 * HOW: When the wait has run out, one more is sent out, up to 24; then the one that has been under way longest starts
 * again from above. The winds change, and every wanderer goes with its own.
 */
static void step(u16 interval)
{
    if (--wanderers.wait == 0) {
        wanderers.wait = interval;
        if (wanderers.count < WANDERERS) {
            wanderers.count++;
        }
        if (wanderers.next >= wanderers.count) {
            wanderers.next = 0;
        }
        send(&wanderers.all[wanderers.next]);
        wanderers.next++;
    }
    change_winds();
    for (int i = 0; i < wanderers.count; i++) {
        move(&wanderers.all[i]);
    }
}

/*
 * @routine C1:4848 EffectWanderersReserve
 * WHAT IT DOES: Sets the first 24 sprites of the picture aside for the wanderers, hidden; the game's own begin behind
 * them.
 */
static void reserve_sprites(void)
{
    for (int i = 0; i < WANDERERS; i++) {
        g.sprites[i].y = SPRITE_OFF;
        g.sprites[i].large = false;
    }
    g.sprite_next = WANDERERS;
}

/*
 * @routine C1:4892 EffectWanderersUpdate
 * WHAT IT DOES: Moves and draws the wandering sprites, if there are to be any.
 * HOW: The low four bits of event flag $F7 tell how lively they are, 0 for none: a table has the time between two new
 * ones. A shorter time cuts the wait that is running short.
 */
void EffectWanderersUpdate(void)
{
    int grade = g.event_flags[0xF7] & 0x0F;
    u16 interval;

    if (grade == 0) {
        return;
    }
    interval = data.wanderer_intervals[grade - 1];
    if (interval < wanderers.wait) {
        wanderers.wait = interval;
    }
    reserve_sprites();
    step(interval);
    g.blank_wanted |= WANT_SPRITES;
}
