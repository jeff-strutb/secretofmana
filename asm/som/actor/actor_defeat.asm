; The end of a big enemy: it flashes, bursts, is gone, and what follows is started.

; @routine C2:0AFD EnemyDefeatBegin
; WHAT IT DOES: First state of a beaten big enemy: waits until it is free of all else, then starts its end.
; HOW: The byte at $60 and the word at $4C of the record must both be 0; then the next state comes.
; WAITS: no.
; Entry: nothing. Exit: a leftover, and always false: the actor stays in play.
    %at($C20AFD, $C20AFD)
EnemyDefeatBegin:
    ldx.b actor_now
    lda.w actor_effect,x
    and.w #$00FF
    bne .L1
    lda.w actor_end_routines,x
    bne .L1
    inc.w actor_state,x
    jsr.w EnemyDefeatFlash
.L1:
    clc
    rts

; @routine C2:0B14 EnemyDefeatFlash
; WHAT IT DOES: Starts the end of a beaten big enemy: its colours change, a picture is unpacked and a
; message is asked for.
; HOW: $60 of the record becomes $20 and the frame count starts again. Up to four rows of colours, named at
; $18 with 0 as the end, get palette $49. Then picture $27 is unpacked into work RAM, and
; message $8B00 asked for.
; WAITS: no.
; Entry: self, the actor's record. Exit: a leftover of the message.
    %at($C20B14, $C20B14)
EnemyDefeatFlash:
    sep #$20
    lda.b #$20
    sta.w actor_effect,x
    rep #$20
    stz.w actor_frames,x
    ldy.w #$0000
.L1:
    lda.w actor_palettes,x
    and.w #$00FF
    beq .L2
    phx
    phy
    tax
    lda.w #$0049
    jsr.w EffectColorsSet
    ply
    plx
    inx
    iny
    cpy.w #$0004
    bcc .L1
.L2:
    lda.w #$0027
    jsr.w ActorUnpackToRam
    lda.w #$8B00
    jsr.w ActorAskForMessage
    jsr.w EnemyDefeatNothing
    ldx.b actor_now
    rts

; @routine C2:0B4F EnemyDefeatNothing
; WHAT IT DOES: Nothing.
; HOW: A bare return where something was once called.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20B4F, $C20B4F)
EnemyDefeatNothing:
    rts

; @routine C2:0B50 EnemyDefeatVanish
; WHAT IT DOES: Last state of a beaten big enemy: it turns into a burst, and its event is started.
; HOW: In frame 8 the burst is made; the colours go round for 128 frames. Then it waits until bit 7 is set
; in none of $D9 to $DB and bit 5 of $1D04 is clear, and starts the event at $72 of the record, if any.
; WAITS: no.
; Entry: nothing. Exit: true when the actor is done with.
    %at($C20B50, $C20B50)
EnemyDefeatVanish:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0080
    bcs .L2
    cmp.w #$0008
    bne .L1
    jsr.w EnemyBurstMake
.L1:
    jsr.w ActorTurnRowColours
    clc
    rts
.L2:
    lda.w player_hero_bits
    ora.w player_hero_bits+1
    ora.w player_hero_bits+2
    bit.w #$0080
    bne .L4
    lda.w text_status
    bit.w #$0020
    bne .L4
    ldx.b actor_now
    lda.w actor_end_event,x
    beq .L3
if !JP == 0
    jsr.w EnemyStartEvent
else
    jsl low(EventDoorStart)
endif
.L3:
    sec
    rts
.L4:
    clc
    rts

; @routine C2:0B8B EnemyDefeatSparks
; WHAT IT DOES: Second state of a beaten big enemy: flashes break out all over it.
; HOW: In frame 24 event $07F8 is started and bank C0 settles the fight. Until frame 52 a flash is made every
; fourth frame while the colours go round. Then the shadow goes, message $8A00 is asked for and the next
; state comes.
; WAITS: no.
; Entry: nothing. Exit: always false: the actor stays in play.
    %at($C20B8B, $C20B8C)
EnemyDefeatSparks:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0018
    bne .L1
    lda.w #$07F8
if !JP == 0
    jsr.w EnemyStartEvent
else
    jsl low(EventDoorStart)
endif
    ldx.b actor_now
    jsl StatusDoorActorEnd
    ldx.b actor_now
    lda.w actor_frames,x
.L1:
    cmp.w #$0034
    bcs .L3
    and.w #$0003
    bne .L2
    jsr.w EnemyDefeatMakeFlash
.L2:
    jsr.w ActorTurnRowColours
    clc
    rts
.L3:
    stz.w actor_shadow_size,x
    inc.w actor_state,x
    stz.w actor_frames,x
    lda.w #$8A00
    jsr.w ActorAskForMessage
    clc
    rts

; @routine C2:0BC9 EnemyDefeatRunOwn
; WHAT IT DOES: Runs the routine an enemy has of its own for the moment it vanishes.
; HOW: Jumps through the address given, put at $020C.
; WAITS: as that routine does.
; Entry: routine, its address; self, the actor's record. Exit: the record as that routine leaves it.
    %at($C20BC9, $C20BCB)
EnemyDefeatRunOwn:
    sta.b actor_scratch_pointer
    jmp.w (actor_scratch_pointer)

; @routine C2:0BCE EnemyDefeatVanishOwn
; WHAT IT DOES: Last state of a beaten enemy that may have a routine of its own for the moment it vanishes.
; HOW: As the plain last state; in frame 8 the routine at $78 of the record, if any, is run before the
; burst is made.
; WAITS: no.
; Entry: nothing. Exit: true when the actor is done with.
    %at($C20BCE, $C20BD0)
EnemyDefeatVanishOwn:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0080
    bcs .L3
    cmp.w #$0008
    bne .L2
    lda.w actor_vanish_routine,x
    beq .L1
    jsr.w EnemyDefeatRunOwn
.L1:
    jsr.w EnemyBurstMake
.L2:
    jsr.w ActorTurnRowColours
    clc
    rts
.L3:
    lda.w player_hero_bits
    ora.w player_hero_bits+1
    ora.w player_hero_bits+2
    bit.w #$0080
    bne .L5
    lda.w text_status
    bit.w #$0020
    bne .L5
    ldx.b actor_now
    lda.w actor_end_event,x
    beq .L4
if !JP == 0
    jsr.w EnemyStartEvent
else
    jsl low(EventDoorStart)
endif
.L4:
    sec
    rts
.L5:
    clc
if !JP == 0
    rts
else
    rts
endif

if !JP == 0
; @routine C2:0C11 EnemyStartEvent
; WHAT IT DOES: Starts the event that goes with a big enemy's end.
; HOW: Marks a player's byte first, which the Japanese version does not.
; WAITS: as the event's start does.
; Entry: event, its number. Exit: nothing.
    %at($C20C11, $C20C11)
EnemyStartEvent:
    pha
    jsr.w EnemyMarkFirstPlayer
    pla
    jsl low(EventDoorStart)
    rts
endif

if !JP == 0
; @routine C2:0C1B EnemyMarkFirstPlayer
; WHAT IT DOES: Sets bit 7 for the first of the three players who has a character.
; HOW: Looks through $D9 to $DB for the first byte that is not 0.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20C1B, $C20C1B)
EnemyMarkFirstPlayer:
    sep #$30
    ldx.b #$00
.L1:
    lda.w player_hero_bits,x
    beq .L2
    ora.b #$80
    sta.w player_hero_bits,x
    bra .L3
.L2:
    inx
    cpx.b #$03
    bcc .L1
.L3:
    rep #$30
    rts
endif

; @routine C2:0C33 EnemyDefeatMakeFlash
; WHAT IT DOES: Makes one flash on a beaten enemy, colours included.
; HOW: Palette $48 goes to row 15, then the flash itself is made.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20C33, $C20C14)
EnemyDefeatMakeFlash:
    lda.w #$0048
    ldx.w #$000F
    jsr.w EffectColorsSet

; @routine C2:0C3C ActorMakeFlashNear
; WHAT IT DOES: Makes a flash at a random place on the running actor.
; HOW: Two random numbers up to 64 go to $0299 and $029B. The place is up to 32 dots to either side and up
; to 64 dots above the actor's. The US version leaves it at that when there is no room for one more actor;
; the Japanese does not look and writes the place to $0034 and $003B, over other variables.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20C3C, $C20C1D)
ActorMakeFlashNear:
    lda.w #$0040
    jsr.w ActorRandom
    sta.b actor_scratch_3
    lda.w #$0040
    jsr.w ActorRandom
    sta.b actor_scratch_4
    ldx.b actor_now
    lda.w actor_map_x,x
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    sta.b actor_scratch_2
    lda.w actor_look,x
    and.w #$0003
    ora.w #$A920
    tay
    ldx.w #lo16(ActorFlashUpdate)
    jsr.w ActorMake
if !JP == 0
    bcs .L1
endif
    lda.b actor_scratch_3
    sec
    sbc.w #$0020
    eor.w #$FFFF
    inc a
    clc
    adc.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_4
    sec
    sbc.w #$0040
    clc
    adc.b actor_scratch_2
    sta.w actor_map_y,x
.L1:
    ldx.b actor_now
    rts

; @routine C2:0C89 ActorTurnRowColours
; WHAT IT DOES: Moves the colours of the running actor round by one place.
; HOW: The rows are named at $18 of the record, 0 as the end. In the palette copy at $0600 the colours 2
; to 15 of each row move up by one and the last comes to the place of the first of them.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20C89, $C20C68)
ActorTurnRowColours:
    ldx.b actor_now
.L1:
    lda.w actor_palettes,x
    and.w #$00FF
    beq .L3
    phx
    xba
    lsr a
    lsr a
    lsr a
    sta.b setup_progress
    clc
    adc.w #$001E
    adc.w #$0600
    sta.b actor_scratch_pointer
    lda.b setup_progress
    clc
    adc.w #$0004
    adc.w #$0600
    sta.b colour_row_first_at
    lda.b (actor_scratch_pointer)
    sta.b actor_scratch_1
    lda.b setup_progress
    clc
    adc.w #$001C
    tax
    lda.b setup_progress
    clc
    adc.w #$001E
    tay
    lda.b setup_progress
    clc
    adc.w #$0004
    sta.b setup_progress
.L2:
    lda.w screen_palettes,x
    sta.w screen_palettes,y
    txy
    dex
    dex
    cpy.b setup_progress
    bne .L2
    lda.b actor_scratch_1
    sta.b (colour_row_first_at)
    plx
    inx
    bra .L1
.L3:
    ldx.b actor_now
    rts

if !JP == 0
; @routine C2:0CE0 ActorSetPictureC7
; WHAT IT DOES: Writes $C7 to $A2 of an actor's record.
; HOW: One byte.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C20CE0, $C20CE0)
ActorSetPictureC7:
    sep #$20
    lda.b #$C7
    sta.w actor_picture+2,x
    rep #$20
    rts
endif
