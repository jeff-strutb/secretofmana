/* held_glide.c: the picture of a spell on its target whose pieces glide from one picture of its script to the next. */
#include "engine/held_pictures.h"

#include <stdlib.h>

#include "engine/object_animate.h"
#include "engine/object_orders.h"

/* A way in one direction, shared out over the frames of the glide. */
typedef struct Way {
    s8 dots;                            /* whole dots a frame */
    u8 rest;                            /* what is left over: so many of the frames have a dot more */
    u8 gathered;
    bool back;                          /* to smaller numbers */
} Way;

static KEEP struct Glide {
    int pieces, frames;
    Way across[HELD_PIECES], down[HELD_PIECES];
} glides[EFFECT_ACTORS];

static void glide_one(s8 *place, Way *way, int frames)
{
    *place = (s8)(*place + way->dots);
    way->gathered += way->rest;
    if (way->gathered >= frames) {
        way->gathered -= frames;
        *place = (s8)(way->back ? *place - 1 : *place + 1);
    }
}

/*
 * @routine C2:A407 ObjectHeldGlideStep
 * WHAT IT DOES: Moves each piece of the held picture one frame on towards its next place.
 */
void ObjectHeldGlideStep(Actor *a)
{
    struct Glide *glide = &glides[actor_number(a)];

    for (int i = 0; i < glide->pieces; i++) {
        glide_one(&a->held_list_made[i].x, &glide->across[i], glide->frames);
        glide_one(&a->held_list_made[i].y, &glide->down[i], glide->frames);
    }
}

/*
 * @routine C2:A631 ObjectHeldDivideWay
 * WHAT IT DOES: Shares the way of a piece in one direction out over the frames of the glide.
 */
static Way ObjectHeldDivideWay(s8 from, s8 to, int frames)
{
    s8 way = (s8)(to - from);
    int size = abs(way);

    return (Way){ (s8)(way / frames), (u8)(size % frames), (u8)(size % frames), way < 0 };
}

/*
 * @routine C2:A69C ObjectHeldScriptSkip
 * @routine C2:A699 ObjectHeldScriptEnd
 * WHAT IT DOES: Finds the next step of a script, past the orders before it. NULL: the script ends first.
 * HOW: The number of an order tells its length. Steps somewhere else (0xF1) are not followed. The original passes a byte too many at the
 * order for a sound (0xF9); in the one script where that happens the end follows all the same.
 */
static const u8 *ObjectHeldScriptSkip(const u8 *at)
{
    enum { TWO_BYTES = 0xB0, THREE_BYTES = 0xF0, FOUR_BYTES = 0xF8, STEPS_ELSEWHERE = 0xF1, SOUND = 0xF9 };

    while (*at >= SCRIPT_ORDER) {
        if (*at == SCRIPT_END)
            return NULL;
        if (*at == STEPS_ELSEWHERE)
            at += 1 + sizeof(DataLink);
        else if (*at < TWO_BYTES)
            at += 1;
        else if (*at < THREE_BYTES)
            at += 2;
        else if (*at < FOUR_BYTES || *at == SOUND)
            at += 3;
        else
            at += 4;
    }
    return at;
}

/*
 * @routine C2:A4A5 ObjectHeldPlanGlide
 * WHAT IT DOES: Looks up where the pieces of the held picture stand in the next step of the script, and plans how they glide there.
 * HOW: The glide takes five frames for each frame of the step and five more. At the end of the script, or before a step without a
 * picture, they stand still. In the data of both versions the next picture never has fewer pieces than the one that glides.
 */
static void ObjectHeldPlanGlide(Actor *a)
{
    struct Glide *glide = &glides[actor_number(a)];
    const u8 *step = ObjectHeldScriptSkip(a->effect_script);
    HeldFrame next;

    if (step == NULL || !ObjectHeldFrame(a, step[1], &next) || next.pieces == 0)
        return;

    u8 turned = (u8)(step[0] << 1);
    glide->pieces = a->held_pieces < next.pieces ? a->held_pieces : next.pieces;
    glide->frames = a->frame_time * 5 + 5;
    for (int i = 0; i < glide->pieces; i++) {
        const Piece *now = &a->held_list_made[i];
        s8 across = held_place(next.places[2 * i + 1], next.full_dots, 0, turned & TURNED_ACROSS);
        s8 down = held_place(next.places[2 * i], next.full_dots, 0, turned & TURNED_DOWN);
        glide->across[i] = ObjectHeldDivideWay(now->x, across, glide->frames);
        glide->down[i] = ObjectHeldDivideWay(now->y, down, glide->frames);
    }
    a->held_motion = HELD_GLIDES;
}

/*
 * @routine C2:A480 ObjectHeldStart
 * WHAT IT DOES: Begins the movement of a picture that moves: a glide, or for SPELL_CHAIN and the kinds behind it the picture and its double,
 * which show a piece more in each frame, from four fewer than there are.
 */
void ObjectHeldStart(Actor *a)
{
    if (a->landed_kind < SPELL_CHAIN) {
        ObjectHeldPlanGlide(a);
        return;
    }
    a->frame_time = 0;
    a->held_motion = HELD_IN_CHAIN;
    a->chain_shown = a->held_pieces > 4 ? a->held_pieces - 4 : 0;
}
