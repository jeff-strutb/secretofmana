/* Events: starting them by number and reading them order by order. */
#include "som.h"

/* $D0: what the event reader is doing. From $80 on it waits for something. */
enum { EVENT_NONE = 0, EVENT_READS = 1, EVENT_CALLED = 0xFF };

/* An event may go on: the presses noted for the three players are forgotten. */
static void forget_presses(void)
{
    wr8(pads_pressed, 0);
    wr8(pads_pressed + 1, 0);
    wr8(pads_pressed + 2, 0);
}

/*
 * @routine C1:E753 EventStartFromActor
 * WHAT IT DOES: Starts an event, or uses a door, for code that has a direct page of its own.
 * HOW: Puts the direct page at 0 for the time and does the work in the common routine.
 * WAITS: no.
 * Entry: a the number, y handed through. Exit: a and y as the common routine leaves them.
 */
struct r_a16_y8 EventStartFromActor(u16 a, u8 y)
{
    struct r_a16_y16_v out = EventStart(a, y, false);
    return (struct r_a16_y8){ out.a, (u8)out.y };
}

/*
 * @routine C1:E76D EventStartFar
 * WHAT IT DOES: Starts an event, or uses a door.
 * HOW: A far door to the common routine.
 * WAITS: no.
 * Entry: a the number, y and v handed through. Exit: a, y and v as the common routine leaves them.
 */
struct r_a16_y16_v EventStartFar(u16 a, u16 y, bool v)
{
    return EventStart(a, y, v);
}

/* The first event of a row begins: the led hero's player is held, and the hero stands still. */
static struct r_a16_y16_v begin_event(bool v)
{
    forget_presses();
    u16 hero = rd16(led_hero);
    u8 players = rd8(object_player + hero) & 7;
    if (players != 0) {
        set8(player_hero_bits + (players >= 4 ? 2u : players >= 2 ? 1u : 0u), 0x80);
    }
    if (rd8(leave_state) == 0) {
        wr16(object_speed_x + hero, 0);
        wr16(object_rise + hero, 0);
    }
    struct r_a16_y16 out = EventHaltHero(hero);
    return (struct r_a16_y16_v){ out.a, out.y, v };
}

/* Numbers below $800 are events. */
static struct r_a16_y16_v start_event(u16 number, u16 y, bool v)
{
    wr16(scratch_a, number);
    u16 state = rd16(event_state) & 0xFF;
    if (state != EVENT_NONE && state != EVENT_CALLED) {
        forget_presses();
        return (struct r_a16_y16_v){ state, y, v };
    }
    number = rd16(scratch_a);
    u32 starts = number < 0x400 ? event_starts_low : event_starts_high;
    u16 start = rd16(starts + (number & 0x3FFu) * 2);
    wr16(event_pointer, start);
    wr8(event_pointer + 2, BANK(starts));
    bool called = rd8(event_state) != EVENT_NONE;
    wr8(event_state, EVENT_READS);
    if (called) {
        return (struct r_a16_y16_v){ W(HI(start), EVENT_READS), y, v };
    }
    return begin_event(v);
}

/* Numbers from $800 to $BFF are the doors between maps, four bytes each. */
static struct r_a16_y16_v use_door(u16 number)
{
    struct r_y16_v kept = MapNoteReturnAndKeep();
    number &= 0x03FF;
    wr16(door_number, number);
    u16 door = (u16)(number * 4);
    wr16(map_number, rd16(doors + door) & 0x01FF);
    wr16(map_next_x, (u16)((rd16(doors + 1 + door) & 0xFF) >> 1));
    u16 arrival = rd16(doors + 2 + door);
    wr16(map_next_y, arrival);
    wr8(leave_state, 0x40);
    wr8(map_arrival_kind, 0);
    forget_presses();
    return (struct r_a16_y16_v){ W(HI(arrival), 0x40), kept.y, kept.v };
}

/* A place given in steps of 16 dots, across and down. */
static void set_place(u16 place)
{
    wr16(scratch_a, place);
    wr16(world_x, (u16)((place & 0xFF) << 4));
    wr16(world_y, (u16)((rd16(scratch_b) & 0xFF) << 4));
}

/*
 * @routine C1:E77B EventStart
 * WHAT IT DOES: Starts what a number stands for: an event, a door to another map, or a flight.
 * HOW: Below $800 an event: its start is looked up in bank C9 or CA, unless one is running. If the state
 * is $FF an event calls another, and only the pointer changes; else the player of the led hero is held
 * and the hero stands still. From $800 a door: map, place and way of arriving come from the table at
 * C8:3000. From $C00 and from $D00 a place out of a table at C6:7A80 or C6:7C80, unless bit 7 of $FF
 * tells that a change of maps is on its way. Above $D80 nothing.
 * WAITS: no.
 * Entry: a the number, y and v handed through. Exit: a, y and v as the last step left them.
 */
struct r_a16_y16_v EventStart(u16 a, u16 y, bool v)
{
    if (a < 0x0800) {
        return start_event(a, y, v);
    }
    if (a < 0x0C00) {
        return use_door(a);
    }
    struct r_a16_y16_v out = { a, y, v };
    if (a < 0x0D80) {
        u16 change = rd16(flight_spin);
        out.v = (change & 0x4000) != 0;
        if (!(change & 0x8000)) {
            if (a < 0x0D00) {
                set_place(rd16(flight_places + (a & 0xFFu) * 2));
                wr16(flight_heading, 0);
                wr8(map_arrival_kind, 4);
                out = MapNoteReturnFar();
            } else {
                u16 place = (u16)((a & 0x7F) * 4);
                set_place(rd16(map_change_places + place));
                u16 landing = rd16(map_change_places + 2 + place);
                wr16(flight_goal_x, landing);
                struct r_a8_y16 left = MapLeaveForFlight();
                out.a = W(HI(landing), left.a);
                out.y = left.y;
            }
        }
    }
    forget_presses();
    return out;
}

/*
 * @routine C1:E8C7 EventRunFar
 * WHAT IT DOES: Gives the running event its turn in this frame.
 * HOW: A far door to the routine that follows.
 * WAITS: no.
 * Entry: y handed through. Exit: nothing.
 */
void EventRunFar(u8 y)
{
    EventRun(y);
}

/*
 * @routine C1:E8D3 EventRun
 * WHAT IT DOES: The heart of the events: does the next order, or looks whether a wait is over.
 * HOW: Rests while the screen fades (bit 0 of $E2), maps change ($FF), $52 is not 0 or bit 2 of $E8 is
 * set. A state from $80 on is a wait, with a routine of its own. Else the order's first two bytes are
 * put at $0004 and the first one chooses the routine; all from $50 on share the last, the text. An order
 * that is done at once comes back here for the next, others end the turn.
 * WAITS: no.
 * Entry: y handed through. Exit: nothing.
 */
void EventRun(u8 y)
{
    enum { ORDER_TEXT = 0x50 };

    u8 busy = rd8(screen_effects) & 1;
    busy |= rd8(leave_state);
    busy |= rd8(logo_stage);
    if (busy != 0 || (rd8(map_arrival_kind) & 4)) {
        return;
    }
    u8 state = rd8(event_state);
    if (state & 0x80) {
        u8 wait = (u8)(state << 1);
        EventWaitTable(wait, wait, y);
        return;
    }
    u16 order = rd16(rd24(event_pointer));
    wr16(scratch_e, order);
    u8 which = LO(order) < ORDER_TEXT ? LO(order) : ORDER_TEXT;
    which = (u8)(which << 1);
    EventOrderTable(which, W(HI(order), which), which, y);
}

/*
 * @routine C1:E9C4 EventOrderEnd
 * WHAT IT DOES: Event order $00: the event is over.
 * HOW: Clears the event's state and the gathering of the party, forgets the presses and lets the three
 * players go.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderEnd(void)
{
    wr8(hold_marks, 0);
    wr8(event_state, EVENT_NONE);
    wr8(party_gathering, 0);
    wr8(event_object, 0);
    wr8(event_object + 1, 0);
    forget_presses();
    clear8(player_hero_bits, 0x80);
    clear8(player_hero_bits + 1, 0x80);
    clear8(player_hero_bits + 2, 0x80);
}

/*
 * @routine C1:E9E7 EventOrderPause
 * WHAT IT DOES: Event order $01: nothing for one frame.
 * HOW: Goes on by the one byte and ends the turn.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderPause(void)
{
    inc16(event_pointer);
}

/*
 * @routine C1:E9EC EventOrderReturn
 * WHAT IT DOES: Event order $02: back into the event that called this one.
 * HOW: Takes the pointer kept at $D6 and reads on. Only one is kept.
 * WAITS: no.
 * Entry: y handed through. Exit: nothing.
 */
void EventOrderReturn(u8 y)
{
    wr8(event_pointer, rd8(event_return_pointer));
    wr8(event_pointer + 1, rd8(event_return_pointer + 1));
    wr8(event_pointer + 2, rd8(event_return_pointer + 2));
    EventRun(y);
}

/*
 * @routine C1:EAF0 EventOrderJump
 * WHAT IT DOES: Event orders $10 to $17: goes over to another event.
 * HOW: The number is the low three bits of the order and the byte behind it. The state is cleared first,
 * so the event starts as a fresh one.
 * WAITS: no.
 * Entry: y handed through. Exit: nothing.
 */
void EventOrderJump(u8 y)
{
    wr8(event_state, EVENT_NONE);
    u16 order = rd16(scratch_e);
    struct r_a16_y16_v out = EventStart(W(LO(order), HI(order)) & 0x07FF, y, false);
    if (rd8(event_state) != EVENT_NONE) {
        EventRun((u8)out.y);
    }
}

/*
 * @routine C1:EBF2 EventOrderCall
 * WHAT IT DOES: Event orders $20 to $27: does another event and comes back.
 * HOW: Keeps the pointer behind the order at $D6, sets the state to $FF for the start routine and hands
 * it the number, made as for a jump.
 * WAITS: no.
 * Entry: y handed through. Exit: nothing.
 */
void EventOrderCall(u8 y)
{
    wr8(event_return_pointer + 2, rd8(event_pointer + 2));
    wr8(event_state, EVENT_CALLED);
    wr16(event_return_pointer, (u16)(rd16(event_pointer) + 2));
    u8 high = rd8(scratch_e) & 7;
    u8 low = rd8(scratch_f);
    struct r_a16_y16_v out = EventStart(W(high, low), y, false);
    if (rd8(event_state) != EVENT_NONE) {
        EventRun((u8)out.y);
    }
}

/*
 * @routine C1:EC1A EventOrderWait
 * WHAT IT DOES: Event order $28: waits a number of frames, or for a button.
 * HOW: With 0 behind the order the state becomes $83 and the presses of the led hero's player are
 * forgotten; else $82, with the frames in $4F. If no player leads the hero, a byte at $1CB is cleared
 * instead.
 * WAITS: no; the wait is a state of the event.
 * Entry: a's high byte, the order's second byte, is the index's too. Exit: nothing.
 */
void EventOrderWait(u16 a)
{
    enum { WAITS_FOR_FRAMES = 0x82, WAITS_FOR_BUTTON = 0x83 };

    u8 frames = rd8(scratch_f);
    if (frames == 0) {
        wr8(event_state, WAITS_FOR_BUTTON);
        u16 hero = rd16(led_hero);
        u8 player = (u8)(rd8(object_player + hero) - 1);
        if (player == 3) {
            player = 2;
        }
        wr8(DP(pads_pressed, W(HI(a), player)), 0);
    } else {
        wr8(event_wait_frames, frames);
        wr8(event_state, WAITS_FOR_FRAMES);
    }
    inc16(event_pointer);
    inc16(event_pointer);
}

/*
 * @routine C1:F2E9 EventWaitGather
 * WHAT IT DOES: State $80 of an event: waits until the party has gathered.
 * HOW: Reads on once $4E is 0.
 * WAITS: no; it looks once a frame.
 * Entry: y handed through. Exit: nothing.
 */
void EventWaitGather(u8 y)
{
    if (rd8(party_gathering) != 0) {
        return;
    }
    wr8(event_state, EVENT_READS);
    EventRun(y);
}

/*
 * @routine C1:F2F5 EventWaitText
 * WHAT IT DOES: State $81 of an event: waits until the text has been read.
 * HOW: Once $48 is 0 the event goes on where the text's pointer stands.
 * WAITS: no; it looks once a frame.
 * Entry: y handed through. Exit: nothing.
 */
void EventWaitText(u8 y)
{
    if (rd8(event_text_runs) != 0) {
        return;
    }
    wr8(event_pointer, rd8(text_pointer));
    wr8(event_pointer + 1, rd8(text_pointer + 1));
    wr8(event_pointer + 2, rd8(text_pointer + 2));
    wr8(event_state, EVENT_READS);
    EventRun(y);
}
