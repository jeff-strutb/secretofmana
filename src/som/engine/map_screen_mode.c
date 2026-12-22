/* The screen mode of a map, and the heroes' shift in the opening scene. */
#include "som.h"

/*
 * @routine C1:FD37 PartyShiftLeft
 * WHAT IT DOES: Puts all three heroes 1024 dots further left, for the opening scene.
 * HOW: The first hero's place is lowered and given to the other two as well.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void PartyShiftLeft(void)
{
    enum { SHIFT = 0x0400 };

    u16 across = (u16)(rd16(object_x) - SHIFT);
    wr16(object_x, across);
    wr16(girl_x, across);
    wr16(sprite_child_x, across);
}

/*
 * @routine C1:FD4E MapSetScreenModeFar
 * WHAT IT DOES: Door for other banks to the setting of the map's screen mode.
 * HOW: A near call and a far return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapSetScreenModeFar(void)
{
    MapSetScreenMode();
}

/*
 * @routine C1:FD52 MapSetScreenMode
 * WHAT IT DOES: Sets the screen mode, and where the layers' maps and tiles lie in video memory.
 * HOW: Mode 1 with the third layer in front. The two layers of the map lie at $5000 and $3800, the third
 * at $5800, or at $5C00 while bit 0 of $E8 is set, for the logo. A map whose byte at $B8 has all of its
 * top five bits set is shown in mode 7, with the matrix at rest. There interrupts are also allowed,
 * which no other path does.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapSetScreenMode(void)
{
    enum { MODE_1 = 0x09, MODE_7 = 0x07, FLAT_MAP = 0xF8, LOGO = 0x01 };

    wr8(map_screen_mode, MODE_1);
    wr8(BGMODE, MODE_1);
    wr8(BG1SC, 0x51);
    wr8(BG2SC, 0x39);
    wr8(BG3SC, rd8(map_arrival_kind) & LOGO ? 0x5C : 0x58);
    wr8(BG4SC, 0);
    wr8(scratch_c, 0);
    wr8(BG12NBA, rd8(scratch_c));
    wr8(BG34NBA, 0x04);
    if ((rd8(map_header_marks) & FLAT_MAP) != FLAT_MAP) {
        return;
    }
    wr8(map_screen_mode, MODE_7);
    wr8(BGMODE, MODE_7);
    /* Each is written twice, low byte first: 1.0, 0, 0, 1.0. */
    wr8(M7A, 0);
    wr8(M7A, 1);
    wr8(M7B, 0);
    wr8(M7B, 0);
    wr8(M7C, 0);
    wr8(M7C, 0);
    wr8(M7D, 0);
    wr8(M7D, 1);
}
