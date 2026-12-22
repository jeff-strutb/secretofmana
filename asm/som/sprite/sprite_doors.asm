; The far doors at the head of the bank, for callers in the other banks.

; @routine C1:0010 SpriteDoorRestartFirst
; WHAT IT DOES: Door to the first of two restarts, which begin the program afresh.
; HOW: A jump. The restart resets the stack, does its setting up and goes on in bank E0;
; it does not come back here.
; WAITS: no.
; Entry: nothing. Exit: does not return in the original.
    %at($C10010, $C10010)
SpriteDoorRestartFirst:
    jml BootTitleFirst

; @routine C1:0014 SpriteDoorBlockCopy
; WHAT IT DOES: Door to the block copy that is steered by a small record.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: what the copy takes: a word, the record's offset and an offset beside it. Exit: nothing.
    %at($C10014, $C10014)
SpriteDoorBlockCopy:
    jsr.w BootUnpack
    rtl

; @routine C1:0018 SpriteDoorRestartSecond
; WHAT IT DOES: Door to the second of two restarts, which begin the program afresh.
; HOW: A jump. It differs from the first restart in the place in bank E0 where it goes on.
; WAITS: no.
; Entry: nothing. Exit: does not return in the original.
    %at($C10018, $C10018)
SpriteDoorRestartSecond:
    jml BootTitleSecond

; @routine C1:0020 ActorDoorScriptStart
; WHAT IT DOES: Door to the routine that starts an actor's script by the actor's kind.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: the kind, the actor's record. Exit: what the routine hands back.
    %at($C10020, $C10020)
ActorDoorScriptStart:
    jsr.w ActorScriptStart
    rtl

; @routine C1:0024 ActorDoorScriptInterrupt
; WHAT IT DOES: Door to the routine that makes an actor run a numbered script now and go on
; with its own afterwards.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: the script's number, the actor's record. Exit: what the routine hands back.
    %at($C10024, $C10024)
ActorDoorScriptInterrupt:
    jsr.w ActorScriptInterrupt
    rtl

; @routine C1:0028 ActorDoorScriptRun
; WHAT IT DOES: Door to the routine that runs an actor's script up to its next action.
; HOW: A near call and a far return. The overflow flag goes along because one script order
; looks at it by mistake.
; WAITS: no.
; Entry: the actor's record, the overflow flag. Exit: the actor's record in bank 7E.
    %at($C10028, $C10028)
ActorDoorScriptRun:
    jsr.w ActorScriptRun
    rtl

; @routine C1:0030 EffectDoorSetUp
; WHAT IT DOES: Door to the routine that sets up the effect kept at $7E:8436.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10030, $C10030)
EffectDoorSetUp:
    jsr.w EffectWanderersOpen
    rtl

; @routine C1:0034 EffectDoorUpdate
; WHAT IT DOES: Door to the routine that brings the effect kept at $7E:8436 up to date.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10034, $C10034)
EffectDoorUpdate:
    jsr.w EffectWanderersUpdate
    rtl

; @routine C1:0038 SpriteDoorRunParts
; WHAT IT DOES: Door to the routine that goes through the sprite parts of one actor.
; HOW: A near call and a far return.
; WAITS: no.
; Entry: the actor's record, of which the high byte counts. Exit: nothing.
    %at($C10038, $C10038)
SpriteDoorRunParts:
    jsr.w EffectRun
    rtl

; @routine C1:0040 SpriteWaitPadTwoR
; WHAT IT DOES: Stops everything until R is held on the second controller; nothing calls it.
; HOW: The byte at $0100 is $40 meanwhile and is put back afterwards. Each round lets an
; interrupt pass, counts a 16-bit register once round and reads the controller.
; WAITS: for an interrupt each round, and for R on the second controller.
; Entry: nothing. Exit: nothing.
    %at($C10040, $C10040)
SpriteWaitPadTwoR:
    phd
    php
    rep #$20
    sep #$20
    phb
    pha
    lda.b #$00
    pha
    plb
    pla
    rep #$10
    phx
    pha
    xba
    pha
    lda.w vertical_blank_jump
    xba
    lda.b #$40
    sta.w vertical_blank_jump
.L1:
    wai
    ldx.w #$0000
.L2:
    dex
    bne .L2
    lda.w JOY2H
    lda.w JOY2L
    and.b #$10
    beq .L1
    xba
    sta.w vertical_blank_jump
    pla
    xba
    plx
    pla
    plb
    plp
    pld
    rts
