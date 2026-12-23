/* told.c: see told.h. */
#include "input/told.h"

#include <string.h>

#include "input/typing.h"
#include "engine/players.h"
#include "system/state.h"

/* What a player's fingers have done that no menu has taken yet. */
typedef struct Waiting {
    u8 lift;                            /* so many steps more, as the next */
    u8 piece[TOUCH_PIECES];
} Waiting;

static KEEP Telling told[PLAYERS];
static KEEP Waiting waiting[PLAYERS];
static KEEP int place_before;
static KEEP_HERE int here;

int player_here(void) { return here; }
void player_here_set(int player) { here = player; }

/* ---- put together ---- */

Telling telling_of_controls(int player, bool next)
{
    Telling t = { .held = controls_held(player) };
    TouchFinger f;
    TouchWish wish;
    char key;

    t.flags = (u8)((controls_connected(player) ? TOLD_THERE : 0) | (controls_can_be_set(player) ? TOLD_CAN_SET : 0)
                   | (controls_direction_returns(player) ? TOLD_RETURNS : 0));
    if (player != 0)
        return t;
    f = touch_finger();
    t.flags |= (u8)((touch_shown() ? TOLD_BY_TOUCH : 0) | (controls_last_by_keyboard() ? TOLD_BY_KEYBOARD : 0) | (f.held ? TOLD_FINGER : 0)
                    | (f.moved ? TOLD_FINGER_MOVED : 0) | (touch_lifted() ? TOLD_LIFTED : 0));
    t.finger = f.number;
    t.from_x = (s16)f.from_x;
    t.from_y = (s16)f.from_y;
    t.x = (s16)f.x;
    t.y = (s16)f.y;
    t.landed = touch_landed_on();
    if (touch_wish(&wish)) {
        t.wish = (u8)(wish.wish + 1);
        t.wish_hero = (u8)(actor_number(wish.hero) + 1);
    }
    if (next && typing_next(&key))
        t.typed = (u8)key;
    return t;
}

Telling telling_held(Telling t)
{
    t.flags &= (u8)~(TOLD_RETURNS | TOLD_LIFTED);
    t.landed = 0;
    t.wish = t.wish_hero = t.typed = 0;
    return t;
}

bool telling_same(const Telling *one, const Telling *other) { return memcmp(one, other, sizeof *one) == 0; }
_Static_assert(sizeof(Telling) == 20, "nothing lies between its fields");

/* ---- a step ---- */

/* What nobody has taken is forgotten in time, or at once in another menu. */
static void let_wait(void)
{
    const TouchScene scene = touch_scene();
    const int place = scene == SCENE_MENU ? SCENE_MENU + 1 + g.menu_screen : (int)scene;

    for (int player = 0; player < PLAYERS; player++) {
        Waiting *w = &waiting[player];

        if (place != place_before)
            memset(w, 0, sizeof *w);
        w->lift -= w->lift != 0;
        for (int i = 0; i < TOUCH_PIECES; i++)
            w->piece[i] -= w->piece[i] != 0;
    }
    place_before = place;
}

void told_step(const Telling all[PLAYERS])
{
    enum { WAITS = 30 };

    let_wait();
    for (int player = 0; player < PLAYERS; player++) {
        const Telling *t = &all[player];
        Waiting *w = &waiting[player];

        if (t->finger != told[player].finger)
            w->lift = 0;
        if (t->flags & TOLD_LIFTED)
            w->lift = WAITS;
        for (int i = 0; i < TOUCH_PIECES; i++)
            if (t->landed >> i & 1)
                w->piece[i] = WAITS;
        if (t->wish != 0 && t->wish <= WISHES && t->wish_hero != 0 && t->wish_hero <= HEROES)
            PlayerWish(player, (Wish)(t->wish - 1), &g.actors[t->wish_hero - 1]);
        told[player] = *t;
    }
}

/* ---- for the game ---- */

u16 told_held(int player) { return told[player].held; }
bool told_flag(int player, u8 flag) { return (told[player].flags & flag) != 0; }

bool told_key(int player, char *key)
{
    *key = (char)told[player].typed;
    told[player].typed = 0;
    return *key != 0;
}

TouchFinger told_finger(int player)
{
    const Telling *t = &told[player];

    return (TouchFinger){ .number = t->finger, .held = (t->flags & TOLD_FINGER) != 0, .moved = (t->flags & TOLD_FINGER_MOVED) != 0,
                          .from_x = t->from_x, .from_y = t->from_y, .x = t->x, .y = t->y };
}

bool told_lift(int player, TouchFinger *f)
{
    if (waiting[player].lift == 0)
        return false;
    waiting[player].lift = 0;
    *f = told_finger(player);
    return true;
}

bool told_tap(int player, int *x, int *y)
{
    TouchFinger f;

    if (!told_lift(player, &f) || f.moved)
        return false;
    *x = f.x;
    *y = f.y;
    return true;
}

bool told_piece(int player, TouchPiece piece)
{
    bool landed_on_it = waiting[player].piece[piece] != 0;

    waiting[player].piece[piece] = 0;
    return landed_on_it;
}
