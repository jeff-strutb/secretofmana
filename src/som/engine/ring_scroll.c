/* Scrolling the map so that there is room: for the ring menu, and at the game's opening. */
#include "som.h"

enum { FRAME_READY = 0x01, BACKWARDS = 0x80 };

/* Tells the interrupt that a frame is ready and waits until it is shown. */
static void show_frame(void)
{
    wr8(blank_wanted, FRAME_READY);
    while (rd8(blank_wanted) & FRAME_READY) {
    }
}

/*
 * @routine C0:BEFC MenuOpenRingOverMap
 * WHAT IT DOES: Opens the ring menu of a hero and goes back to the map after it.
 * HOW: A hero who is busy has none. The map is scrolled down as far as the heroes
 * need room above them, the sprites are drawn and ordered once more, and after
 * the menu they are emptied and the map is scrolled back, unless bit 2 of $E8 was
 * set meanwhile.
 * WAITS: for the vertical blank, and as long as the menu is open.
 * Entry: x the record of the hero whose player asked, y that of the hero whose
 * ring it is. Exit: nothing.
 */
void MenuOpenRingOverMap(u16 x, u16 y)
{
    u8 busy = rd8(object_deed + y);
    busy |= rd8(object_effect + y);
    if (busy != 0) {
        return;
    }
    wr16(led_hero, y);
    set8(blank_wanted, FRAME_READY);
    while (rd8(blank_wanted) & FRAME_READY) {
    }
    MapScrollForRing(y, false);
    ObjectDrawForMenu();
    MenuOpenRing(x, y);
    struct r_a16_x16 emptied = SpriteTableClear();
    if (!(rd8(map_arrival_kind) & 0x04)) {
        MapScrollForRing(emptied.x, true);
    }
}

/* Notes a hero's line if he is in play, led by nobody and higher up than all before. */
static void note_highest(u32 state_at, u32 player_at, u32 line_at)
{
    u8 state = rd8(state_at);
    if (state == 0 || state & 0x80) {
        return;
    }
    if (rd8(player_at) != 0) {
        return;
    }
    u8 line = rd8(line_at);
    if (line < rd8(work_p)) {
        wr8(work_p, line);
    }
}

/*
 * @routine C0:BFA2 MapScrollForRing
 * WHAT IT DOES: Scrolls the map down until the heroes have room for the ring menu,
 * or back again.
 * HOW: The highest line of the hero concerned and of those nobody leads should be
 * 100 or more; what is missing, 28 dots at most, is kept at $1F and scrolled in
 * one step below 15 dots and in two steps from there on. Back it goes by the same
 * number.
 * WAITS: for the vertical blank after each step.
 * Entry: x the hero's record, carry clear to make room, set to go back. Exit:
 * nothing.
 */
void MapScrollForRing(u16 x, bool c)
{
    enum { LINE_WANTED = 100, MOST = 28, ONE_STEP = 15, FIRST_STEP = 14 };

    u8 way = 0;
    u8 dots;
    if (c) {
        dots = rd8(work_p);
        if (dots == 0) {
            return;
        }
    } else {
        wr8(work_p, rd8(object_screen_y + x));
        note_highest(object_state, object_player, object_screen_y);
        note_highest(girl_state, girl_player, girl_screen_y);
        note_highest(sprite_child_state, sprite_child_player, sprite_child_screen_y);
        if (rd8(work_p) >= LINE_WANTED) {
            wr8(work_p, 0);
            return;
        }
        dots = (u8)(LINE_WANTED - rd8(work_p));
        if (dots >= MOST) {
            dots = MOST;
        }
        wr8(work_p, dots);
        way = BACKWARDS;
    }
    if (dots < ONE_STEP) {
        MapScrollDownAndShow(dots | way);
        return;
    }
    MapScrollDownAndShow(FIRST_STEP | way);
    MapScrollDownAndShow((u8)(rd8(work_p) - FIRST_STEP) | way);
}

/*
 * @routine C0:C037 MapScrollDownAndShow
 * WHAT IT DOES: Scrolls the map up or down by one step and shows it.
 * HOW: The step goes to $86; new rows are fetched, the objects are drawn and the
 * sprites left over are hidden.
 * WAITS: for the vertical blank.
 * Entry: a the dots, bit 7 for upwards. Exit: nothing.
 */
void MapScrollDownAndShow(u8 a)
{
    wr8(scroll_step_y, a);
    wr8(scroll_step_x, 0);
    (void)MapScrollFirstLeadsDoor(a);
    (void)MapScrollFindEdges();
    SpriteBeginFrame();
    (void)ObjectDrawAll();
    SpriteHideLeftOver();
    SpriteBeginFrame();
    show_frame();
}

/*
 * @routine C0:C059 MapScrollAtOpening
 * WHAT IT DOES: Behind the game's logo, moves the picture 1024 dots to the left, on
 * to the next part of the opening scene.
 * HOW: Only for the door number $80FF. The heroes are put 1024 dots further left
 * and the map follows in 128 steps of 8 dots, with the heroes kept hidden.
 * WAITS: for the vertical blank, 128 times.
 * Entry: nothing. Exit: nothing.
 */
void MapScrollAtOpening(void)
{
    enum { STEPS = 0x80, STEP_LEFT = 0x88, HIDDEN = 8 };

    if (rd8(door_number + 1) != 0x80) {
        return;
    }
    if (rd8(door_number) != 0xFF) {
        return;
    }
    PartyShiftLeft();
    wr8(work_p, STEPS);
    do {
        wr8(scroll_step_x, STEP_LEFT);
        wr8(scroll_step_y, 0);
        (void)MapScrollFirstLeadsDoor(STEP_LEFT);
        (void)MapScrollFindEdges();
        SpriteBeginFrame();
        (void)ObjectDrawAll();
        SpriteHideLeftOver();
        wr8(object_hidden, HIDDEN);
        wr8(girl_hidden, HIDDEN);
        wr8(sprite_child_hidden, HIDDEN);
        show_frame();
    } while (dec8(work_p) != 0);
}
