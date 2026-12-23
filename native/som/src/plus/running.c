/* running.c: "New Game +": running that turns, and that goes on over doors, stairs and events. */
#include "plus/running.h"

#include "input/controls.h"
#include "plus/plus.h"

enum { ANY_WAY = BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT };

static int sign(int number) { return (number > 0) - (number < 0); }

/* The eight ways, clockwise from up. */
static const s8 ways[8][2] = { { 0, -1 }, { 1, -1 }, { 1, 0 }, { 1, 1 }, { 0, 1 }, { -1, 1 }, { -1, 0 }, { -1, -1 } };

static int number_of_way(int across, int down)
{
    int way = 0;

    while (ways[way][0] != across || ways[way][1] != down)
        way++;
    return way;
}

/* He turns by an eighth towards the way held, and not at all when it is the opposite one. */
static int eighth_towards(int way, int held)
{
    enum { ROUND = 8, OPPOSITE = 4 };
    int turn = (held - way + ROUND) % ROUND;

    if (turn == 0 || turn == OPPOSITE)
        return way;
    return (way + (turn < OPPOSITE ? 1 : ROUND - 1)) % ROUND;
}

void plus_turn_running(Actor *hero, u16 held)
{
    enum {
        RUN_SPEED = 3,
        NO_TURNS = AILMENTS_DOWN | AILMENT_TANGLED | AILMENT_ASLEEP | AILMENT_FROZEN | AILMENT_PETRIFIED | AILMENT_CONFUSED
            | AILMENT_BALLOON
                 | AILMENT_BARREL | AILMENT_ON_FIRE | AILMENT_DEAD
    };
    int across = held & BUTTON_RIGHT ? 1 : held & BUTTON_LEFT ? -1 : 0;
    int down = held & BUTTON_DOWN ? 1 : held & BUTTON_UP ? -1 : 0;

    if (!(held & ANY_WAY) || (hero->condition & NO_TURNS))
        return;
    int way = number_of_way(across, down);
    if (plus(PLUS_GRADUAL_TURNS_ONLY) && (hero->speed_x != 0 || hero->speed_y != 0))
        way = eighth_towards(number_of_way(sign(hero->speed_x), sign(hero->speed_y)), way);
    hero->speed_x = (s8)(ways[way][0] * RUN_SPEED);
    hero->speed_y = (s8)(ways[way][1] * RUN_SPEED);
}

/* The press waits as long as the button is held, whatever stops the hero for a while. */
bool plus_starts_running(Actor *hero, u16 held, u16 *pressed)
{
    if (plus(PLUS_RUN_REQUIRES_D_PAD)) {
        *pressed &= (u16)~BUTTON_A;
        if ((held & BUTTON_A) && (held & ANY_WAY))
            return true;
        if (hero->may_run && hero->runs) {
            hero->speed_x = hero->speed_y = 0;
            hero->animation = 0;
        }
        return false;
    }
    if (!(*pressed & BUTTON_A))
        return false;
    if (!plus(PLUS_RUN_ON_TRIGGER_TILES) || !(held & BUTTON_A))
        *pressed &= (u16)~BUTTON_A;
    return !plus(PLUS_RUN_ON_TRIGGER_TILES) || (held & BUTTON_A);
}

bool plus_barrel_hinders(const Actor *hero)
{
    return plus(PLUS_REMOVE_BARRELS_ON_RUN) && plus(PLUS_BARRELS_DISABLE_ATTACK_BUTTON) && (hero->condition & AILMENT_BARREL);
}
