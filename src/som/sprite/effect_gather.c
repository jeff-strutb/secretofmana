/* Spell effects: the five lights that close in on a target, effect number 3, spell $25.
 *
 * The record of the lights at one target, $58 bytes: five pieces of 16 bytes, then
 *     +$50 the target's line   +$52 its place across   +$54 how many flights are left
 *     +$56 number of the target, counted down
 * A piece:
 *     +0 its sprite   +2 line, a fraction and a word   +5 place across, the same
 *     +8 pace of the line, 24 bits   +11 pace across, 24 bits
 *     +14 frame of the flight; below 0 it waits
 */
#include "som.h"

/* What the record of a running effect holds, for each target and for the pictures as a whole:
   the part's own record, the routine that moves it and the one that ends it. */
enum { TARGET_SIZE = 8, GATHER_STEP = 0x2805, GATHER_END = 0x280A };
enum { PICTURES_STEP = 0x3711, PICTURES_END = 0x345A };

enum { PIECES = 5, PIECE_SIZE = 16, GATHER_SIZE = 0x58, TARGET_PLACE = 0x50 };
enum { FLIGHTS = 50, FLIGHT_FRAMES = 20, FLIGHT_STEPS = 210, PIECE_IDLE = 0x8000 };

/* The way from a place to the target's, cut into the steps of a flight: a 24-bit pace with a
   fraction. */
static void set_pace(u16 target, u32 place, u32 pace, u32 pace_sign)
{
    u16 from = rd16(place);
    bool back = (s16)target < (s16)from;
    u16 way = (u16)(back ? from - target : target - from);
    u16 step;

    wr16(WRDIVL, W(LO(way), HI(way)));          /* 256 times the way */
    wr8(WRDIVB, FLIGHT_STEPS);
    step = rd16(RDDIVL);
    wr16(pace, back ? (u16)-step : step);
    wr8(pace_sign, back ? 0xFF : 0);
}

/* Goes a number of steps in one direction; hands back the place reached. */
static u16 go(u16 steps, u32 fraction, u32 place, u32 pace, u32 pace_high)
{
    u16 reached;

    do {
        bool carry = false;
        u8 part = rd8(fraction);

        part = add8(part, rd8(pace), &carry);
        wr8(fraction, part);
        reached = rd16(place);
        reached = add16(reached, rd16(pace_high), &carry);
        wr16(place, reached);
        steps--;
    } while (steps != 0);
    return reached;
}

/*
 * @routine D3:EA00 EffectGatherOpenFar
 * WHAT IT DOES: Far door to the start of the lights that close in.
 * HOW: A call and a far return.
 * WAITS: as the start does.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectGatherOpenFar(u16 effect)
{
    EffectGatherOpen(effect);
}

/*
 * @routine D3:EA04 EffectGatherOpen
 * WHAT IT DOES: Starts the lights that close in on every target; when the effect is shown the
 * second time, starts the stars in their place.
 * HOW: The first time it loads the pictures, sets the flag that asks for a second showing and
 * makes a record for every target, with the routines that move and end it. Each record is given
 * the number of targets still to come, itself included. The second time it clears the flag
 * after the stars are set. With 0 targets the loop would run 256 times.
 * WAITS: until the pictures are loaded, over some vertical blanks.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectGatherOpen(u16 effect)
{
    enum { PICTURES = 0xF81E };
    u16 pictures, target, lights;
    u8 targets;

    if (rd16(effect_once_more + effect) != 0) {
        EffectStarOpenFar(effect);
        wr16(effect_once_more + effect, 0);
        return;
    }
    pictures = EffectDoorPicturesOpen(PICTURES, effect);
    wr16(effect_pictures + effect, pictures);
    wr16(effect_once_more + effect, 1);
    wr16(effect_frames_most + effect, 0);
    wr16(effect_pictures_step + effect, PICTURES_STEP);
    wr16(effect_pictures_end + effect, PICTURES_END);
    targets = rd8(effect_target_count + effect);
    target = effect;
    do {
        lights = EffectGatherMake(rd8(record_head + target), pictures);
        wr8(lights_targets_left + lights, targets);
        wr16(record_head + 2 + target, lights);
        wr16(record_head + 4 + target, GATHER_STEP);
        wr16(record_head + 6 + target, GATHER_END);
        target = (u16)(target + TARGET_SIZE);
        targets--;
    } while (targets != 0);
}

/*
 * @routine D3:EA93 EffectGatherLaunch
 * WHAT IT DOES: Sends one light on a new flight to the target, from a random side.
 * HOW: The start is one of 16 points on a circle of $60 dots round the target. In the frame n
 * of its flight, counted from 1, a light goes n steps, so 20 frames are 210 steps: the way is
 * divided by 210, with a fraction of 8 bits. With no flights left the light is set to wait for
 * good.
 * WAITS: no.
 * Entry: the record of the lights, the piece in it. Exit: nothing.
 */
void EffectGatherLaunch(u16 lights, u16 piece)
{
    enum { DISTANCE = 0x60, POINTS = 0xF0 };
    u16 left = rd16(lights_flights_left + lights);
    u16 line, across, away;
    u8 angle;

    if (left == 0) {
        wr16(record_head + 14 + piece, PIECE_IDLE);
        return;
    }
    wr16(lights_flights_left + lights, (u16)(left - 1));
    across = rd16(lights_target_across + lights);
    line = rd16(lights_target_line + lights);
    wr16(record_head + 14 + piece, 0);
    angle = LO(EffectDoorRandomBelow(0)) & POINTS;
    away = EffectDoorLongSine(angle, DISTANCE);
    wr16(record_head + 3 + piece, (u16)(away + line));
    away = EffectDoorLongCosine(angle, DISTANCE);
    wr16(record_head + 6 + piece, (u16)(away + across));
    set_pace(rd16(lights_target_line + lights), record_head + 3 + piece, record_head + 8 + piece, record_head + 10 + piece);
    set_pace(rd16(lights_target_across + lights), record_head + 6 + piece, record_head + 11 + piece, record_head + 13 + piece);
}

/*
 * @routine D3:EB83 EffectGatherMake
 * WHAT IT DOES: Makes the record of the five lights at one target.
 * HOW: Takes $58 cleared bytes, writes the target's place into them, takes five sprites and
 * sends each on its first flight, with a random wait of up to 127 frames before it. The number
 * of the pictures' palette is worked out and never used: the sprites keep the one their records
 * have.
 * WAITS: no.
 * Entry: the target's number in the low byte; the record of the pictures. Exit: the lights'
 * record.
 */
u16 EffectGatherMake(u16 who, u16 pictures)
{
    enum { LAYER = 0x0F, LONGEST_WAIT = 0x80 };
    u16 lights, piece;

    (void)rd8(effect_colours_place + pictures);             /* the palette, not used */
    lights = EffectDoorMemoryTake(0, GATHER_SIZE);
    wr16(lights_flights_left + lights, FLIGHTS);
    (void)EffectDoorActorPlace(LO(who), (u16)(lights + TARGET_PLACE));
    piece = lights;
    for (u16 left = PIECES; left != 0; left--) {
        wr16(record_head + piece, EffectDoorSpriteTake(LAYER, piece));
        EffectGatherLaunch(lights, piece);
        wr16(record_head + 14 + piece, (u16)-EffectDoorRandomBelow(LONGEST_WAIT));
        piece = (u16)(piece + PIECE_SIZE);
    }
    return lights;
}

/*
 * @routine D3:EBFF EffectGatherCloseFar
 * WHAT IT DOES: Far door to the end of the lights at one target.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the lights' record. Exit: nothing.
 */
void EffectGatherCloseFar(u16 lights)
{
    EffectGatherClose(lights);
}

/*
 * @routine D3:EC03 EffectGatherClose
 * WHAT IT DOES: Gives back the sprites and the memory of the lights at one target.
 * HOW: The five sprites, then the record.
 * WAITS: no.
 * Entry: the lights' record. Exit: nothing.
 */
void EffectGatherClose(u16 lights)
{
    u16 piece = lights;

    for (u16 left = PIECES; left != 0; left--) {
        EffectDoorSpriteGive(rd16(record_head + piece));
        piece = (u16)(piece + PIECE_SIZE);
    }
    EffectDoorMemoryGive(lights);
}

/*
 * @routine D3:EC44 EffectGatherMovePiece
 * WHAT IT DOES: Moves one light on by a frame and draws it.
 * HOW: A light that waits is hidden and its wait counted up to 0. One in flight goes one step
 * more than in the frame before, so it falls faster and faster into the target. Its picture is
 * one of five, chosen by the square of the frame divided by 37. After 20 frames it is sent out
 * again.
 * WAITS: no.
 * Entry: the record of the lights, the piece in it. Exit: $FF if the light was in flight, 0 if
 * it waited.
 */
u8 EffectGatherMovePiece(u16 lights, u16 piece)
{
    enum { TABLES = 0xF800, LIGHT_SHAPES = 0xF82E, FRAMES_A_SHAPE = 37, SHAPE_MASK = 0xFFFE };
    u16 frame = rd16(record_head + 14 + piece);
    u16 line, across, square, shape;
    u8 again;

    if ((frame & 0x8000) != 0) {
        wr16(record_head + 14 + piece, (u16)(frame + 1));
        EffectDoorSpriteHide(rd16(record_head + piece));
        return 0;
    }
    line = go((u16)(frame + 1), record_head + 2 + piece, record_head + 3 + piece, record_head + 8 + piece, record_head + 9 + piece);
    frame = rd16(record_head + 14 + piece);
    across = go((u16)(frame + 1), record_head + 5 + piece, record_head + 6 + piece, record_head + 11 + piece, record_head + 12 + piece);

    frame = rd16(record_head + 14 + piece);
    again = rd8(record_head + 14 + piece);
    wr16(WRMPYA, W(LO(frame), again));
    square = rd16(RDMPYL);
    wr16(WRDIVL, square);
    wr8(WRDIVB, FRAMES_A_SHAPE);
    shape = rd16(RDDIVL) & SHAPE_MASK;
    (void)EffectDoorPieceDraw((u16)(shape + LIGHT_SHAPES - TABLES), piece, across, line);

    if (inc16(record_head + 14 + piece) >= FLIGHT_FRAMES) {
        EffectGatherLaunch(lights, piece);
    }
    return 0xFF;
}

/*
 * @routine D3:ED09 EffectGatherStepFar
 * WHAT IT DOES: Far door to the step of the lights at one target.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the lights' record. Exit: as the step's.
 */
u16 EffectGatherStepFar(u16 lights)
{
    return EffectGatherStep(lights);
}

/*
 * @routine D3:ED0D EffectGatherStep
 * WHAT IT DOES: Moves the five lights at one target on by a frame.
 * HOW: One piece after the other. It is over when all of them wait and no flight is left.
 * WAITS: no.
 * Entry: the lights' record. Exit: the low byte is $FF while there is more to come, 0 at the
 * end; the high byte is left over from the address behind the last piece.
 */
u16 EffectGatherStep(u16 lights)
{
    u16 piece = lights;
    u8 in_flight = 0;
    u8 more;

    for (u8 left = PIECES; left != 0; left--) {
        if (EffectGatherMovePiece(lights, piece) != 0) {
            in_flight++;
        }
        piece = (u16)(piece + PIECE_SIZE);
    }
    more = rd8(lights_flights_left + lights) | in_flight;
    return W(HI(piece), more != 0 ? 0xFF : 0);
}
