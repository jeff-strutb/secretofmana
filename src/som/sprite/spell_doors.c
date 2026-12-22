/* Spell effects: the doors between the common code in bank C1 and the effects themselves,
   which lie in banks D3, DC and C1. */
#include "som.h"

/*
 * @routine C1:2800 EffectDoorKind3Open
 * WHAT IT DOES: Way to the start of effect number 3, spell $25.
 * HOW: A far call.
 * WAITS: as the start does.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectDoorKind3Open(u16 effect)
{
    EffectGatherOpenFar(effect);
}

/*
 * @routine C1:2805 EffectDoorKind3Step
 * WHAT IT DOES: Way to the step of effect number 3 at one target.
 * HOW: A far call.
 * WAITS: as the step does.
 * Entry: the record of the effect's part. Exit: as the step's: a low byte of 0 at the end.
 */
u16 EffectDoorKind3Step(u16 part)
{
    return EffectGatherStepFar(part);
}

/*
 * @routine C1:280A EffectDoorKind3Close
 * WHAT IT DOES: Way to the end of effect number 3 at one target.
 * HOW: A far call. It is reached only through its address in the effect's record.
 * WAITS: as the end does.
 * Entry: the record of the effect's part. Exit: nothing.
 */
void EffectDoorKind3Close(u16 part)
{
    EffectGatherCloseFar(part);
}

/*
 * @routine C1:2BE8 EffectDoorKind0Open
 * WHAT IT DOES: Way to the start of effect number 0, spell $0C.
 * HOW: A far call.
 * WAITS: as the start does.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectDoorKind0Open(u16 effect)
{
    EffectChaserOpenFar(effect);
}

/*
 * @routine C1:2BED EffectDoorKind0Step
 * WHAT IT DOES: Way to the step of effect number 0 at one target.
 * HOW: A far call.
 * WAITS: as the step does.
 * Entry: the record of the effect's part. Exit: as the step's: a low byte of 0 at the end.
 */
u16 EffectDoorKind0Step(u16 part)
{
    return EffectChaserStepFar(part);
}

/*
 * @routine C1:2BF2 EffectDoorKind0Close
 * WHAT IT DOES: Way to the end of effect number 0 at one target.
 * HOW: A far call. It is reached only through its address in the effect's record.
 * WAITS: as the end does.
 * Entry: the record of the effect's part. Exit: nothing.
 */
void EffectDoorKind0Close(u16 part)
{
    EffectChaserCloseFar(part);
}

/*
 * @routine C1:2BF7 EffectDoorKind2Open
 * WHAT IT DOES: Way to the start of effect number 2, spell $24.
 * HOW: A far call.
 * WAITS: as the start does.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectDoorKind2Open(u16 effect)
{
    EffectKind2OpenFar(effect);
}

/*
 * @routine C1:2BFC EffectDoorKind2Close
 * WHAT IT DOES: Way to the end of effect number 2 at one target.
 * HOW: A far call. It is reached only through its address in the effect's record.
 * WAITS: as the end does.
 * Entry: the record of the effect's part. Exit: nothing.
 */
void EffectDoorKind2Close(u16 part)
{
    EffectKind2CloseFar(part);
}

/*
 * @routine C1:2C01 EffectDoorKind2Step
 * WHAT IT DOES: Way to the step of effect number 2 at one target.
 * HOW: A far call.
 * WAITS: as the step does.
 * Entry: the record of the effect's part. Exit: as the step's: a low byte of 0 at the end.
 */
u16 EffectDoorKind2Step(u16 part)
{
    return EffectKind2StepFar(part);
}

/*
 * @routine C1:2C06 EffectDoorStarOpen
 * WHAT IT DOES: Way to the start of the stars, effects number 1 and 5, spells $0D and $1F.
 * HOW: A far call.
 * WAITS: as the start does.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectDoorStarOpen(u16 effect)
{
    EffectStarOpenFar(effect);
}

/*
 * @routine C1:2C0B EffectDoorStarClose
 * WHAT IT DOES: Way to the end of the stars at one target.
 * HOW: A far call. It is reached only through its address in the effect's record.
 * WAITS: no.
 * Entry: the stars' record. Exit: nothing.
 */
void EffectDoorStarClose(u16 stars)
{
    EffectStarCloseFar(stars);
}

/*
 * @routine C1:2C10 EffectDoorStarStep
 * WHAT IT DOES: Way to the step of the stars at one target.
 * HOW: A far call.
 * WAITS: no.
 * Entry: the stars' record. Exit: as the step's: a low byte of 0 at the end.
 */
u16 EffectDoorStarStep(u16 stars)
{
    return EffectStarStepFar(stars);
}

/*
 * @routine C1:2E78 EffectDoorMemoryTake
 * WHAT IT DOES: Far door to the taking of cleared work RAM.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the byte to fill the memory with, in A's low byte; how many bytes. Exit: the memory's
 * address in bank $7E.
 */
u16 EffectDoorMemoryTake(u16 fill, u16 bytes)
{
    return EffectMemoryTakeFilled(fill, bytes);
}

/*
 * @routine C1:2E7C EffectDoorMemoryGive
 * WHAT IT DOES: Far door to the giving back of work RAM.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the memory's address. Exit: nothing.
 */
void EffectDoorMemoryGive(u16 memory)
{
    EffectMemoryGive(memory);
}

/*
 * @routine C1:2E80 EffectDoorSpriteTake
 * WHAT IT DOES: Far door to the taking of a sprite.
 * HOW: A call and a far return. Original bug: with one of the two ways of keeping sprites the
 * call pulls two bytes too many from the stack and comes back past this routine, straight to the
 * caller, which then has one byte of the return address left on the stack; the C comes back as
 * usual.
 * WAITS: no.
 * Entry: the kind of sprite, in A's low byte; X. Exit: the sprite's record, or 0 if none is
 * free.
 */
u16 EffectDoorSpriteTake(u16 kind, u16 given)
{
    return EffectSpriteTake(kind, given).x;
}

/*
 * @routine C1:2E84 EffectDoorSpriteShow
 * WHAT IT DOES: Far door to the drawing of a sprite.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the sprite's record. Exit: nothing.
 */
void EffectDoorSpriteShow(u16 sprite)
{
    EffectSpriteShow(sprite);
}

/*
 * @routine C1:2E88 EffectDoorSpriteGive
 * WHAT IT DOES: Far door to the giving back of a sprite.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the sprite's record. Exit: nothing.
 */
void EffectDoorSpriteGive(u16 sprite)
{
    EffectSpriteFree(sprite);
}

/*
 * @routine C1:2E8C EffectDoorSpriteHide
 * WHAT IT DOES: Far door to the hiding of a sprite below the screen.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the sprite's record. Exit: nothing.
 */
void EffectDoorSpriteHide(u16 sprite)
{
    EffectSpriteHide(sprite);
}

/*
 * @routine C1:2E90 EffectDoorPicturesOpen
 * WHAT IT DOES: Far door to the loading of an effect's pictures and colours.
 * HOW: A call and a far return.
 * WAITS: for the vertical blanks the loading takes.
 * Entry: the address of the pictures' table in bank $DC, the effect's record. Exit: the record
 * of the pictures and colours.
 */
u16 EffectDoorPicturesOpen(u16 table, u16 effect)
{
    return EffectPicturesOpen(table, effect);
}

/*
 * @routine C1:2E94 EffectDoorPieceDraw
 * WHAT IT DOES: Far door to the drawing of one sprite of a larger picture.
 * HOW: Pushes the picture's place again for the near call. A is left with the second of the
 * two pushed words.
 * WAITS: no.
 * Entry: the sprite's two bytes in the tables at DC:F800, the place that holds the sprite's
 * address, the picture's place across and down. Exit: the place down; the next two bytes.
 */
struct r_a16_x16 EffectDoorPieceDraw(u16 shape, u16 piece, u16 across, u16 down)
{
    u16 next = EffectSpritePieceDraw(shape, piece, across, down);

    return (struct r_a16_x16){ down, next };
}

/*
 * @routine C1:2EB1 EffectDoorActorPlace
 * WHAT IT DOES: Far door to the reading of an actor's place.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the actor's number in A's low byte, where to write the place. Exit: A and X as the
 * reading leaves them.
 */
struct r_a16_x16 EffectDoorActorPlace(u16 who, u16 place)
{
    return EffectActorPlace(who, place);
}

/*
 * @routine C1:2EB5 EffectDoorSpritesTake
 * WHAT IT DOES: Far door to the taking of several sprites.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: how many in A's low byte and their palette in the high one; where to write their
 * addresses. Exit: nothing.
 */
void EffectDoorSpritesTake(u16 count, u16 list)
{
    EffectSpritesTake(count, list);
}

/*
 * @routine C1:2EB9 EffectDoorSpritesGive
 * WHAT IT DOES: Far door to the giving back of several sprites.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: how many in A's low byte, the list of their addresses. Exit: nothing.
 */
void EffectDoorSpritesGive(u16 count, u16 list)
{
    EffectSpritesGive(count, list);
}

/*
 * @routine C1:2EBD EffectDoorSound
 * WHAT IT DOES: Far door to the sounds of the effects.
 * HOW: A call and a far return.
 * WAITS: as the sound program's call does.
 * Entry: the sound in A's low byte, the place across it is heard from in the high one. Exit:
 * nothing.
 */
void EffectDoorSound(u16 sound)
{
    EffectSoundPlay(sound);
}

/*
 * @routine C1:2EC1 EffectDoorCosine
 * WHAT IT DOES: Far door to the product of an amount and an angle's cosine.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the angle in A's low byte and the amount in the high one; X. Exit: the product.
 */
u16 EffectDoorCosine(u16 angle, u16 given)
{
    return EffectCosineTimes(angle, given);
}

/*
 * @routine C1:2EC5 EffectDoorSine
 * WHAT IT DOES: Far door to the product of an amount and an angle's sine.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the angle in A's low byte and the amount in the high one; X. Exit: the product; X.
 */
struct r_a16_x16 EffectDoorSine(u16 angle, u16 given)
{
    return EffectSineTimes(angle, given);
}

/*
 * @routine C1:2EC9 EffectDoorLongSine
 * WHAT IT DOES: Far door to the product of a signed 16-bit amount and an angle's sine.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the angle in A's low byte, the amount. Exit: the product.
 */
u16 EffectDoorLongSine(u16 angle, u16 amount)
{
    return EffectSineTimesLong(angle, amount);
}

/*
 * @routine C1:2ECD EffectDoorLongCosine
 * WHAT IT DOES: Far door to the product of a 16-bit amount and an angle's cosine.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the angle in A's low byte, the amount. Exit: the product.
 */
u16 EffectDoorLongCosine(u16 angle, u16 amount)
{
    return EffectCosineTimesLong(angle, amount);
}

/*
 * @routine C1:2ED1 EffectDoorRandomBelow
 * WHAT IT DOES: Far door to a random number below a limit.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the limit in A's low byte, 0 for 256. Exit: the number.
 */
u16 EffectDoorRandomBelow(u16 limit)
{
    return EffectRandomBelow(limit);
}

/*
 * @routine C1:2ED5 EffectDoorRegisterTake
 * WHAT IT DOES: Far door to the taking of a record for a change to a picture register.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the register's number, counted from $2100. Exit: the record, or 0 if none is free.
 */
u16 EffectDoorRegisterTake(u8 number)
{
    return EffectRegisterTake(number);
}

/*
 * @routine C1:2ED9 EffectDoorRegisterAdd
 * WHAT IT DOES: Far door that puts such a record in the row for the next vertical blank.
 * HOW: A call and a far return.
 * WAITS: no.
 * Entry: the record, or 0 for none. Exit: nothing.
 */
void EffectDoorRegisterAdd(u16 record)
{
    EffectRegisterAdd(record);
}

/*
 * @routine C1:2EDD EffectDoorKind4Open
 * WHAT IT DOES: Way to the start of effect number 4, spell $10.
 * HOW: A far call.
 * WAITS: as the start does.
 * Entry: the effect's record. Exit: nothing.
 */
void EffectDoorKind4Open(u16 effect)
{
    EffectWheelOpenFar(effect);
}

/*
 * @routine C1:2EE2 EffectDoorKind4Close
 * WHAT IT DOES: Way to the end of effect number 4 at one target.
 * HOW: A far call. It is reached only through its address in the effect's record.
 * WAITS: as the end does.
 * Entry: the record of the effect's part. Exit: nothing.
 */
void EffectDoorKind4Close(u16 part)
{
    EffectWheelCloseFar(part);
}

/*
 * @routine C1:2EE7 EffectDoorKind4Step
 * WHAT IT DOES: Way to the step of effect number 4 at one target.
 * HOW: A far call.
 * WAITS: as the step does.
 * Entry: the record of the effect's part. Exit: as the step's: a low byte of 0 at the end.
 */
u16 EffectDoorKind4Step(u16 part)
{
    return EffectWheelStepFar(part);
}
