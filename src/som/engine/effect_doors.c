/* Doors into the effects' code for the other banks, and the small steps right behind them. */
#include "som.h"

/*
 * @routine C1:8000 EventDoorStart
 * WHAT IT DOES: Door for other banks to C1:E753, which starts an event or goes through a door by number.
 * HOW: A jump.
 * WAITS: no.
 * Entry: the number and y, handed on. Exit: what C1:E753 hands back.
 */
struct r_a16_y8 EventDoorStart(u16 number, u8 y)
{
    return EventStartFromActor(number, y);
}

/*
 * @routine C1:8003 EffectDoorObjectOrder
 * WHAT IT DOES: Door for other banks to C1:CB12, which carries out one order of the animation scripts for
 * an object.
 * HOW: A jump.
 * WAITS: no.
 * Entry: the order and the object's record. Exit: what C1:CB12 hands back.
 */
u16 EffectDoorObjectOrder(u16 order, u16 who)
{
    return ObjectColoursOrder(order, who);
}

/*
 * @routine C1:8009 EffectDoorUnpackTiles
 * WHAT IT DOES: Door for other banks to C1:C583, which opens packed sprite tiles out.
 * HOW: A jump.
 * WAITS: no.
 * Entry: a, x and y as C1:C583 takes them. Exit: nothing.
 */
void EffectDoorUnpackTiles(u16 a, u16 to, u16 from)
{
    ObjectTilesUnpackBySet(a, to, from);
}

/*
 * @routine C1:800C EffectDoorHoldAnimation
 * WHAT IT DOES: Door for other banks to EffectHoldAnimation. Nothing found uses it.
 * HOW: A jump.
 * WAITS: no.
 * Entry: the animation and the object's record. Exit: nothing.
 */
void EffectDoorHoldAnimation(u8 animation, u16 who)
{
    EffectHoldAnimation(animation, who);
}

/*
 * @routine C1:800F EffectDoorCastSpell
 * WHAT IT DOES: Door for other banks to EffectCastSpell.
 * HOW: A jump.
 * WAITS: no.
 * Entry: the caster's record and y, handed on. Exit: what EffectCastSpell hands back.
 */
struct r_a16_x8_y8 EffectDoorCastSpell(u16 who, u8 y)
{
    return EffectCastSpell(who, y);
}

/*
 * @routine C1:8012 EffectDoorScreenCall
 * WHAT IT DOES: Door for other banks to EffectScreenCall. Nothing found uses it.
 * HOW: A jump.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EffectDoorScreenCall(void)
{
    EffectScreenCall();
}

/*
 * @routine C1:8015 EffectShowNumber
 * WHAT IT DOES: Shows a number over an object's head, for code of other banks.
 * HOW: Sets direct page and data bank to those of this code. Does nothing while bit 7 of $F1 is set. Else
 * the row of colours goes to the object's record, $E061 of it is set to 1, the number goes to $1E and
 * EffectNumberStart does the rest.
 * WAITS: for a hero until the vertical blank interrupt has cleared bit 1 of $EC.
 * Entry: the row of colours for the number, the object's record, the number. Exit: the
 * number itself while halted, else what EffectNumberStart leaves in y; nobody needs it.
 */
u16 EffectShowNumber(u8 colours, u16 who, u16 number)
{
    u8 halted = rd8(hold_marks);

    if (halted & 0x80) {
        return number;
    }
    wr8(object_effect_colours + who, colours);
    wr8(object_missiles_fly + who, 1);
    wr16(work_o, number);
    return EffectNumberStart(W(0x7E, 1), who, number, (halted & 0x40) != 0).y;
}

/*
 * @routine C1:803D EffectScreenCall
 * WHAT IT DOES: Calls C0:CB8C with direct page and data bank 0, for code that has them elsewhere.
 * HOW: Saves both, sets them, calls, and puts them back.
 * WAITS: as C0:CB8C does.
 * Entry: nothing. Exit: nothing.
 */
void EffectScreenCall(void)
{
    MapPictureRedrawFar();
}

/*
 * @routine C1:8052 EffectHoldAnimation
 * WHAT IT DOES: Stops an object and puts it into an animation it stays in.
 * HOW: Sets the animation and stops its speed, lets C1:CA6C end what the object was at, and marks it busy
 * with $40 in $E01C and $80 in $E064 of its record. C1:CA6C hands a high byte of A and a Y through that
 * have no use here.
 * WAITS: no.
 * Entry: the animation and the object's record. Exit: nothing.
 */
void EffectHoldAnimation(u8 animation, u16 who)
{
    wr8(object_animation + who, animation);
    wr8(object_speed_x + who, 0);
    wr8(object_speed_y + who, 0);
    (void)ObjectBringToRest(animation, who, 0);
    wr8(object_deed + who, 0x40);
    wr8(object_order_done + who, 0x80);
}

/*
 * @routine C1:806F EffectCastSpell
 * WHAT IT DOES: Has an actor cast its spell at once, for code of other banks.
 * HOW: Sets data bank and direct page, prepares the spell and lets it go without the time of
 * gathering between.
 * WAITS: no.
 * Entry: the caster's record and y, handed on. Exit: a and y as the last step leaves them, and the low
 * byte of the record.
 */
struct r_a16_x8_y8 EffectCastSpell(u16 who, u8 y)
{
    struct r_a16_x16_y16_v ready = MagicSpellGather(0, who, y);
    struct r_a16_x16_y16_c_v cast = MagicSpellLetGo(ready.a, ready.x, ready.y, false);
    struct r_a16_x8_y8 end = { cast.a, (u8)cast.x, (u8)cast.y };
    return end;
}
