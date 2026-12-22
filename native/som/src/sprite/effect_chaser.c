/* Spell effects: the three balls with a tail that hunt their target, effect number 0, spell $0C. */
#include "sprite/effects.h"

#include <stdlib.h>

#include "engine/object_tiles.h"
#include "sprite/effect_angles.h"
#include "video/view.h"

enum { FULL_TURN = 256, QUARTER = FULL_TURN / 4 };
enum { HEAD_PIECES = 3, HEADINGS = 8, TAIL_SHAPE = HEADINGS };
enum { DOT = 256 };                                 /* places are kept in 256ths of a dot */

/*
 * @routine D3:EF74 EffectChaserDrawPiece
 * WHAT IT DOES: Draws one piece of a chaser at a place of the trail: in one of the eight directions, or as the tail.
 */
static void draw_piece(const EffectChaserPiece *piece, int shape, EffectPlace at)
{
    EffectSpritePieceDraw(piece->sprite, data.chaser_shapes[shape][piece->size], at.x, at.y);
}

/*
 * @routine D3:EFC4 EffectChaserMove
 * @routine D3:EFAE EffectChaserTrailPlace
 * WHAT IT DOES: Moves a chaser along its heading by so many dots and draws it with its tail.
 * HOW: Its place goes into the trail, a ring of 120, and every piece follows the trail: it shows the place it is at and goes
 * on by one. A piece that waits counts up to 0 first. The first seven pieces are the tail; the last three are the head and
 * turn with the heading.
 */
static void move(EffectChaser *chaser, int speed)
{
    int direction = (u8)(chaser->heading + FULL_TURN / HEADINGS / 2) / (FULL_TURN / HEADINGS);

    chaser->x += EffectCosineTimes(chaser->heading, speed);
    chaser->y += EffectSineTimes(chaser->heading, speed);
    chaser->trail_last++;
    if (chaser->trail_last >= EFFECT_CHASER_TRAIL)
        chaser->trail_last = 0;
    chaser->trail[chaser->trail_last] = (EffectPlace){ (s16)(chaser->x >> 8), (s16)(chaser->y >> 8) };

    for (int i = 0; i < EFFECT_CHASER_PIECES; i++) {
        EffectChaserPiece *piece = &chaser->pieces[i];
        bool tail = i < EFFECT_CHASER_PIECES - HEAD_PIECES;

        if (piece->trail_at >= 0)
            draw_piece(piece, tail ? TAIL_SHAPE : direction, chaser->trail[piece->trail_at]);
        piece->trail_at = piece->trail_at == EFFECT_CHASER_TRAIL - 1 ? 0 : (s8)(piece->trail_at + 1);
    }
}

/* Half the way along one axis times the sine and the cosine of the heading. Of the way only the low eight bits count, so
   that one of 256 dots or more is taken for a short one, as in the original. */
typedef struct Shares { int sine, cosine; } Shares;
static Shares shares_of(int way, u8 heading)
{
    int half = (abs(way) & 0xFF) / 2;
    Shares shares = { EffectSineTimes(heading, half), EffectCosineTimes(heading, half) };

    if (way < 0)
        shares = (Shares){ -shares.sine, -shares.cosine };
    return shares;
}

/*
 * @routine D3:F0B1 EffectChaserLook
 * WHAT IT DOES: Makes the chaser's sound and tells where the target is as seen from it: how far along its heading and how
 * far to the side, in 128ths of a dot.
 * HOW: Turns the way from the chaser to the target back by the heading. The sums are kept in 16 bits, so that a target 256
 * dots or more ahead seems to be behind.
 */
typedef struct Sight { s16 along, aside; } Sight;
static Sight look(const EffectChaser *chaser)
{
    enum { SOUND_CHASER = 0x52 };
    int x = chaser->x >> 8, y = chaser->y >> 8;
    Shares across = shares_of(chaser->target.x - x, chaser->heading);
    Shares down = shares_of(chaser->target.y - y, chaser->heading);

    EffectSoundPlay(SOUND_CHASER, view_side_of(x));
    return (Sight){ (s16)(across.cosine + down.sine), (s16)(down.cosine - across.sine) };
}

/*
 * @routine D3:F15D EffectChaserStep
 * WHAT IT DOES: Steers a chaser and moves it on by a frame. It never ends by itself: the effect's own time does.
 * HOW: In two of every six calls it stands still. Else the heading turns by 8, toward the side the target is on. If the
 * target lies nearly along the heading, ahead or behind, the chaser swings to the other side instead, by $20 in four calls;
 * in the last three it does not look for the target. Speed is 5 dots while the target comes nearer along the heading, else
 * 2. An original slip: in a call that only goes on with a swing, the distance is a variable that was never set. What lies
 * there is, for the second and the third chaser, what the step of the one before has left, $01FF; for the first one it is
 * where EffectRun's own variables are, which the vertical blank puts away there: $01E1 when the girl or the sprite child
 * casts. That is swing_distance. So in these calls a chaser goes slowly, but fast in the first of them when the target was
 * further off along the heading.
 */
static bool chaser_step(EffectPart *part)
{
    enum { PAUSE_ROUND = 6, PAUSE_AT = 2, TURN = 8, SWING = 0x20, NEARLY_ALONG = 0x20, FAST = 5, SLOW = 2 };
    EffectChaser *chaser = &part->own.chaser;
    int distance = chaser->swing_distance;
    int turn = 0;

    chaser->pause_count--;
    if (chaser->pause_count == 0) {
        chaser->pause_count = PAUSE_ROUND;
        return true;
    }
    if (chaser->pause_count == PAUSE_AT)
        return true;

    if (chaser->swing_left == 0) {
        Sight target = look(chaser);
        int part_of_way;

        distance = abs(target.along);
        turn = target.aside < 0 ? -TURN : TURN;
        part_of_way = distance / 256;               /* 0 when it is less than 2 dots: then it is not along the heading */
        if (part_of_way != 0 && abs(target.aside) / part_of_way < NEARLY_ALONG)
            chaser->swing_left = target.aside < 0 ? SWING : -SWING;
    }
    if (chaser->swing_left != 0) {
        turn = chaser->swing_left < 0 ? -TURN : TURN;
        chaser->swing_left = (s8)(chaser->swing_left - turn);
    }
    chaser->heading = (u8)(chaser->heading + turn);
    move(chaser, distance >= chaser->target_distance ? SLOW : FAST);
    chaser->target_distance = (u16)distance;
    return true;
}

/*
 * @routine D3:EE18 EffectChaserClose
 * WHAT IT DOES: Gives back the sprites of a chaser.
 */
static void chaser_end(EffectPart *part)
{
    for (int i = 0; i < EFFECT_CHASER_PIECES; i++)
        EffectSpriteFree(part->own.chaser.pieces[i].sprite);
}

/*
 * @routine D3:ED5F EffectChaserMake
 * WHAT IT DOES: Makes one chaser, with its sprites, in front of the caster.
 * HOW: The trail lies off the screen at first, but for its first place, which is the start. Of the pieces the three of the
 * head do not wait; the seven of the tail follow 4 to 21 frames behind. The distance kept at first is larger than any, so
 * that a chaser starts fast.
 */
static void make_chaser(EffectPart *part, const Effect *effect, u8 heading, int palette)
{
    enum { OFF_SCREEN = -0x0F10, FARTHER_THAN_ANY = 0xF0F0 };
    EffectChaser *chaser = &part->own.chaser;

    part->step = chaser_step;
    part->end = chaser_end;
    chaser->heading = heading;
    chaser->x = view_byte_across(effect->x) * DOT;
    chaser->y = view_byte_down(effect->y) * DOT;
    chaser->target = EffectActorPlace(part->target);
    for (int i = 0; i < EFFECT_CHASER_TRAIL; i++)
        chaser->trail[i] = (EffectPlace){ OFF_SCREEN, OFF_SCREEN };
    chaser->trail[0] = (EffectPlace){ (s16)view_byte_across(effect->x), (s16)view_byte_down(effect->y) };
    chaser->target_distance = FARTHER_THAN_ANY;
    for (int i = 0; i < EFFECT_CHASER_PIECES; i++) {
        EffectChaserPiece *piece = &chaser->pieces[i];

        piece->sprite = EffectSpriteTake();
        piece->sprite->palette = (u8)palette;
        piece->size = data.chaser_piece_sizes[EFFECT_CHASER_PIECES - 1 - i];
        piece->trail_at = data.chaser_piece_waits[EFFECT_CHASER_PIECES - 1 - i];
    }
}

/*
 * The palette of a chaser that has no target of its own. An original slip: it is looked for in the working memory, at an
 * address made of the line and the place across where the chasers start. While they start on lines 32 to 127 that is a byte
 * of the tiles unpacked for what the six foremost objects hold, 4096 bytes or 16 lines for each. On other lines it is
 * whatever the original has there; here the chaser then gets the first palette.
 */
static int stray_palette(const Effect *effect)
{
    enum { ROOMS_FIRST_LINE = 32, ROOMS = 6, TILE_BYTES = 32, ROOM_BYTES = ROOM_TILES * TILE_BYTES, PALETTE_OFFSET = 0x18 };
    int at = ((u8)effect->y - ROOMS_FIRST_LINE) * 256 + (u8)effect->x + PALETTE_OFFSET;

    if (at < 0 || at >= ROOMS * ROOM_BYTES)
        return 0;
    return ObjectTile(&g.actors[at / ROOM_BYTES], at % ROOM_BYTES / TILE_BYTES)[at % TILE_BYTES] >> 4 & 7;
}

/*
 * @routine D3:EE60 EffectChaserOpen
 * WHAT IT DOES: Starts the chasers: loads their pictures and sends one to every target, and at least three in all.
 * HOW: They start in front of the caster, a quarter turn apart, the first a quarter turn back from the way he looks. With
 * fewer than three targets the others go for the boy, whoever the target is: an original slip. They get counts of 2, 3
 * and 6, so that they do not pause together. The effect lasts 240 frames.
 */
void EffectChaserOpen(Effect *effect)
{
    enum { EFFECT_FRAMES = 240, LEFT_BY_STEP = 0x01FF, LEFT_BY_BLANK = 0x01E1 };
    static const u8 counts[EFFECT_PARTS] = { 2, 3, 6 };
    int palette = EffectPicturesOpen(LOOK_CHASER, effect);

    effect->colours.own_wait++;
    effect->frames_most = EFFECT_FRAMES;
    for (int i = 0; i < EFFECT_PARTS; i++) {
        EffectPart *part = &effect->parts[i];

        make_chaser(part, effect, (u8)(effect->heading + (i - 1) * QUARTER),
                    i < effect->targets ? palette : stray_palette(effect));
        part->own.chaser.pause_count = counts[i];
        part->own.chaser.swing_distance = i == 0 ? LEFT_BY_BLANK : LEFT_BY_STEP;
    }
}
