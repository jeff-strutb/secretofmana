/* The flight: the big thing that hovers in the sky once bit 6 of $E3 is set. Its place in the world, its
 * picture, how it looks from where the flight is, and flying into it. */
#include "som.h"

enum { WORLD = 0x1000, WORLD_MASK = 0x0FFF };   /* the world is 4096 dots round */
enum { HOVERS = 0x40 };                         /* in $E3: the thing is in the sky */
enum { HEIGHT = 0xD0 };                         /* how high it hovers */
enum { INSIDE = 10 };                           /* the square of the world it leads to */

/*
 * @routine C2:B091 FlightHoverPushAway
 * WHAT IT DOES: Sees to it that the hovering thing is not too near when the flight begins again.
 * HOW: Only the distance across counts. If it is less than 128 dots the thing is set 128 dots away from the
 * flight, on the side where it is.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightHoverPushAway(void)
{
    enum { NEAREST = 0x80 };
    u16 here = rd16(world_x) & WORLD_MASK;
    u16 away = (u16)(here - rd16(flight_hover_x));
    u16 there;

    if (away & 0x8000) {
        if (away >= 0xF801) {
            if (away < (u16)-NEAREST) {
                return;
            }
        } else if ((u16)(away + WORLD) >= NEAREST) {
            return;
        }
        there = (u16)(rd16(world_x) + NEAREST);
    } else {
        if (away >= WORLD / 2) {
            away = (u16)~(away - WORLD);
        }
        if (away >= NEAREST) {
            return;
        }
        there = (u16)(rd16(world_x) - NEAREST);
    }
    wr16(flight_hover_x, there & WORLD_MASK);
}

/*
 * @routine C2:B0D7 FlightHoverPlace
 * WHAT IT DOES: Gives the hovering thing a new place in the world, some way from the flight.
 * HOW: The word at $0126 goes on by $37 each time and its low byte makes the distance: 0 to 127 dots
 * forward or 1 to 128 back across, 256 to 383 dots back down. The carry of each sum goes on into the next
 * one, which moves the place by a dot now and then.
 * WAITS: no.
 * Entry: the carry flag. Exit: nothing.
 */
void FlightHoverPlace(bool c)
{
    u16 mix = add16(rd16(flight_hover_mix), 0x37, &c);
    wr16(flight_hover_mix, mix);
    mix &= 0x00FF;
    c = mix >= 0x80;
    if (c) {
        mix ^= 0xFF7F;
    }
    wr16(flight_hover_x, add16(mix, rd16(world_x), &c) & WORLD_MASK);

    u16 back = (u16)~((rd16(flight_hover_mix) & 0x7F) | 0x0100);
    wr16(flight_hover_y, add16(back, rd16(world_y), &c) & WORLD_MASK);
}

/* The hovering thing is not steady: every now and then it drifts for up to 63 frames. */
static void drift(void)
{
    enum { STEP = 6 };

    if (rd8(frame_counter) == 0) {
        if (!(rd8(frame_counter + 1) & 1) && rd8(flight_creature_lift) == 0) {
            u8 way = (u8)(rd8(flight_hover_drift_way) + 0x4B);
            wr8(flight_hover_drift_way, way);
            wr8(second_wrap_or_hover_drift, way & 0x3F);
        }
    }
    if (rd8(second_wrap_or_hover_drift) == 0) {
        return;
    }
    dec8(second_wrap_or_hover_drift);
    u16 across = rd16(flight_hover_x);
    if (rd16(second_wrap_or_hover_drift) & 0x4000) {
        across = (u16)(across + STEP);
    } else {
        across = (u16)(across - STEP);
    }
    wr16(flight_hover_x, across & WORLD_MASK);
    u16 down = rd16(flight_hover_y);
    if (rd16(second_wrap_or_hover_drift) & 0x8000) {
        down = (u16)(down - STEP);
    } else {
        down = (u16)(down + STEP);
    }
    wr16(flight_hover_y, down & WORLD_MASK);
}

/* Less than 64 dots away along one axis; the original takes the size of -64 for 63. */
static bool near_along(u16 distance)
{
    return (distance & 0x8000 ? (u16)~distance : distance) < 0x40;
}

/* The flight is right at the hovering thing and high enough. */
static bool at_hover(void)
{
    return near_along(rd16(scratch_m)) && near_along(rd16(scratch_o)) && rd8(flight_height) >= 0xB8;
}

/*
 * @routine C2:B10A FlightHoverUpdate
 * WHAT IT DOES: Moves and draws the hovering thing, and lets the flight enter it.
 * HOW: Out of sight, the count at $CF runs back and $BE and $BF are cleared. In sight, the distance picks
 * one of eight pictures. While the flight is at it, $CF counts up; from $5B on $BF counts instead, and
 * when that has gone round, the game goes on in the square of the world the thing leads to. As long as
 * $BF is not zero a second picture is drawn above the first, that moves away as $BF grows; from
 * $80 on the screen goes dark too. Select counts as pressed at once if bit 7 of $F2 is set.
 * WAITS: as the main loop of the map does, when the thing is entered.
 * Entry: where in the table of sprites to go on. Exit: the same, behind the sprites added.
 */
u16 FlightHoverUpdate(u16 sprite)
{
    if (rd8(second_x_tile_or_flight_show) != 0 || !(rd8(flight_kind) & HOVERS)) {
        return sprite;
    }
    drift();

    wr8(scratch_k + 1, HEIGHT);
    wr16(scratch_m, rd16(flight_hover_x));
    wr16(scratch_o, rd16(flight_hover_y));
    struct r_a8_c seen = FlightHoverProject();
    if (seen.c) {
        wr8(hero_change_turn, 0);
        wr8(arrival_plane_or_entering, 0);
        if (rd8(flight_creature_lift) != 0) {
            dec8(flight_creature_lift);
        }
        return sprite;
    }

    u16 picture = rd16(flight_hover_pictures + (seen.a & 7u) * 2u);
    if (at_hover()) {
        if ((u8)(rd8(flight_creature_lift) + 1) >= 0x5C) {
            if (inc8(arrival_plane_or_entering) == 0) {
                wr8(map_arrival_kind, 1);
                set8(flight_view, 0x80);
                stack_switch(0x01FF);
                FlightEnterSquare(INSIDE);
                return sprite;
            }
        } else {
            inc8(flight_creature_lift);
        }
    } else if (rd8(flight_creature_lift) != 0) {
        dec8(flight_creature_lift);
    }

    set8(hero_change_turn, 0x80);
    if (rd8(flight_view) & 0x80) {
        set8(pads_pressed, 0x10);
    }

    u8 pieces = rd8(hover_pictures_bank + picture);
    wr8(scratch_c, pieces);
    wr8(scratch_e, pieces);
    wr8(scratch_d, 0);
    sprite = FlightHoverPieces((u16)(picture + 1), sprite);

    u8 entering = rd8(arrival_plane_or_entering);
    if (entering == 0) {
        return sprite;
    }
    if (entering & 0x80) {
        wr8(screen_brightness, (entering >> 3 & 0x0F) ^ 0x0F);
        entering = 0x7F;
    }
    bool c = false;
    wr8(WRMPYA, (u8)(entering << 1));
    wr8(WRMPYB, add8(rd8(scratch_i + 1), 0x20, &c));
    wr8(scratch_i + 1, add8(rd8(RDMPYH), 0xE4, &c));
    u16 blink = rd16(frame_counter) >> 1 & 6;
    picture = rd16(flight_hover_blinks + blink);
    wr16(scratch_c, 2);
    return FlightHoverPieces(picture, sprite);
}

/* A place on the screen plus a signed shift; false if that is off the screen. */
static bool shifted(u8 *place, u8 shift)
{
    u16 sum = (u16)(*place + shift);
    *place = (u8)sum;
    return shift & 0x80 ? sum > 0xFF : sum <= 0xFF;
}

/*
 * @routine C2:B247 FlightHoverPieces
 * WHAT IT DOES: Puts the pieces of a picture into the table of sprites.
 * HOW: Four bytes a piece: a signed shift down and one across, then the tile with its attributes. The middle
 * is at $08 across and $09 down. Pieces that would leave the screen are left out. After a piece that is
 * drawn the count is taken down as a word, $02 and $03, after one left out as a byte: $03 must be 0, or the
 * loop goes on past the last piece.
 * WAITS: no.
 * Entry: the address of the first piece in bank C2, the place in the table of sprites, the number of pieces
 * in $02 with 0 in $03. Exit: the place behind the last sprite.
 */
u16 FlightHoverPieces(u16 piece, u16 sprite)
{
    bool more;

    do {
        bool drawn = false;
        u8 shift = rd8(hover_pictures_bank + piece);
        u8 down = rd8(scratch_i + 1);
        if (shifted(&down, shift)) {
            shift = rd8(hover_pictures_bank + 1 + piece);
            u8 across = rd8(scratch_i);
            if (shifted(&across, shift)) {
                wr16(sprite_table + sprite, W(down, across));
                wr16(sprite_table + 2 + sprite, rd16(hover_pictures_bank + 2 + piece));
                sprite = (u16)(sprite + 4);
                drawn = true;
            }
        }
        piece = (u16)(piece + 4);
        more = drawn ? dec16(scratch_c) != 0 : dec8(scratch_c) != 0;
    } while (more);
    return sprite;
}

/* A distance in the world, taken the shorter way round. */
static u16 shorter_way(u16 distance)
{
    if (distance & 0x8000) {
        return distance >= 0xF801 ? distance : (u16)(distance + WORLD);
    }
    return distance >= WORLD / 2 ? (u16)(distance - WORLD) : distance;
}

static struct r_a8_c out_of_sight(u16 last)
{
    struct r_a8_c end = { LO(last), true };
    return end;
}

/*
 * @routine C2:B287 FlightHoverProject
 * WHAT IT DOES: Finds where on the screen a thing in the world appears to the flight, and how far it is.
 * HOW: The distance, taken the shorter way round the world, is turned by the heading at $F6: the table at
 * $C0:FD22 has the sines of a quarter circle, bits 0 and 1 of $F7 tell the quarter. A sine of a whole 1
 * needs no product. In the turned distance $02 is to the side and $04 ahead, negative in front. Only what
 * is 8 to 511 dots ahead and less than 336 to the side can be seen. Then side by depth, and the
 * difference of the heights by depth, give the place on the screen.
 * WAITS: no.
 * Entry: the place in $0C and $0E, the height in $0B. Exit: carry set if it cannot be seen; otherwise the
 * size of the picture, 0 far to 7 near, the place on the screen in $08 and $09, and the distances in $0C
 * and $0E.
 */
struct r_a8_c FlightHoverProject(void)
{
    wr16(scratch_a, rd16(world_x) & WORLD_MASK);
    wr16(scratch_c, rd16(world_y) & WORLD_MASK);
    u16 to = rd16(scratch_m);
    wr16(scratch_m, shorter_way((u16)(to - rd16(scratch_a))));
    to = rd16(scratch_o);
    wr16(scratch_o, shorter_way((u16)(to - rd16(scratch_c))));

    u16 sine = (u16)((rd16(flight_heading) & 0x00FF) << 1);
    u16 cosine = (u16)((sine ^ 0x01FE) + 2);
    if (rd16(flight_heading) & 0x0100) {
        u16 swap = sine;
        sine = cosine;
        cosine = swap;
    }
    wr16(scratch_c, rd16(quarter_sine + sine));
    wr16(scratch_e, rd16(quarter_sine + cosine));
    if (rd8(scratch_d) != 0) {
        wr8(WRMPYA, rd8(scratch_e));
        FlightHoverTimesCosine();
        wr16(scratch_a, rd16(scratch_m));
        wr16(scratch_e, rd16(scratch_o));
    } else if (rd8(scratch_f) != 0) {
        wr8(WRMPYA, rd8(scratch_c));
        FlightHoverTimesSine();
        wr16(scratch_c, rd16(scratch_m));
        wr16(scratch_g, rd16(scratch_o));
    } else {
        wr8(WRMPYA, rd8(scratch_e));
        u16 factor = rd16(scratch_c);
        FlightHoverTimesCosine();
        wr8(WRMPYA, LO(factor));
        FlightHoverTimesSine();
    }

    u16 quarter = rd16(flight_heading + 1) & 3;
    u16 first, second, ahead;
    if (quarter == 1) {
        first = rd16(scratch_c);
        second = rd16(scratch_e);
        wr16(scratch_c, (u16)-(first + second));
        first = rd16(scratch_a);
        second = rd16(scratch_g);
        ahead = (u16)(first - second);
    } else if (quarter == 3) {
        first = rd16(scratch_c);
        second = rd16(scratch_e);
        wr16(scratch_c, (u16)(first + second));
        first = rd16(scratch_g);
        second = rd16(scratch_a);
        ahead = (u16)(first - second);
    } else if (quarter == 2) {
        first = rd16(scratch_e);
        second = rd16(scratch_c);
        wr16(scratch_c, (u16)(first - second));
        first = rd16(scratch_g);
        second = rd16(scratch_a);
        ahead = (u16)-(first + second);
    } else {
        first = rd16(scratch_c);
        second = rd16(scratch_e);
        wr16(scratch_c, (u16)(first - second));
        first = rd16(scratch_g);
        second = rd16(scratch_a);
        ahead = (u16)(first + second);
    }
    wr16(scratch_e, ahead);
    if (!(ahead & 0x8000)) {
        return out_of_sight(ahead);
    }
    u16 depth = (u16)-ahead;
    if (depth >= 0x0200 || depth < 0x0008) {
        return out_of_sight(depth);
    }
    wr16(scratch_i + 1, depth >> 1);

    u16 side = rd16(scratch_c);
    if (side & 0x8000) {
        side = (u16)-side;
    }
    if (side >= 0x0150) {
        return out_of_sight(side);
    }
    side >>= 1;
    wr16(scratch_a, side);
    side = (u16)(rd16(scratch_a) - (side >> 2));
    wr16(WRDIVL, W(LO(side), HI(side)));
    u8 less = (u8)-rd8(scratch_i + 1);
    u8 divisor = (u8)((less >> 3) + rd8(scratch_i + 1) + (less >> 2 & 1));   /* the last bit shifted out */
    wr8(WRDIVB, divisor);
    u16 shift = rd16(RDDIVL);
    if (shift >= 0x80) {
        return out_of_sight(shift);
    }
    u8 across = LO(shift);
    if (rd8(scratch_d) & 0x80) {
        across ^= 0xFF;
    }
    wr8(scratch_i, (u8)(across + 0x80));

    wr8(scratch_k, 0);
    u8 above = rd8(flight_height);
    u8 height = rd8(scratch_k + 1);
    bool lower = above < height;
    above = (u8)(above - height);
    if (lower) {
        above = (u8)-above;
        dec8(scratch_k);
    }
    wr8(WRDIVL, 0);
    wr8(WRDIVH, above >> 3);
    wr8(WRDIVB, rd8(scratch_i + 1));
    shift = rd16(RDDIVL);
    if (shift >= 0x80) {
        return out_of_sight(shift);
    }
    u8 down;
    if (rd8(scratch_k) & 0x80) {
        down = (u8)((LO(shift) ^ 0xFF) + rd8(ground_line_tables));
        if (down & 0x80) {
            return out_of_sight(down);
        }
    } else {
        u16 sum = (u16)(shift + rd8(ground_line_tables));
        down = LO(sum);
        if (sum > 0xFF) {
            return out_of_sight(down);
        }
    }
    if (down < 0x20) {
        return out_of_sight((u8)(down - 0x20));
    }
    u8 half_depth = rd8(scratch_i + 1);
    wr8(scratch_i + 1, (u8)(down - 0x20));
    struct r_a8_c end = { (half_depth >> 5) ^ 7, false };
    return end;
}

/*
 * @routine C2:B435 FlightHoverTimesSine
 * WHAT IT DOES: Multiplies both distances with the first factor of the turn.
 * HOW: The factor is in the hardware already. $0E goes to $04, $0C to $00.
 * WAITS: no.
 * Entry: the factor in WRMPYA, the distances in $0C and $0E. Exit: the products in $04 and $00.
 */
void FlightHoverTimesSine(void)
{
    u16 distance = rd16(scratch_o);
    wr16(scratch_e, FlightHoverTimes(distance, distance >> 15));
    distance = rd16(scratch_m);
    wr16(scratch_a, FlightHoverTimes(distance, distance >> 15));
}

/*
 * @routine C2:B444 FlightHoverTimesCosine
 * WHAT IT DOES: Multiplies both distances with the second factor of the turn.
 * HOW: The factor is in the hardware already. $0C goes to $02, $0E to $06.
 * WAITS: no.
 * Entry: the factor in WRMPYA, the distances in $0C and $0E. Exit: the products in $02 and $06.
 */
void FlightHoverTimesCosine(void)
{
    u16 distance = rd16(scratch_m);
    wr16(scratch_c, FlightHoverTimes(distance, distance >> 15));
    distance = rd16(scratch_o);
    wr16(scratch_g, FlightHoverTimes(distance, distance >> 15));
}

/*
 * @routine C2:B453 FlightHoverTimes
 * WHAT IT DOES: Multiplies a signed distance with a factor in 256ths.
 * HOW: The size is multiplied a byte at a time; of the low byte's product only the high byte counts. The sign
 * is put back at the end.
 * WAITS: no.
 * Entry: the distance, whether it is negative, the factor in WRMPYA. Exit: the product.
 */
u16 FlightHoverTimes(u16 distance, bool negative)
{
    u16 size = negative ? (u16)-distance : distance;
    wr8(WRMPYB, LO(size));
    wr8(scratch_b, 0);
    wr8(scratch_a, rd8(RDMPYH));
    wr8(WRMPYB, HI(size));
    u16 part = rd16(scratch_a);
    u16 product = (u16)(part + rd16(RDMPYL));
    return negative ? (u16)-product : product;
}

/*
 * @routine C2:B75E FlightHoverLoad
 * WHAT IT DOES: Loads the tiles and the colours of the hovering thing.
 * HOW: 16 tiles go by DMA to $7800 of the video memory, 16 colours into the last row of sprite colours in
 * work RAM. During the flights that go by themselves only the ones in circles need them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightHoverLoad(void)
{
    if (rd8(second_x_tile_or_flight_show) != 0 && !(rd8(flight_kind) & 6)) {
        return;
    }
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x7800);
    wr16(DMAP7, 0x1801);
    wr16(A1T7L, 0xB8D6);
    wr8(A1B7, 0xC2);
    wr16(DAS7L, 0x0200);
    wr8(MDMAEN, 0x80);
    for (int i = 30; i >= 0; i -= 2) {
        wr16(sprite_palettes + 226 + (u32)i, rd16(flight_hover_colours + (u32)i));
    }
}
