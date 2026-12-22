/* The main loop of the game on a map, and what may take the heroes out of it. */
#include "som.h"

enum { RECORD = 0x200, HERO_2 = 0x200, HERO_3 = 0x400, LAST_IN_FIRST_SIX = 0x0A00, NEGATIVE = 0x8000 };

/*
 * @routine C0:B03F MapRun
 * WHAT IT DOES: The main loop on a map: sets everything up, then one pass a frame.
 * HOW: The stack starts afresh. After the first vertical blank the interrupts and the reading
 * of the pads are switched on. $56 counts the passes from 0 to 4 and round again, for the
 * work that is shared out over five frames.
 * WAITS: for a vertical blank at the start and for the interrupt to empty bit 1 of $EC; then
 * in each pass for it to empty bit 0.
 * Entry: nothing. Exit: does not return.
 */
void MapRun(void)
{
    enum { FRAME_READY = 0x01, SCREEN_READY = 0x02, PHASES = 5 };

    stack_switch(0x01FF);
    ScreenSwitchOff();
    MapClearVariables();
    MapSetUp();
    u8 kept = ObjectLoadPartyLooks();
    kept = EventStartOnArrival(kept).y;
    while (!(rd8(RDNMI) & 0x80)) {
    }
    (void)rd8(RDNMI);
    wr8(NMITIMEN, 0xB1);
    wr8(blank_wanted, SCREEN_READY);
    while (rd8(blank_wanted) & SCREEN_READY) {
    }
    wr8(frame_turn, 0);
    wr8(frame_turn + 1, 0);
    for (;;) {
        kept = MapRunFrame(kept);
        set8(blank_wanted, FRAME_READY);
        while (rd8(blank_wanted) & FRAME_READY) {
        }
        u8 phase = inc8(frame_turn);
        if (phase >= PHASES) {
            wr8(frame_turn, 0);
        }
    }
}

/*
 * @routine C0:B08C MapRunFrame
 * WHAT IT DOES: One pass of the main loop: events, fades, scrolling, the pads, everybody's moves,
 * the way out of the map, the tiles that move and the drawing.
 * HOW: A row of calls. A running event has its turn only in the pass where $56 is 3.
 * WAITS: as the routines it calls do.
 * Entry: y only handed on. Exit: y as the drawing leaves it.
 */
u8 MapRunFrame(u8 y)
{
    y = EventTextStep(y);
    if (rd8(event_state) != 0 && rd8(frame_turn) == 3) {
        EventRunFar(y);
    }
    SpriteBeginFrame();
    ScreenLogoStep();
    (void)ScreenEffectsStep(0);
    MapScrollByItself();
    struct r_a16_y8 pads = ScreenReadPads(y);
    ObjectWalkParty(PlayerSteerHeroes(LO(pads.a)));
    MapCheckLeaving();
    struct r_a8_y8 moved = MapScrollFindEdges();
    y = MapPicturesTurn(moved.a, moved.y);
    y = MapAnimateTiles(y);
    y = MapColourMotionStep(y);
    struct r_a16_y16 party = ObjectUpdateParty(y);
    MapRunShare(party.a, party.y);
    y = ObjectDrawAll();
    SpriteHideLeftOver();
    return y;
}

/*
 * @routine C0:B0D3 MapRunShare
 * WHAT IT DOES: Does the part of the work that falls to this frame.
 * HOW: By $56. In 0 to 2 a third of the other objects are animated, and then the order of drawing
 * is made, the hold of bit 6 of $F1 is looked after, or the players' buttons are obeyed. In 3 the
 * heroes' bodies and what the first one holds are animated, in 4 what the other two hold;
 * $2A asks for one more thing there.
 * WAITS: as the buttons' routines do.
 * Entry: a, of which only the high byte means anything, and y are only handed on. Exit: nothing.
 */
void MapRunShare(u16 a, u16 y)
{
    switch (rd8(frame_turn)) {
    case 0:
        (void)ObjectSortDrawOrder(ObjectAnimateFirstThird(y));
        break;
    case 1:
        MapReleaseHold(0);
        ObjectAnimateSecondThird(y);
        break;
    case 2:
        PlayerObeyMenuButtons(ObjectAnimateLastThird(W(HI(a), 0), y).a);
        break;
    case 3:
        ObjectAnimateParty(y);
        break;
    default:
        if (rd8(colour_shift_mode) != 0) {
            ScreenColoursStep();
        }
        ObjectMakeHeldSecondThird();
        break;
    }
}

/*
 * @routine C0:B102 MapReleaseHold
 * WHAT IT DOES: Takes bit 6 of $F1, which holds everybody still, away once nobody in play has $C0 or
 * more at $E060.
 * HOW: Looks at the first six records, or at the heroes' three while bit 7 of $ED is clear, from the
 * last down; the first one found busy leaves the bit set.
 * WAITS: no.
 * Entry: a is not used. Exit: nothing.
 */
void MapReleaseHold(u8 a)
{
    enum { HELD = 0x40, BUSY = 0xC0 };

    (void)a;
    if (!(rd8(hold_marks) & HELD)) {
        return;
    }
    u16 record = (rd8(map_has_fights) & 0x80) ? LAST_IN_FIRST_SIX : HERO_3;
    do {
        u8 state = rd8(object_state + record);
        if (state != 0 && !(state & 0x80)) {
            if (rd8(object_effect + record) >= BUSY) {
                return;
            }
        }
        record -= RECORD;
    } while (!(record & NEGATIVE));
    clear8(hold_marks, HELD);
}

/* How far the screen is shaken in this frame, by $49, for one direction. */
static void shake(u32 offset, u8 order)
{
    enum { BY_TWO = 0x40, BY_FOUR = 0x20 };

    if (order & BY_TWO) {
        wr8(offset, (u8)((rd8(frame_counter) & 1) << 1));
    }
    if (rd8(screen_shake) & BY_FOUR) {
        set8(offset, (u8)((rd8(frame_counter) & 1) << 2));
    }
}

/* Sound asked for at $95 with bit 7: played in one frame of four. */
static void play_waiting_sound(void)
{
    if (!(rd8(object_sound) & 0x80)) {
        return;
    }
    if ((rd8(frame_counter) & 3) != 0) {
        return;
    }
    u8 sound = rd8(object_sound) & 0x7F;
    wr8(object_sound, sound);
    wr8(sound_order + 1, sound);
    wr8(sound_order, 2);
    wr8(sound_order + 2, 0);
    wr8(sound_order + 3, rd8(object_sound_side));
    SoundOrderDoor();
}

/* The event of the tile a hero has just stepped on, if the tile has one. */
static void start_tile_event(void)
{
    for (u16 hero = HERO_3; !(hero & NEGATIVE); hero -= RECORD) {
        if (rd8(object_lift + hero) != 0) {
            continue;
        }
        u8 tile = rd8(object_tile_new + hero);
        if (tile < rd8(event_field_first)) {
            continue;
        }
        tile = (u8)(tile - rd8(event_field_first));
        wr8(scratch_a, (u8)(tile << 1));
        u8 past_entry = (rd8(map_header_marks) & 4) >> 1;
        wr8(scratch_a, (u8)(past_entry + rd8(scratch_a)));
        wr8(object_tile_new + hero, 0);
        wr8(scratch_b, 0);

        u16 map = (u16)(rd16(map_number) << 1);
        u16 list = rd16(map_event_lists + map);
        list += rd16(scratch_a);
        wr16(scratch_a, rd16(layer_movements + list));
        wr16(object_speed_x + hero, 0);
        wr16(object_rise + hero, 0);
        u16 event = rd16(scratch_a) & 0x0FFF;
        wr16(led_hero, hero);
        (void)EventStartFar(event, 0, false);
        return;
    }
}

/*
 * @routine C0:B4FE MapCheckLeaving
 * WHAT IT DOES: Shakes the screen, plays a waiting sound and looks whether the heroes leave the map
 * or step on a tile with an event.
 * HOW: When the hidden count at $2B is $27, bit 7 of $ED is set and R alone of its byte is held, C2:CFB8 is
 * called, which shows two other tiles for a second. The shaking goes to $5E (across) or $5F
 * (down). With bit 2 of $E8 the map scrolls by 8 lines a frame in the last 128 of 256 frames while
 * the screen fades; then C6:4000 is called and the map started anew. $FF: bit 7 takes off, bit 6
 * goes through a door and starts the map anew, bit 5 has the
 * hero walk on; the first two wait for the end of the fade, bit 0 of $E2. A led hero on a door
 * ($E04A) goes there. Last, unless an event runs, a tile number at $E04B of at least $4D stands for an
 * event: the map's list is found through C8:4000, and its first entry belongs to the map
 * itself when bit 2 of $B8 is set. The hero is stopped and leads from then on.
 * WAITS: when the map is started anew or the flight begins, as those do; they do not return.
 * Entry: nothing. Exit: nothing.
 */
void MapCheckLeaving(void)
{
    enum {
        FADING = 0x01,
        ENDS = 0x04,
        TAKES_OFF = 0x80,
        THROUGH_DOOR = 0x40,
        WALKS_ON = 0x20,
        SHAKES_DOWN = 0x80,
        SHAKE_FRAMES = 0x1F,
        WAY_IN = 0x1F
    };

    if (rd8(secret_presses) == 0x27) {
        if (!(rd8(map_has_fights) & 0x80)) {
            wr8(secret_presses, 0);
        } else if (rd8(pads_held) == 0x10) {
            (void)ScreenSwapLetters();
            wr8(secret_presses, 0);
        }
    }

    wr8(flight_slowness_or_shake_x, 0);
    wr8(flight_facing_or_shake_y, 0);
    u8 order = rd8(screen_shake);
    if (order != 0) {
        shake((order & SHAKES_DOWN) ? flight_facing_or_shake_y : flight_slowness_or_shake_x, order);
        order = rd8(screen_shake);
        if (order & SHAKE_FRAMES) {
            order--;
            wr8(screen_shake, order);
            if ((order & SHAKE_FRAMES) == 0) {
                wr8(screen_shake, 0);
            }
        }
    }
    play_waiting_sound();

    if (rd8(map_arrival_kind) & ENDS) {
        u8 frame = rd8(frame_counter);
        if (!(frame & 0x80)) {
            return;
        }
        if (frame == 0x80) {
            (void)ScreenFadeOutFast();
        }
        wr8(scroll_step_y, 0x88);
        wr8(scroll_step_x, 0);
        (void)MapScrollFirstLeadsDoor(0x88);
        if (rd8(screen_effects) & FADING) {
            return;
        }
        ScreenSwitchOff();
        FlightFlammieArrives();
        wr8(map_arrival_kind, 0x83);
        MapRun();
        return;
    }

    if (rd8(leave_state) & TAKES_OFF) {
        if (rd8(screen_effects) & FADING) {
            return;
        }
        wr8(screen_effects, 0);
        wr8(NMITIMEN, 0);
        bool lands = (rd8(leave_state) & 1) != 0;
        wr8(flight_spin, lands ? 0x80 : 0x7F);
        wr8(leave_state, 0);
        wr8(flight_height, 0x44);
        FlightStartFromMap(lands);
        return;
    }
    if (rd8(leave_state) & THROUGH_DOOR) {
        if ((rd8(leave_way_and_facing) & WAY_IN) != WAY_IN) {
            MapLeaveStart();
            return;
        }
        if (rd8(screen_effects) & FADING) {
            return;
        }
        wr8(screen_effects, 0);
        wr8(NMITIMEN, 0);
        wr8(leave_state, 0);
        MapRun();
        return;
    }
    if (rd8(leave_state) & WALKS_ON) {
        MapLeaveWalkEnds();
        return;
    }

    if (rd8(object_tile_calls) != 0) {
        MapLeaveTakenBack(0);
        return;
    }
    if (rd8(girl_tile_calls) != 0) {
        MapLeaveTakenBack(HERO_2);
        return;
    }
    if (rd8(sprite_child_tile_calls) != 0) {
        MapLeaveTakenBack(HERO_3);
        return;
    }
    if (rd8(event_state) == 0) {
        start_tile_event();
    }
}
