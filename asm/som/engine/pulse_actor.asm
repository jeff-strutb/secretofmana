; An actor that only lets a colour pulse; the Japanese version has it at another place.

if !JP == 0
; @routine C2:D3F9 EnemyPulseOtherUpdate
; WHAT IT DOES: Runs another actor with a pulsing colour, for other palettes.
; HOW: Its state picks one of three routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the actor is to go, here never.
    %at($C2D3F9, $C2D3F9)
EnemyPulseOtherUpdate:
    lda.w flight_mist_to,x
    asl a
    tax
    jmp.w (EnemyPulseOtherStateTable,x)
endif

if !JP == 0
; @routine C2:D407 EnemyPulseOtherStart
; WHAT IT DOES: First frame of that actor.
; HOW: Next state, frame count 0.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C2D407, $C2D407)
EnemyPulseOtherStart:
    ldx.b actor_now
    inc.w flight_mist_to,x
    stz.w picture_part_to_or_heading,x
    clc
    rts
endif

if !JP == 0
; @routine C2:D411 EnemyPulseOtherForth
; WHAT IT DOES: Sends the pulsing colour one way.
; HOW: Six frames after the last change a fade of three steps starts for colour 15 of row 13, towards
; palette $19; then comes the state for the way back.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C2D411, $C2D411)
EnemyPulseOtherForth:
    ldx.b actor_now
    lda.w picture_part_to_or_heading,x
    cmp.w #$0006
    bne .L1
    lda.w #$0003
    ldx.w #$0019
    ldy.w #$8F0D
    jsr.w EffectFadeStart
    ldx.b actor_now
    inc.w flight_mist_to,x
    stz.w picture_part_to_or_heading,x
.L1:
    clc
    rts
endif

if !JP == 0
; @routine C2:D431 EnemyPulseOtherBack
; WHAT IT DOES: Sends the pulsing colour the other way.
; HOW: As the way forth, towards palette $16, and back to the state before.
; WAITS: no.
; Entry: nothing. Exit: false, the actor stays.
    %at($C2D431, $C2D431)
EnemyPulseOtherBack:
    ldx.b actor_now
    lda.w picture_part_to_or_heading,x
    cmp.w #$0006
    bne .L1
    lda.w #$0003
    ldx.w #$0016
    ldy.w #$8F0D
    jsr.w EffectFadeStart
    ldx.b actor_now
    dec.w flight_mist_to,x
    stz.w picture_part_to_or_heading,x
.L1:
    clc
    rts
endif

; The jump table of EnemyPulseOtherUpdate.
if !JP == 0
    %at($C2D401, $C2D401)
EnemyPulseOtherStateTable:
    dw lo16(EnemyPulseOtherStart)
    dw lo16(EnemyPulseOtherForth)
    dw lo16(EnemyPulseOtherBack)
endif
