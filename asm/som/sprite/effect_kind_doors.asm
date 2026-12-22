; Spell effects: doors to two of the kinds of effect whose routines lie in bank D3.
; 
; Each kind has a routine that opens it, one that works a step for a moving part, and one that
; closes it.

; @routine C1:4801 EffectDoorKind6Open
; WHAT IT DOES: Door to the opening of the effect of kind 6.
; HOW: A far call.
; WAITS: as the opening does.
; Entry: the effect's record. Exit: nothing.
    %at($C14801, $C14801)
EffectDoorKind6Open:
    jsl EffectKind6OpenFar
    rts

; @routine C1:4806 EffectDoorKind6Close
; WHAT IT DOES: Door to the closing of the effect of kind 6; nothing calls it.
; HOW: A far call.
; WAITS: as the closing does.
; Entry: the part's record. Exit: nothing.
    %at($C14806, $C14806)
EffectDoorKind6Close:
    jsl EffectSparkCloseFar
    rts

; @routine C1:480B EffectDoorKind6Step
; WHAT IT DOES: Door to one step of a part of the effect of kind 6.
; HOW: A far call. The effect's opening keeps this door's address, and the main loop jumps
; through it.
; WAITS: as the step does.
; Entry: the part's record. Exit: what the step hands back.
    %at($C1480B, $C1480B)
EffectDoorKind6Step:
    jsl EffectSparkStepFar
    rts

; @routine C1:4810 EffectDoorSpareOpen
; WHAT IT DOES: Door to the opening of an effect that has no number; nothing calls it.
; HOW: A far call.
; WAITS: as the opening does.
; Entry: the effect's record. Exit: nothing.
    %at($C14810, $C14810)
EffectDoorSpareOpen:
    jsl EffectGustOpenFar
    rts

; @routine C1:4815 EffectDoorSpareClose
; WHAT IT DOES: Door to the closing of that effect; nothing calls it.
; HOW: A far call.
; WAITS: as the closing does.
; Entry: the part's record. Exit: nothing.
    %at($C14815, $C14815)
EffectDoorSpareClose:
    jsl EffectGustCloseFar
    rts

; @routine C1:481A EffectDoorSpareStep
; WHAT IT DOES: Door to one step of a part of that effect.
; HOW: A far call. The effect's opening keeps this door's address, and the main loop jumps
; through it.
; WAITS: as the step does.
; Entry: the part's record. Exit: what the step hands back.
    %at($C1481A, $C1481A)
EffectDoorSpareStep:
    jsl EffectGustStepFar
    rts
