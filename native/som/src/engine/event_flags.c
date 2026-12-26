/* The events' orders for the story's flags: setting them, counting them and choosing by them; and who is there by them. */
#include "engine/event_flags.h"

#include "engine/event_orders.h"
#include "engine/health_frames.h"
#include "engine/light_ring.h"

enum { VALUE = 0x0F };

/*
 * @routine C1:EC8D EventSetFlagAndRun
 * WHAT IT DOES: Gives a flag a new value. The low four bits are what the events use; the others stay as they are.
 */
static void set_flag(u8 flag, u8 value) { g.event_flags[flag] = (u8)((g.event_flags[flag] & ~VALUE) | value); }

/*
 * @routine C1:EC46 EventOrderFlagUp
 * WHAT IT DOES: Event order $29: counts a flag up by one, at most to 15.
 * HOW: Flag 0, the beginning of the game, is special while it is 0: the first time only the map is marked as one with fights and the
 * buttons pressed are forgotten. With that mark it becomes 1, a light opens around the first hero, and from then on there is the
 * status line.
 */
EventGoes EventOrderFlagUp(const u8 *order)
{
    enum { BEGIN, LIGHT };
    static KEEP Step step;
    u8 flag = order[1];

    if (step_at(&step) == BEGIN) {
        if (flag != 0 || g.event_flags[0] != 0) {
            u8 value = (g.event_flags[flag] + 1) & VALUE;

            set_flag(flag, value != 0 ? value : VALUE);
            EventPass(2);
            return EVENT_GOES_ON;
        }
        if (!g.map_has_fights) {
            g.map_has_fights = true;
            for (int player = 0; player < COUNT(g.pads_pressed); player++)
                g.pads_pressed[player] = 0;
            EventPass(2);
            return EVENT_GOES_ON;
        }
        g.event_flags[0] = 1;
        step_to(&step, LIGHT);
    }
    if (EffectLightRing() == WAITING)
        return EVENT_STAYS;
    ScreenHealthRebuild();
    EventPass(2);
    step_end(&step);
    return EVENT_RESTS;
}

/*
 * @routine C1:EC7F EventOrderFlagDown
 * WHAT IT DOES: Event order $2A: counts a flag down by one, at least to 0.
 */
EventGoes EventOrderFlagDown(const u8 *order)
{
    u8 value = g.event_flags[order[1]] & VALUE;

    set_flag(order[1], value != 0 ? value - 1 : 0);
    EventPass(2);
    return EVENT_GOES_ON;
}

/*
 * @routine C1:EE8C EventOrderFlagSet
 * WHAT IT DOES: Event order $30: gives a flag a value. The event's turn ends.
 */
EventGoes EventOrderFlagSet(const u8 *order)
{
    set_flag(order[1], order[2]);
    EventPass(3);
    return EVENT_RESTS;
}

/*
 * @routine C1:F140 EventOrderIfFlag
 * WHAT IT DOES: Event order $42: does the next order only if a flag lies in a span; outside it two bytes more are passed.
 */
EventGoes EventOrderIfFlag(const u8 *order)
{
    u8 value = g.event_flags[order[1]];
    int least = order[2] >> 4;
    int most = order[2] & 0x0F;

    return EventChoose(order, 3, value >= least && value <= most);
}

/*
 * @routine C1:F175 EventFlagBits
 * WHAT IT DOES: Joins a flag's value and a number, in the way that the upper half of `how` says. True when the result is not 0.
 */
static bool EventFlagBits(u8 how, u8 flag, u8 number)
{
    enum { SET = 0x30 /* either bit */, TURN = 0x40, STORE = 0x80 };
    u8 value = g.event_flags[flag] & VALUE;

    if (how & SET)
        value |= number;
    else if (how & TURN)
        value ^= number;
    if (how & STORE)
        set_flag(flag, value);
    return value != 0;
}

/*
 * @routine C1:F16F EventOrderFlagBits
 * @routine C1:F1C6 EventGoOnAt
 * WHAT IT DOES: Event order $43: works on a flag with a number and goes on only if the result is not 0. Else the order is done
 * again in the event's next turn, until something else changes the flag.
 */
EventGoes EventOrderFlagBits(const u8 *order)
{
    if (!EventFlagBits(order[1], order[2], order[1] & VALUE))
        return EVENT_RESTS;
    EventPass(3);
    return EVENT_GOES_ON;
}

/*
 * @routine C1:F1CF EventOrderTwoFlags
 * WHAT IT DOES: Event order $48: the same with the value of another flag for the number.
 * HOW: A mistake of the original: with a result of 0 the event goes on one byte further in its next turn, so that the byte which
 * says how is taken for an order.
 */
EventGoes EventOrderTwoFlags(const u8 *order)
{
    if (!EventFlagBits(order[1], order[2], g.event_flags[order[3]] & VALUE)) {
        EventPass(1);
        return EVENT_RESTS;
    }
    EventPass(4);
    return EVENT_GOES_ON;
}

/*
 * @routine C2:C757 EventFlagInRange
 * WHAT IT DOES: Tells whether the story has an object of the map's table there now.
 */
bool EventFlagInRange(const Place *place)
{
    u8 value = g.event_flags[place->flag];

    return value >= place->flag_least && value <= place->flag_most;
}
