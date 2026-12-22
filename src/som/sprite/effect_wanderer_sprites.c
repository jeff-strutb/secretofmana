/* The sprites that drift over the screen in a changing wind.
 *
 * Their record, $112 bytes:
 *     +0 24 wanderers of 10 bytes: +0 the sprite, +2 line, a fraction and a word,
 *        +5 place across, the same, +8 which of the three winds carries it
 *     +$F0 three winds of 6 bytes: speed down and speed across, 24 bits each with a fraction
 *     +$102 the last gust: byte 0 down, byte 3 across
 *     +$108 how many wanderers there are   +$10A which is sent out next
 *     +$10C frames until then   +$10E frames from one to the next
 *     +$110 frames until the next gust
 */
#include "som.h"

enum { WANDERERS = 24, WANDERER_SIZE = 10, WANDERERS_SIZE = 0x0112 };
enum { WINDS = 3, WIND_SIZE = 6, WINDS_AT = 0xF0, GUST_AT = 0x0102 };

static u16 size_of(u16 amount)
{
    return (amount & 0x8000) != 0 ? (u16)-amount : amount;
}

/* The screen hardware's signed product of 16 and 8 bits; its low word is read and dropped. */
static void multiply(u16 amount, u8 factor)
{
    wr8(M7A, LO(amount));
    wr8(M7A, HI(amount));
    wr8(M7B, factor);
    wr8(M7B, factor);
}

static u16 part_of(u16 speed, u8 kept)
{
    multiply((u16)(speed << 1), kept);
    (void)rd16(MPYL);
    return rd16(MPYM);
}

/*
 * @routine D3:F4F1 EffectWanderersMake
 * WHAT IT DOES: Makes the record of the wandering sprites.
 * HOW: Takes $112 cleared bytes. Sprites are handed out from the last to the first, so it takes
 * 40 and forgets them, to get the 24 at the front for the wanderers. None is sent out yet, and
 * the first gust is due in a frame.
 * WAITS: no.
 * Entry: A, not used. Exit: the record.
 */
u16 EffectWanderersMake(u16 unused)
{
    enum { LAYER = 0x0F, SPRITES_BEHIND = 40, FIRST_WAIT = 0xFFFF };
    u16 record, given, sprite, wanderer;

    (void)unused;
    record = EffectDoorMemoryTake(0, WANDERERS_SIZE);
    wr16(wanderer_wait + record, FIRST_WAIT);
    wr16(wanderer_gust_wait + record, 1);
    given = record;
    for (u16 left = SPRITES_BEHIND; left != 0; left--) {
        given = EffectDoorSpriteTake(LAYER, given);
    }
    wanderer = record;
    for (u16 left = WANDERERS; left != 0; left--) {
        sprite = EffectDoorSpriteTake(LAYER, given);
        wr16(record_head + sprite, 0);
        wr16(record_head + wanderer, sprite);
        wanderer = (u16)(wanderer + WANDERER_SIZE);
        given = wanderer;
    }
    return record;
}

/*
 * @routine D3:F567 EffectWindPush
 * WHAT IT DOES: Adds a gust to one wind.
 * HOW: Down, 1 dot and the gust's fraction; when the sum runs over, its whole part is set to 0,
 * so a wind that blew up now blows down. Across, up to half a dot to either side.
 * WAITS: no.
 * Entry: the wind, the gust. Exit: nothing.
 */
void EffectWindPush(u16 wind, u16 gust)
{
    u16 push = W(1, rd8(record_head + gust));
    bool carry = false;
    u16 speed;
    u8 side, sign, top;

    speed = add16(rd16(record_head + wind), push, &carry);
    wr16(record_head + wind, speed);
    if (carry) {
        wr8(record_head + 2 + wind, 0);
    }
    side = rd8(record_head + 3 + gust);
    sign = (side & 0x80) != 0 ? 0xFF : 0;
    carry = false;
    speed = add16(rd16(record_head + 3 + wind), W(sign, side), &carry);
    wr16(record_head + 3 + wind, speed);
    top = add8(rd8(record_head + 5 + wind), sign, &carry);
    wr8(record_head + 5 + wind, top);
}

/*
 * @routine D3:F5B8 EffectWindSlow
 * WHAT IT DOES: Slows one wind down, the more the faster it blows.
 * HOW: Its strength is taken as half of the larger speed and a quarter of the smaller. That times
 * the factor, divided by 64, is how many 128ths of both speeds are lost. The multiplier of the
 * screen hardware works these out. Original bug: what is kept is cut to 7 bits, so when the
 * loss comes to 0, nothing is kept in place of everything, and the wind dies down at once.
 * WAITS: no.
 * Entry: the factor in A's low byte, the wind. Exit: nothing.
 */
void EffectWindSlow(u16 factor, u16 wind)
{
    enum { KEEP_MASK = 0x7F };
    u16 across = size_of(rd16(record_head + 3 + wind));
    u16 down = size_of(rd16(record_head + wind));
    u16 larger = down >= across ? down : across;
    u16 smaller = down >= across ? across : down;
    u16 strength = (u16)((smaller >> 1) + larger) >> 1;
    u16 speed;
    u8 kept;

    multiply(strength, LO(factor));
    kept = (u8)-(rd16(MPYL) >> 6) & KEEP_MASK;

    speed = part_of(rd16(record_head + 3 + wind), kept);
    if (speed == 0) {
        wr16(record_head + 4 + wind, 0);
    }
    wr16(record_head + 3 + wind, speed);

    speed = part_of(rd16(record_head + wind), kept);
    if (speed == 0) {
        wr16(record_head + 1 + wind, 0);
    }
    wr16(record_head + wind, speed);
}

/*
 * @routine D3:F683 EffectWandererMove
 * WHAT IT DOES: Moves one wanderer by its wind's speed and draws it.
 * HOW: Two sums of 24 bits; the whole parts go into the sprite's record.
 * WAITS: no.
 * Entry: the wanderer, its wind. Exit: nothing.
 */
void EffectWandererMove(u16 wanderer, u16 wind)
{
    bool carry = false;
    u8 fraction;
    u16 place, sprite;

    fraction = rd8(record_head + 3 + wind);
    fraction = add8(fraction, rd8(record_head + 5 + wanderer), &carry);
    wr8(record_head + 5 + wanderer, fraction);
    place = rd16(record_head + 4 + wind);
    place = add16(place, rd16(record_head + 6 + wanderer), &carry);
    wr16(record_head + 6 + wanderer, place);

    carry = false;
    fraction = rd8(record_head + wind);
    fraction = add8(fraction, rd8(record_head + 2 + wanderer), &carry);
    wr8(record_head + 2 + wanderer, fraction);
    place = rd16(record_head + 1 + wind);
    place = add16(place, rd16(record_head + 3 + wanderer), &carry);
    wr16(record_head + 3 + wanderer, place);

    sprite = rd16(record_head + wanderer);
    wr16(record_head + 2 + sprite, place);
    place = rd16(record_head + 6 + wanderer);
    wr16(record_head + 4 + sprite, place);
    EffectDoorSpriteShow(sprite);
}

/*
 * @routine D3:F6C9 EffectWindsChange
 * WHAT IT DOES: Changes the three winds now and then.
 * HOW: Every 1 to 16 frames a random gust pushes all three alike; then each is slowed by a
 * factor of its own, 5, 4 and 3, so the winds differ in strength.
 * WAITS: no.
 * Entry: the record of the wanderers. Exit: nothing.
 */
void EffectWindsChange(u16 record)
{
    enum { LONGEST_GUST = 0x10, LEAST_FACTOR = 2 };
    u16 wind;

    if (dec8(wanderer_gust_wait + record) != 0) {
        return;
    }
    wr8(wanderer_gust_wait + record, (u8)(EffectDoorRandomBelow(LONGEST_GUST) + 1));
    wr8(wanderer_gust_across + record, LO(EffectDoorRandomBelow(0)));
    wr8(vertical_blank_jump + 2 + record, LO(EffectDoorRandomBelow(0)));
    wind = (u16)(record + WINDS_AT);
    for (u16 left = WINDS; left != 0; left--) {
        EffectWindPush(wind, (u16)(record + GUST_AT));
        wind = (u16)(wind + WIND_SIZE);
    }
    wind = (u16)(record + WINDS_AT);
    for (u16 left = WINDS; left != 0; left--) {
        EffectWindSlow((u16)(left + LEAST_FACTOR), wind);
        wind = (u16)(wind + WIND_SIZE);
    }
}

/*
 * @routine D3:F747 EffectWandererSend
 * WHAT IT DOES: Sends a wanderer out from above the screen.
 * HOW: Line -16 and a random place across. One of four pictures, tiles $144 to $14A; the first
 * three each have their own wind, the fourth takes one by chance.
 * WAITS: no.
 * Entry: the wanderer. Exit: nothing.
 */
void EffectWandererSend(u16 wanderer)
{
    enum { ABOVE = 0xF000, PICTURES = 4, FIRST_TILE = 0x0144 };
    u16 number, sprite;

    wr8(record_head + 4 + wanderer, 0xFF);
    wr16(record_head + 2 + wanderer, ABOVE);
    wr16(record_head + 6 + wanderer, EffectDoorRandomBelow(0));
    number = EffectDoorRandomBelow(PICTURES);
    sprite = rd16(record_head + wanderer);
    wr16(record_head + 6 + sprite, (u16)(number * 2 + FIRST_TILE));
    if (number >= WINDS) {
        number = EffectDoorRandomBelow(WINDS);
    }
    wr16(record_head + 8 + wanderer, number);
}

/*
 * @routine D3:F79F EffectWanderersStep
 * WHAT IT DOES: Moves the wandering sprites on by a frame.
 * HOW: When the wait has run out, one more is sent out, up to 24; then the one that has been
 * under way longest starts again from above. The winds change, and every wanderer goes with
 * its own.
 * WAITS: no.
 * Entry: the record of the wanderers. Exit: nothing.
 */
void EffectWanderersStep(u16 record)
{
    u16 count, number, winds, wanderer, offset;

    if (dec16(wanderer_wait + record) == 0) {
        wr16(wanderer_wait + record, rd16(wanderer_interval + record));
        count = rd16(wanderer_count + record);
        if (count < WANDERERS) {
            wr16(wanderer_count + record, (u16)(count + 1));
        }
        number = rd16(wanderer_next + record);
        if (number >= rd16(wanderer_count + record)) {
            number = 0;
            wr16(wanderer_next + record, 0);
        }
        wr16(WRMPYA, W(LO(number), WANDERER_SIZE));     /* the second byte starts it */
        EffectWandererSend((u16)(rd16(RDMPYL) + record));
        inc16(wanderer_next + record);
    }
    EffectWindsChange(record);
    winds = (u16)(record + WINDS_AT);
    wanderer = record;
    for (count = rd16(wanderer_count + record); count != 0; count--) {
        offset = (u16)(rd16(record_head + 8 + wanderer) * 2);
        offset = (u16)((offset + rd16(record_head + 8 + wanderer)) * 2);
        EffectWandererMove(wanderer, (u16)(offset + winds));
        wanderer = (u16)(wanderer + WANDERER_SIZE);
    }
}
