; Spell effects: the doors between the common code in bank C1 and the effects themselves,
; which lie in banks D3, DC and C1.

; @routine C1:2800 EffectDoorKind3Open
; WHAT IT DOES: Way to the start of effect number 3, spell $25.
; HOW: A far call.
; WAITS: as the start does.
; Entry: the effect's record. Exit: nothing.
    %at($C12800, $C12800)
EffectDoorKind3Open:
    jsl EffectGatherOpenFar
    rts

; @routine C1:2805 EffectDoorKind3Step
; WHAT IT DOES: Way to the step of effect number 3 at one target.
; HOW: A far call.
; WAITS: as the step does.
; Entry: the record of the effect's part. Exit: as the step's: a low byte of 0 at the end.
    %at($C12805, $C12805)
EffectDoorKind3Step:
    jsl EffectGatherStepFar
    rts

; @routine C1:280A EffectDoorKind3Close
; WHAT IT DOES: Way to the end of effect number 3 at one target.
; HOW: A far call. It is reached only through its address in the effect's record.
; WAITS: as the end does.
; Entry: the record of the effect's part. Exit: nothing.
    %at($C1280A, $C1280A)
EffectDoorKind3Close:
    jsl EffectGatherCloseFar
    rts

; @routine C1:2BE8 EffectDoorKind0Open
; WHAT IT DOES: Way to the start of effect number 0, spell $0C.
; HOW: A far call.
; WAITS: as the start does.
; Entry: the effect's record. Exit: nothing.
    %at($C12BE8, $C12BE8)
EffectDoorKind0Open:
    jsl EffectChaserOpenFar
    rts

; @routine C1:2BED EffectDoorKind0Step
; WHAT IT DOES: Way to the step of effect number 0 at one target.
; HOW: A far call.
; WAITS: as the step does.
; Entry: the record of the effect's part. Exit: as the step's: a low byte of 0 at the end.
    %at($C12BED, $C12BED)
EffectDoorKind0Step:
    jsl EffectChaserStepFar
    rts

; @routine C1:2BF2 EffectDoorKind0Close
; WHAT IT DOES: Way to the end of effect number 0 at one target.
; HOW: A far call. It is reached only through its address in the effect's record.
; WAITS: as the end does.
; Entry: the record of the effect's part. Exit: nothing.
    %at($C12BF2, $C12BF2)
EffectDoorKind0Close:
    jsl EffectChaserCloseFar
    rts

; @routine C1:2BF7 EffectDoorKind2Open
; WHAT IT DOES: Way to the start of effect number 2, spell $24.
; HOW: A far call.
; WAITS: as the start does.
; Entry: the effect's record. Exit: nothing.
    %at($C12BF7, $C12BF7)
EffectDoorKind2Open:
    jsl EffectKind2OpenFar
    rts

; @routine C1:2BFC EffectDoorKind2Close
; WHAT IT DOES: Way to the end of effect number 2 at one target.
; HOW: A far call. It is reached only through its address in the effect's record.
; WAITS: as the end does.
; Entry: the record of the effect's part. Exit: nothing.
    %at($C12BFC, $C12BFC)
EffectDoorKind2Close:
    jsl EffectKind2CloseFar
    rts

; @routine C1:2C01 EffectDoorKind2Step
; WHAT IT DOES: Way to the step of effect number 2 at one target.
; HOW: A far call.
; WAITS: as the step does.
; Entry: the record of the effect's part. Exit: as the step's: a low byte of 0 at the end.
    %at($C12C01, $C12C01)
EffectDoorKind2Step:
    jsl EffectKind2StepFar
    rts

; @routine C1:2C06 EffectDoorStarOpen
; WHAT IT DOES: Way to the start of the stars, effects number 1 and 5, spells $0D and $1F.
; HOW: A far call.
; WAITS: as the start does.
; Entry: the effect's record. Exit: nothing.
    %at($C12C06, $C12C06)
EffectDoorStarOpen:
    jsl EffectStarOpenFar
    rts

; @routine C1:2C0B EffectDoorStarClose
; WHAT IT DOES: Way to the end of the stars at one target.
; HOW: A far call. It is reached only through its address in the effect's record.
; WAITS: no.
; Entry: the stars' record. Exit: nothing.
    %at($C12C0B, $C12C0B)
EffectDoorStarClose:
    jsl EffectStarCloseFar
    rts

; @routine C1:2C10 EffectDoorStarStep
; WHAT IT DOES: Way to the step of the stars at one target.
; HOW: A far call.
; WAITS: no.
; Entry: the stars' record. Exit: as the step's: a low byte of 0 at the end.
    %at($C12C10, $C12C10)
EffectDoorStarStep:
    jsl EffectStarStepFar
    rts

; @routine C1:2E78 EffectDoorMemoryTake
; WHAT IT DOES: Far door to the taking of cleared work RAM.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the byte to fill the memory with, in A's low byte; how many bytes. Exit: the memory's
; address in bank $7E.
    %at($C12E78, $C12E78)
EffectDoorMemoryTake:
    jsr.w EffectMemoryTakeFilled
    rtl

; @routine C1:2E7C EffectDoorMemoryGive
; WHAT IT DOES: Far door to the giving back of work RAM.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the memory's address. Exit: nothing.
    %at($C12E7C, $C12E7C)
EffectDoorMemoryGive:
    jsr.w EffectMemoryGive
    rtl

; @routine C1:2E80 EffectDoorSpriteTake
; WHAT IT DOES: Far door to the taking of a sprite.
; HOW: A call and a far return. Original bug: with one of the two ways of keeping sprites the
; call pulls two bytes too many from the stack and comes back past this routine, straight to the
; caller, which then has one byte of the return address left on the stack; the C comes back as
; usual.
; WAITS: no.
; Entry: the kind of sprite, in A's low byte; X. Exit: the sprite's record, or 0 if none is
; free.
    %at($C12E80, $C12E80)
EffectDoorSpriteTake:
    jsr.w EffectSpriteTake
    rtl

; @routine C1:2E84 EffectDoorSpriteShow
; WHAT IT DOES: Far door to the drawing of a sprite.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the sprite's record. Exit: nothing.
    %at($C12E84, $C12E84)
EffectDoorSpriteShow:
    jsr.w EffectSpriteShow
    rtl

; @routine C1:2E88 EffectDoorSpriteGive
; WHAT IT DOES: Far door to the giving back of a sprite.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the sprite's record. Exit: nothing.
    %at($C12E88, $C12E88)
EffectDoorSpriteGive:
    jsr.w EffectSpriteFree
    rtl

; @routine C1:2E8C EffectDoorSpriteHide
; WHAT IT DOES: Far door to the hiding of a sprite below the screen.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the sprite's record. Exit: nothing.
    %at($C12E8C, $C12E8C)
EffectDoorSpriteHide:
    jsr.w EffectSpriteHide
    rtl

; @routine C1:2E90 EffectDoorPicturesOpen
; WHAT IT DOES: Far door to the loading of an effect's pictures and colours.
; HOW: A call and a far return.
; WAITS: for the vertical blanks the loading takes.
; Entry: the address of the pictures' table in bank $DC, the effect's record. Exit: the record
; of the pictures and colours.
    %at($C12E90, $C12E90)
EffectDoorPicturesOpen:
    jsr.w EffectPicturesOpen
    rtl

; @routine C1:2E94 EffectDoorPieceDraw
; WHAT IT DOES: Far door to the drawing of one sprite of a larger picture.
; HOW: Pushes the picture's place again for the near call. A is left with the second of the
; two pushed words.
; WAITS: no.
; Entry: the sprite's two bytes in the tables at DC:F800, the place that holds the sprite's
; address, the picture's place across and down. Exit: the place down; the next two bytes.
    %at($C12E94, $C12E94)
EffectDoorPieceDraw:
    phd
    php
    rep #$30
    pha
    tsc
    inc a
    tcd
    pla
    phb
    lda.b fp+10
    pha
    lda.b fp+8
    pha
    jsr.w EffectSpritePieceDraw
    pla
    pla
    sep #$20
    sta.b 1,s
    pla
    plp
    pld
    rtl

; @routine C1:2EB1 EffectDoorActorPlace
; WHAT IT DOES: Far door to the reading of an actor's place.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the actor's number in A's low byte, where to write the place. Exit: A and X as the
; reading leaves them.
    %at($C12EB1, $C12EB1)
EffectDoorActorPlace:
    jsr.w EffectActorPlace
    rtl

; @routine C1:2EB5 EffectDoorSpritesTake
; WHAT IT DOES: Far door to the taking of several sprites.
; HOW: A call and a far return.
; WAITS: no.
; Entry: how many in A's low byte and their palette in the high one; where to write their
; addresses. Exit: nothing.
    %at($C12EB5, $C12EB5)
EffectDoorSpritesTake:
    jsr.w EffectSpritesTake
    rtl

; @routine C1:2EB9 EffectDoorSpritesGive
; WHAT IT DOES: Far door to the giving back of several sprites.
; HOW: A call and a far return.
; WAITS: no.
; Entry: how many in A's low byte, the list of their addresses. Exit: nothing.
    %at($C12EB9, $C12EB9)
EffectDoorSpritesGive:
    jsr.w EffectSpritesGive
    rtl

; @routine C1:2EBD EffectDoorSound
; WHAT IT DOES: Far door to the sounds of the effects.
; HOW: A call and a far return.
; WAITS: as the sound program's call does.
; Entry: the sound in A's low byte, the place across it is heard from in the high one. Exit:
; nothing.
    %at($C12EBD, $C12EBD)
EffectDoorSound:
    jsr.w EffectSoundPlay
    rtl

; @routine C1:2EC1 EffectDoorCosine
; WHAT IT DOES: Far door to the product of an amount and an angle's cosine.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the angle in A's low byte and the amount in the high one; X. Exit: the product.
    %at($C12EC1, $C12EC1)
EffectDoorCosine:
    jsr.w EffectCosineTimes
    rtl

; @routine C1:2EC5 EffectDoorSine
; WHAT IT DOES: Far door to the product of an amount and an angle's sine.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the angle in A's low byte and the amount in the high one; X. Exit: the product; X.
    %at($C12EC5, $C12EC5)
EffectDoorSine:
    jsr.w EffectSineTimes
    rtl

; @routine C1:2EC9 EffectDoorLongSine
; WHAT IT DOES: Far door to the product of a signed 16-bit amount and an angle's sine.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the angle in A's low byte, the amount. Exit: the product.
    %at($C12EC9, $C12EC9)
EffectDoorLongSine:
    jsr.w EffectSineTimesLong
    rtl

; @routine C1:2ECD EffectDoorLongCosine
; WHAT IT DOES: Far door to the product of a 16-bit amount and an angle's cosine.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the angle in A's low byte, the amount. Exit: the product.
    %at($C12ECD, $C12ECD)
EffectDoorLongCosine:
    jsr.w EffectCosineTimesLong
    rtl

; @routine C1:2ED1 EffectDoorRandomBelow
; WHAT IT DOES: Far door to a random number below a limit.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the limit in A's low byte, 0 for 256. Exit: the number.
    %at($C12ED1, $C12ED1)
EffectDoorRandomBelow:
    jsr.w EffectRandomBelow
    rtl

; @routine C1:2ED5 EffectDoorRegisterTake
; WHAT IT DOES: Far door to the taking of a record for a change to a picture register.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the register's number, counted from $2100. Exit: the record, or 0 if none is free.
    %at($C12ED5, $C12ED5)
EffectDoorRegisterTake:
    jsr.w EffectRegisterTake
    rtl

; @routine C1:2ED9 EffectDoorRegisterAdd
; WHAT IT DOES: Far door that puts such a record in the row for the next vertical blank.
; HOW: A call and a far return.
; WAITS: no.
; Entry: the record, or 0 for none. Exit: nothing.
    %at($C12ED9, $C12ED9)
EffectDoorRegisterAdd:
    jsr.w EffectRegisterAdd
    rtl

; @routine C1:2EDD EffectDoorKind4Open
; WHAT IT DOES: Way to the start of effect number 4, spell $10.
; HOW: A far call.
; WAITS: as the start does.
; Entry: the effect's record. Exit: nothing.
    %at($C12EDD, $C12EDD)
EffectDoorKind4Open:
    jsl EffectWheelOpenFar
    rts

; @routine C1:2EE2 EffectDoorKind4Close
; WHAT IT DOES: Way to the end of effect number 4 at one target.
; HOW: A far call. It is reached only through its address in the effect's record.
; WAITS: as the end does.
; Entry: the record of the effect's part. Exit: nothing.
    %at($C12EE2, $C12EE2)
EffectDoorKind4Close:
    jsl EffectWheelCloseFar
    rts

; @routine C1:2EE7 EffectDoorKind4Step
; WHAT IT DOES: Way to the step of effect number 4 at one target.
; HOW: A far call.
; WAITS: as the step does.
; Entry: the record of the effect's part. Exit: as the step's: a low byte of 0 at the end.
    %at($C12EE7, $C12EE7)
EffectDoorKind4Step:
    jsl EffectWheelStepFar
    rts
