/* actor_turns.c: one frame of the big enemies and what goes with them: each of the nine records gets its turn. */
#include "actor/actor.h"

#include "actor/actor_drawing.h"
#include "actor/actor_strikes.h"
#include "actor/actor_tiles.h"
#include "engine/effect_doors.h"
#include "engine/spell_levels.h"
#include "menu/actor_acts.h"
#include "menu/actor_turn.h"
#include "sprite/script_run.h"

/* ---- blows ---- */

static u8 capped(int distance)
{
    enum { MOST = 128 };

    if (distance < 0)
        distance = -distance;
    return (u8)(distance < MOST ? distance : MOST);
}

/*
 * @routine C2:0E9B ActorNoteDistances
 * WHAT IT DOES: Notes how far and in which direction each of the three characters is, 128 dots at most each way.
 */
static void note_distances(Actor *a)
{
    for (int i = 0; i < HEROES; i++) {
        int across = (s16)(whole(a->boss.place_x) - g.actors[i].x);
        int down = (s16)(whole(a->boss.place_y) - g.actors[i].y);

        a->gaps[i] = (HeroGap){
            .across = capped(across), .down = capped(down), .hero_left = across >= 0, .hero_above = down >= 0
        };
    }
}

/*
 * @routine C2:0F59 EnemyShowStruck
 * WHAT IT DOES: Marks an actor as struck and lets its colours flash.
 * HOW: Bit 0 is for the actor's own routine to find; bits 4 to 6, set by the blow, are copied one place up.
 */
static void show_struck(Actor *a)
{
    enum { STRUCK = 0x01, FROM_BLOW = 0x70, FLASH = 0xC0 };

    a->boss.struck_marks |= (u8)((a->boss.struck_marks & FROM_BLOW) << 1 | STRUCK);
    a->colour_orders.order = FLASH;
}

/*
 * @routine C2:0F27 EnemyCheckBlows
 * WHAT IT DOES: Finds who strikes whom around an actor, settles what follows, and shows it: a number over its head, or that
 * it was struck.
 */
static void check_blows(Actor *a)
{
    ActorNews news;

    EnemyCheckStrikes(a);
    EnemyCheckStruck(a);
    news = StatusActorTurn(a);
    walk_on_mark_low((u32)(news.walk_on_mark << 8 | news.kind));
    if (news.kind == NEWS_NUMBER)
        EffectShowNumber(a, news.number, news.manner);
    else if (news.kind == NEWS_ACT && (news.act == ACT_ENEMY_STRUCK || news.act == ACT_ENEMY_STRUCK + 1))
        show_struck(a);
}

/* ---- turns ---- */

static KEEP Actor *casting;     /* whose spell has a show of its own that is not over; NULL for none */
KEPT_LINK(casting);

void ActorCastSpellNow(Actor *a)
{
    if (EffectCastSpell(a) == WAITING)
        casting = a;
}

static bool show_goes_on(void)
{
    if (casting != NULL && EffectCastSpell(casting) == DONE)
        casting = NULL;
    return casting != NULL;
}

/* Whether this is one of the frames in which it has a turn: one in four, or all. */
static bool is_its_frame(const Actor *a)
{
    return (a->boss.look & LOOK_EVERY_FRAME) || (((a->boss.look >> 8) ^ g.frame_turn) & 3) == 0;
}

/*
 * @routine C2:0DC7 ActorTakeTurn
 * @routine C2:0F83 ActorRunRoutine
 * WHAT IT DOES: The turn of one actor up to the end of its own routine, which says whether the actor is to go.
 * HOW: A helper's routine is run at once. Any other one that is past its first state stands still while the story or a text
 * halts the actors; else the distances to the characters and the blows are worked out first. *had_turn is false when it had
 * none.
 */
static bool run_routine(Actor *a, bool *had_turn)
{
    bool halted = (g.event_flags[FLAG_ACTORS_HALTED] & 1) || g.text_status.map_changed;

    *had_turn = is_its_frame(a) && ((a->boss.look & LOOK_HELPER) || a->boss.state == 0 || !halted);
    if (!*had_turn)
        return false;
    if (!(a->boss.look & LOOK_HELPER)) {
        note_distances(a);
        check_blows(a);
    }
    a->boss.frames++;
    a->boss.rested++;
    return a->boss.routine(a);
}

/*
 * @routine C2:0E21 ActorEndTurn
 * @routine C2:0E42 ActorAfterRoutine
 * WHAT IT DOES: What follows an actor's own routine: it is taken out of play, or the place of its layer is noted and its
 * animation goes on.
 */
static void end_turn(Actor *a, bool gone)
{
    if (gone) {
        a->state = 0;
        a->effect_done = 0;
        a->boss.every_other_frame = 0;
        g.actor_taken[actor_number(a) - HEROES] = false;
        return;
    }
    if (a->boss.look & LOOK_IS_LAYER)
        ActorNoteLayerPlace(a);
    if (a->boss.look & LOOK_ANIMATED)
        ActorAnimate(a);
}

/*
 * @routine C2:01F9 ActorRunFrame
 * @routine C2:0DB2 ActorRunAll
 * @routine C2:0E36 ActorTurnOver
 * @routine C2:0E39 ActorNextTurn
 * WHAT IT DOES: Runs all actors for one frame and lets go the spell one of them has ready, if its magic points are enough.
 * HOW: The slots of the tile store are given out anew whenever g.frame_turn is 0. The spell waits for a frame in which no
 * tiles were sent there. A spell with a show of its own can begin in any actor's routine; when it is over that actor's turn
 * is ended and the others follow.
 */
Progress ActorRunFrame(void)
{
    enum { BEGIN, TURNS, LAST_SPELL };
    static KEEP Step step;
    static KEEP int number;     /* of the nine records */
    static KEEP bool in_turn;   /* that one's routine has run, and its turn is not ended */
    static KEEP bool gone;

    switch (step_at(&step)) {
    case BEGIN:
        if (g.frame_turn == 0)
            ActorSlotsStart();
        actor_blocks_sent = 0;
        number = 0;
        in_turn = false;
        casting = NULL;
        step_to(&step, TURNS);
        break;
    case LAST_SPELL:
        return show_goes_on() ? WAITING : step_end(&step);
    }

    if (show_goes_on())
        return WAITING;
    for (; number < COUNT(g.actor_taken); number++) {
        Actor *a = &g.actors[HEROES + number];

        if (!in_turn && g.actor_taken[number])
            gone = run_routine(a, &in_turn);
        if (casting != NULL)
            return WAITING;
        if (in_turn)
            end_turn(a, gone);
        in_turn = false;
    }
    if (g.spell_caster != NULL && actor_blocks_sent == 0) {
        Actor *caster = g.spell_caster;

        g.spell_caster = NULL;
        if (MagicSpellCast(caster)) {
            caster->effect = EFFECT_NONE;
            caster->effect_tiles_new = false;
            ActorCastSpellNow(caster);
        }
        if (casting != NULL) {
            step_to(&step, LAST_SPELL);
            return WAITING;
        }
    }
    return step_end(&step);
}
