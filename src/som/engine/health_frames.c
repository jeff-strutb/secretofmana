/* The frames of the status line at the foot of the screen, one for each hero in play. */
#include "som.h"

enum { RECORD = 0x200, HEROES = 3 };

/*
 * @routine C1:E0D7 ScreenHealthRebuildFar
 * WHAT IT DOES: Door for other banks to building the status line while the screen is off.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: nothing. Exit: a from the last call.
 */
u8 ScreenHealthRebuildFar(void)
{
    return ScreenHealthRebuild();
}

/*
 * @routine C1:E0DB ScreenHealthRebuildShown
 * WHAT IT DOES: Builds the status line anew while the screen is shown.
 * HOW: The gauges are reset. In one vertical blank the line is emptied and the frames are drawn, in the
 * next one come the hit points and the icons.
 * WAITS: for two vertical blanks.
 * Entry: nothing. Exit: nothing.
 */
void ScreenHealthRebuildShown(void)
{
    ScreenHealthResetGauges();
    (void)ScreenAwaitBlank();
    ScreenHealthClearLine();
    ScreenHealthDrawFrames();
    bool v = ScreenAwaitBlank();
    (void)ScreenHealthWrite(0, 0, v);
    (void)ScreenIconsSend();
}

/*
 * @routine C1:E0F9 ScreenAwaitBlank
 * WHAT IT DOES: Waits for the next vertical blank.
 * HOW: Sets bit 1 of $EC and waits until the interrupt has cleared it.
 * WAITS: for the vertical blank.
 * Entry: nothing. Exit: v bit 6 of $EC, as the last look at it leaves it.
 */
bool ScreenAwaitBlank(void)
{
    enum { WANTED = 2 };

    wr8(blank_wanted, WANTED);
    u8 state;
    do {
        state = rd8(blank_wanted);
    } while (state & WANTED);
    return (state & 0x40) != 0;
}

/*
 * @routine C1:E104 ScreenHealthRebuild
 * WHAT IT DOES: Builds the status line anew while the screen is off.
 * HOW: Resets the gauges, empties the line, draws the frames, the hit points and the icons, one straight
 * after the other.
 * WAITS: no.
 * Entry: nothing. Exit: a from the last call.
 */
u8 ScreenHealthRebuild(void)
{
    ScreenHealthResetGauges();
    ScreenHealthClearLine();
    ScreenHealthDrawFrames();
    (void)ScreenHealthWrite(0, 0, false);
    return ScreenIconsSend();
}

/*
 * @routine C1:E113 ScreenHealthDrawFrames
 * WHAT IT DOES: Draws the frames of the status line for the heroes in play, in the middle of the line.
 * HOW: Before the game has begun ($CF00 is 0) there is none. A frame is ten columns wide, so the first one
 * starts five columns more to the left for each hero more. Where a hero's hit points go is kept in $0A55
 * and on, 16 bytes a hero, before any frame is drawn.
 * WAITS: no; it writes to video memory, so the screen is off or in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void ScreenHealthDrawFrames(void)
{
    enum { FRAME_COLUMNS = 10, POINTS = 0x4D, FRAME = 0x5B2B, FIRST_COLOURS = 0x24 };

    if (rd8(event_flags) == 0) {
        return;
    }
    u8 shown[HEROES];
    u8 count = 0;
    for (u8 hero = 0; hero < HEROES; hero++) {
        u8 state = rd8(object_state + hero * RECORD);
        if (state != 0 && !(state & 0x80)) {
            shown[count++] = hero;
        }
    }
    if (count == 0) {
        return;
    }
    u16 left = (u16)((count - 1) * (FRAME_COLUMNS / 2));
    for (u8 i = 0; i < count; i++) {
        wr8(status_line_place + shown[i] * 16u, (u8)(POINTS - left + i * FRAME_COLUMNS));
    }
    for (u8 i = 0; i < count; i++) {
        u8 hero = shown[i];
        u8 player = rd8(object_player + hero * RECORD);
        ScreenHealthDrawFrame(player, (u16)(FRAME - left + i * FRAME_COLUMNS), (u8)(FIRST_COLOURS + hero * 4));
    }
}

/*
 * @routine C1:E228 ScreenHealthDrawFrame
 * WHAT IT DOES: Draws the frame of one hero in the status line, with the number of the player who leads him.
 * HOW: Three lines of ten tiles from D2:7E30. The second tile of the upper line is the mark: $16 without a
 * player, else $21 to $23. Then five tiles of the middle line, the hit points, get the hero's colours; the
 * colours are the same for all while bit 6 or 7 of $B8 is set.
 * WAITS: no; it writes to video memory, so the screen is off or in the vertical blank.
 * Entry: a the player's bit, x the frame's address in video memory, y the high byte of the tiles for the
 * hit points. Exit: nothing.
 */
void ScreenHealthDrawFrame(u8 player, u16 place, u8 colours)
{
    enum {
        WORD_STEP = 0x80, COLUMNS = 10, LINE = 32,
        MARK_NOBODY = 0x16, MARK_1 = 0x21, MARK_2 = 0x22, MARK_3 = 0x23, PLAIN_COLOURS = 0x24
    };

    wr16(scratch_a, place);
    wr16(VMADDL, place);
    wr8(VMAIN, WORD_STEP);
    u16 tile = 0;
    for (u16 line = 0; line < 3; line++) {
        if (line != 0) {
            wr16(VMADDL, (u16)(rd16(scratch_a) + line * LINE));
        }
        for (int i = 0; i < COLUMNS; i++) {
            wr16(VMDATAL, rd16(status_frame_tiles + tile));
            tile += 2;
        }
    }

    wr16(VMADDL, (u16)(rd16(scratch_a) + 1));
    u8 mark = MARK_3;
    if (player == 0) {
        mark = MARK_NOBODY;
    } else if (player & 1) {
        mark = MARK_1;
    } else if (player & 2) {
        mark = MARK_2;
    }
    wr8(VMDATAL, mark);

    wr16(VMADDL, (u16)(rd16(scratch_a) + LINE + 4));
    if (rd8(map_header_marks) & 0xC0) {
        colours = PLAIN_COLOURS;
    }
    for (int i = 0; i < 5; i++) {
        wr8(VMDATAH, colours);
    }
}
