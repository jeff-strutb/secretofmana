/* Effects that the enemies' code starts on an actor. */
#include "engine/effect_doors.h"

#include "engine/number_show.h"
#include "engine/spells.h"

/*
 * @routine C1:8015 EffectShowNumber
 * WHAT IT DOES: Shows a number over an actor's head, in a row of the numbers' colours. Nothing while an event holds the party.
 */
void EffectShowNumber(Actor *a, u16 number, u8 colours)
{
    enum { HELD_BY_EVENT = 0x80 };

    if (g.hold_marks & HELD_BY_EVENT)
        return;
    a->effect_colours = colours;
    a->effect_tiles_new = true;
    EffectNumberStart(a, number);
}

/*
 * @routine C1:806F EffectCastSpell
 * WHAT IT DOES: Has an actor cast its spell at once: it is prepared and let go without the time of gathering between.
 */
Progress EffectCastSpell(Actor *caster)
{
    enum { BEGIN, LETS_GO };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        MagicSpellGather(caster);
        step_to(&step, LETS_GO);
    }
    if (MagicSpellLetGo(caster) == WAITING)
        return WAITING;
    return step_end(&step);
}
