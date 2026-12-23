/* companions.c: "New Game +": the heroes nobody leads do not hold the picture. */
#include "plus/companions.h"

#include "engine/objects.h"
#include "engine/players.h"
#include "engine/views.h"
#include "input/controls.h"
#include "plus/plus.h"
#include "video/view.h"

/* A little further off than the picture's edge, so that nobody sees him go. */
static bool out_of_sight(const Actor *a)
{
    enum { BEYOND = 16 };

    return a->screen_x < -BEYOND - view.x || a->screen_x >= SCREEN_ACROSS + BEYOND + view.x || a->screen_y < -BEYOND - view.y
        || a->screen_y >= SCREEN_ACROSS + BEYOND + view.y;
}

void plus_fetch_companions(void)
{
    const Actor *leader = NULL;

    if (!plus(PLUS_CPUS_DONT_BLOCK_SCREEN) || g.event_state != EVENT_NONE || g.leave_state != 0
        || g.party_gathering != 0 || g.hold_marks != 0)
        return;
    for (int player = 0; player < PLAYERS && leader == NULL; player++)
        leader = PlayerHero(player);
    if (leader == NULL)
        return;
    for (int i = 0; i < HEROES; i++) {
        Actor *a = &g.actors[i];

        ViewsTurnTo(a);
        if (!actor_in_play(a) || a->player != 0 || a->player_waits != 0 || a->hidden != 0
            || a->deed != DEED_NONE || a->effect != EFFECT_NONE
            || !out_of_sight(a))
            continue;
        a->x = leader->x;
        a->y = leader->y;
        a->plane = leader->plane;
        a->blocked = 0;
    }
    ViewsTurnToMain();
}
