/* What a press of A does for the heroes the players lead: starting to run. */
#include "engine/objects.h"
#include "engine/party.h"
#include "engine/players.h"
#include "input/controls.h"
#include "plus/plus.h"
#include "plus/running.h"

enum { RUNNING = 2 };           /* the animation */

/* A speed's way stays, its size becomes that of running. */
static s8 run_speed(s8 speed)
{
    enum { RUN_SPEED = 3 };

    return speed == 0 ? 0 : speed < 0 ? -RUN_SPEED : RUN_SPEED;
}

/* "New Game +": whether he can run while his weapon recharges: always, or only with the magic that makes him faster. */
static bool runs_tired(const Actor *hero)
{
    return plus(PLUS_RUN_WHEN_TIRED) && (!plus(PLUS_ONLY_WITH_SPEED_UP) || (hero->magic & MAGIC_EVADE_UP));
}

/*
 * @routine C2:B6CD PlayerRunOne
 * WHAT IT DOES: Lets a hero run if A was pressed, and takes away the buttons he cannot obey now.
 * HOW: With an ailment that keeps him from acting, or under an effect, he is left only the presses of X and Select. One who
 * recharges, acts or is stunned stops running and loses A. Else a press of A is used up: a hero on the move keeps his
 * directions, one who stands runs the way he faces.
 */
static void PlayerRunOne(Actor *hero, u16 *held, u16 *pressed)
{
    if (hero->condition & AILMENTS_OUT_OF_HAND || hero->effect != EFFECT_NONE) {
        *pressed &= BUTTON_X | BUTTON_SELECT;
        *held = 0;
        return;
    }
    if ((hero->recharge != 0 && !runs_tired(hero)) || hero->deed != DEED_NONE || hero->stun != 0) {
        hero->may_run = false;
        *pressed &= (u16)~BUTTON_A;
        *held &= (u16)~BUTTON_A;
        return;
    }
    if (plus_game()) {
        if (!plus_starts_running(hero, *held, pressed))
            return;
    } else {
        if (!(*pressed & BUTTON_A))
            return;
        *pressed &= (u16)~BUTTON_A;
    }
    if (plus(PLUS_REMOVE_BARRELS_ON_RUN) && (hero->condition & AILMENT_BARREL)) {
        PartyChangeBack(hero);
        *held &= (u16)~BUTTON_A;                /* this press takes no more than that */
        return;
    }
    if (hero->charge_step != 0 || hero->charge_level != 0)
        return;

    hero->may_run = true;
    hero->animation = RUNNING;
    if (hero->speed_x == 0 && hero->speed_y == 0) {
        switch (hero->facing) {
        case FACING_UP:
            hero->speed_y = -1;
            break;
        case FACING_DOWN:
            hero->speed_y = 1;
            break;
        case FACING_RIGHT:
            hero->speed_x = 1;
            break;
        default:
            hero->speed_x = -1;
            break;
        }
    }
    hero->speed_x = run_speed(hero->speed_x);
    hero->speed_y = run_speed(hero->speed_y);
}

/*
 * @routine C2:B665 PlayerRunAll
 * WHAT IT DOES: Looks for each of the three players whether his hero is to run.
 */
void PlayerRunAll(void)
{
    for (int player = 0; player < PLAYERS; player++) {
        Actor *hero = PlayerHero(player);

        if (hero != NULL)
            PlayerRunOne(hero, &g.pads_held[player], &g.pads_pressed[player]);
    }
}
