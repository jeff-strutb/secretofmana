/* Entering a map: how its two layers follow each other and drift by themselves. */
#include "som.h"

/*
 * Four records of 16 bytes at $0A80: the first layer across and down, the second layer
 * across and down.
 *   +$0  how it follows the other layer, 0 not at all
 *   +$2  its own movement: 0 none, 1 or 3 it sways, 2 it is steady
 *   +$5  steady: bit 7 backwards
 *   +$6  steady: dots a frame, parts first; swaying: parts of a dot gathered
 *   +$A  swaying: where in the wave it is
 *   +$C  swaying: how far
 *   +$E  swaying: how fast the wave runs
 */
enum { RECORDS_SIZE = 0x40, RECORD_SIZE = 0x10, SECOND_LAYER = 0x20 };
enum { MOVES_ALONE = 1, MOVES_STEADY = 2, MOVES_SWAYING = 3 };

/*
 * @routine C2:A6C5 MapDriftSetUpFar
 * WHAT IT DOES: Sets up how the layers of a map move, for callers in another bank.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the number of the movement in $80. Exit: nothing.
 */
void MapDriftSetUpFar(void)
{
    MapDriftSetUp();
}

/* Movement of one layer by itself: together by a wave, or across and down each by a number. */
static void set_layer_drift(u8 entry, u8 record, u8 wave, u32 numbers)
{
    if (wave != 0) {
        MapDriftByWave(entry, record);
        return;
    }
    MapDriftByNumber(rd8(numbers + entry) & 0x0F, record);
    MapDriftByNumber(rd8(numbers + entry) >> 4, (u8)(record + RECORD_SIZE));
}

/*
 * @routine C2:A6C9 MapDriftSetUp
 * WHAT IT DOES: Sets up how the layers of a map follow each other and drift.
 * HOW: Four bytes for each number of a movement. The first has two bits for each layer
 * and direction, how it follows the other layer. The second and third are the movements
 * of the first and the second layer by themselves, a digit across and one down. If the
 * layer's digit of the fourth is not 0, the layer sways instead. A layer the map does not
 * have gets nothing.
 * WAITS: no.
 * Entry: the number in $80, the widths of the layers in $9C and $A0. Exit: nothing; $80
 * then holds the first byte.
 */
void MapDriftSetUp(void)
{
    for (u8 i = 0; i < RECORDS_SIZE; i++) {
        wr8(layer_follow_way + i, 0);
    }

    u8 entry = (u8)(rd8(layer_movement) << 2);
    u8 follow = rd8(layer_movements + entry);
    if (rd8(layer_1_tiles_x) == 0) {
        follow &= 0xF0;
    }
    if (rd8(layer_2_tiles_x) == 0) {
        follow &= 0x0F;
    }
    wr8(layer_movement, follow);
    wr8(layer_follow_way, follow & 3);
    wr8(layer_1_follow_way_y, (rd8(layer_movement) >> 2) & 3);
    wr8(layer_2_follow_way_x, (rd8(layer_movement) >> 4) & 3);
    wr8(layer_2_follow_way_y, rd8(layer_movement) >> 6);

    if (rd8(layer_1_tiles_x) != 0) {
        set_layer_drift(entry, 0, rd8(layer_movements + 3 + entry) & 0x0F, layer_movements + 1);
    }
    if (rd8(layer_2_tiles_x) != 0) {
        set_layer_drift(entry, SECOND_LAYER, rd8(layer_movements + 3 + entry) >> 4, layer_movements + 2);
    }
}

/*
 * @routine C2:A765 MapDriftByNumber
 * WHAT IT DOES: Gives one direction of a layer its movement by a number from 0 to 15.
 * HOW: 0 is none. 8 is a slow wave, taken from the frame counter so that it is another one
 * each time. The rest is steady, from 9 on backwards: 1 a third of a dot a frame, 2 half
 * a dot, 3 to 6 one to four dots, 7 eight. For 2 the original also stores $80 as the
 * whole dots.
 * WAITS: no.
 * Entry: the number, the record's offset. Exit: nothing.
 */
void MapDriftByNumber(u8 a, u8 y)
{
    enum { WAVE_BY_CHANCE = 8, BACKWARD = 0x80, THIRD_OF_DOT = 0x55, HALF_DOT = 0x80 };
    u8 number = a & 0x0F;

    if (number == 0) {
        return;
    }
    if (number == WAVE_BY_CHANCE) {
        wr8(layer_own_motion + y, MOVES_ALONE);
        u16 frame = rd16(frame_counter);
        inc16(frame_counter);
        MapDriftSetWave(frame & 0x13FF, y);
        return;
    }
    if (number > WAVE_BY_CHANCE) {
        wr8(layer_drift_back + y, BACKWARD);
    }
    wr8(layer_own_motion + y, MOVES_STEADY);
    number &= 7;
    if (number == 1) {
        wr8(layer_drift_speed + y, THIRD_OF_DOT);
        return;
    }
    u8 dots = (u8)(number - 2);
    if (dots == 0) {
        dots = HALF_DOT;
        wr8(layer_drift_speed + y, dots);
    }
    if (dots == 5) {
        dots = 8;
    }
    wr8(layer_drift_speed + 1 + y, dots);
}

/*
 * @routine C2:A7AD MapDriftByWave
 * WHAT IT DOES: Lets a layer sway across and down.
 * HOW: Two words tell the waves. An original bug: they are read by the number of the
 * whole movement, not by that of the wave, so they are its own four bytes. And the two
 * marks go one record too far, to the second direction and the one after it.
 * WAITS: no.
 * Entry: the offset of the movement's four bytes, the record's offset. Exit: nothing.
 */
void MapDriftByWave(u8 x, u8 y)
{
    MapDriftSetWave(rd16(layer_movements_mirror + x), y);
    y = (u8)(y + RECORD_SIZE);
    MapDriftSetWave(rd16(layer_movements_mirror + 2 + x), y);
    wr8(layer_own_motion + y, MOVES_SWAYING);
    wr8(next_layer_own_motion + y, MOVES_SWAYING);
}

/*
 * @routine C2:A7D5 MapDriftSetWave
 * WHAT IT DOES: Sets one direction of a layer to a wave.
 * HOW: Bits 0 to 4 are where the wave starts, in steps of 32 of its 1024; bits 5 to 7 how
 * far it goes, 1 to 8; the high byte how fast it runs, 1 to 256.
 * WAITS: no.
 * Entry: the wave, the record's offset. Exit: nothing.
 */
void MapDriftSetWave(u16 a, u8 y)
{
    wr16(layer_wave_place + y, (u16)((a & 0x1F) << 5));
    wr8(layer_wave_size + y, (u8)((LO(a) >> 5) + 1));
    wr16(layer_wave_speed + y, (u16)(HI(a) + 1));
    wr16(layer_drift_speed + y, 0);
}
