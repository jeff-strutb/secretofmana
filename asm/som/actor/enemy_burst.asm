; The burst of dots when a great enemy is beaten: drawn dot by dot into a picture in bank 7F.

; @routine C2:3A9A EnemyBurstMake
; WHAT IT DOES: Turns a beaten enemy into the burst of dots.
; HOW: The enemy itself gets the empty animation 0, or $133 if bit 3 of its flags is set. Two actors are
; made: the one that shows the dots, at the enemy's place moved down by its $62, and the one that wipes the
; picture each frame.
; WAITS: no.
; Entry: self, the enemy's record. Exit: nothing.
    %at($C23A9A, $C23A77)
EnemyBurstMake:
    lda.w actor_look,x
    bit.w #$0008
    bne .L1
    lda.w #$0000
    jsr.w ActorSetAnimation
    bra .L2
.L1:
    lda.w #$0133
    jsr.w ActorSetAnimation
.L2:
    lda.w actor_map_x,x
    sta.b actor_scratch_1
    lda.w actor_map_y,x
    clc
    adc.w actor_burst_offset,x
    sta.b actor_scratch_2
    ldx.w #lo16(EnemyBurstUpdate)
    ldy.w #$2A21
    jsr.w ActorMake
    lda.b actor_scratch_1
    sta.w actor_map_x,x
    lda.b actor_scratch_2
    sta.w actor_map_y,x
    ldx.w #lo16(EnemyBurstWipeUpdate)
    ldy.w #$2100
    jsr.w ActorMake
    rts

; @routine C2:3ADB EnemyBurstUpdate
; WHAT IT DOES: The state routine of the actor that shows the dots.
; HOW: The state in $94 picks one of two routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when the burst is over.
    %at($C23ADB, $C23AB8)
EnemyBurstUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyBurstStateTable,x)

; @routine C2:3AE7 EnemyBurstStart
; WHAT IT DOES: First frame of the burst: its colours, its picture, its dots and its sound.
; HOW: The last two colours of the sprites' palettes become red and white. The word 1 at $0351 asks for the
; picture to be sent to video memory.
; WAITS: as the sound's handing over does.
; Entry: nothing. Exit: false, it goes on.
    %at($C23AE7, $C23AC4)
EnemyBurstStart:
    lda.w #$001F
    sta.w sprite_palette_last_row+28
    lda.w #$7FFF
    sta.w sprite_palette_last_row+30
    ldx.b actor_now
    lda.w #$EFB4
    sta.w actor_colour_order,x
    lda.w #$000F
    sta.w actor_palettes,x
    lda.w #$0001
    sta.w actor_in_use,x
    lda.w #$07FF
    sta.w actor_screen_y,x
    lda.w #$0001
    jsr.w ActorSetAnimation
    inc.w actor_state,x
    jsr.w EnemyBurstMakeDots
    lda.w #$0001
    sta.w burst_copy_wanted
    lda.w #$0015
    ldx.w #$000F
    jsr.w SoundActorEffect
    clc
    rts

; @routine C2:3B2A EnemyBurstFly
; WHAT IT DOES: One frame of the burst: moves every dot and draws it.
; HOW: Three dots fewer each frame, over 75 frames. A dot whose place across reaches 128 or whose place down
; reaches 64 is not drawn, and the place that went over is not written back.
; WAITS: no.
; Entry: nothing. Exit: true when the burst is over.
    %at($C23B2A, $C23B07)
EnemyBurstFly:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$004B
    bcc .L1
    sec
    rts
.L1:
    asl a
    asl a
    asl a
    sta.b setup_progress_low
    asl a
    clc
    adc.b setup_progress_low
    sta.b setup_progress_low
    lda.w #$2800
    sec
    sbc.b setup_progress_low
    sta.b setup_progress_low
    phb
    sep #$20
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.w #$2000
    sta.b setup_progress
.L2:
    ldy.b setup_progress
    lda.w burst_dot_speed_x,y
    clc
    adc.w burst_dot_x,y
    cmp.w #$8000
    bcs .L3
    sta.w burst_dot_x,y
    lda.w burst_dot_speed_y,y
    clc
    adc.w burst_dot_y,y
    cmp.w #$4000
    bcs .L3
    sta.w burst_dot_y,y
    sep #$20
    lda.w burst_dot_x+1,y
    rep #$20
    jsr.w EnemyBurstDrawDot
.L3:
    lda.b setup_progress
    clc
    adc.w #$0008
    sta.b setup_progress
    cmp.b setup_progress_low
    bcc .L2
    plb
    ldx.b actor_now
    lda.w #$0001
    sta.w burst_copy_wanted
    clc
    rts

; @routine C2:3B98 EnemyBurstMakeDots
; WHAT IT DOES: Puts the 256 dots at place 0, 0 and gives each a speed.
; HOW: A random angle gives a direction as two numbers, a second one a random length, which is made greater
; by $2C0; the direction times the length is the speed.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C23B98, $C23B75)
EnemyBurstMakeDots:
    lda.w #$2000
    sta.b setup_progress
.L1:
    lda.b word_zero
    jsr.w ActorRandom
    sta.b actor_scratch_1
    jsr.w ActorCosine
    sta.b actor_scratch_2
    lda.b actor_scratch_1
    jsr.w ActorSine
    sta.b actor_scratch_3
    lda.b word_zero
    jsr.w ActorRandom
    jsr.w ActorCosine
    sta.b multiply_a
    lda.w #$02C0
    sta.b multiply_b
    jsr.w ActorMultiplyWords
    lda.b product_low+1
    sta.b actor_scratch_1
    sta.b multiply_a
    lda.b actor_scratch_2
    sta.b multiply_b
    jsr.w ActorMultiplyWords
    lda.b product_low+1
    sta.b actor_scratch_2
    lda.b actor_scratch_1
    sta.b multiply_a
    lda.b actor_scratch_3
    sta.b multiply_b
    jsr.w ActorMultiplyWords
    lda.b product_low+1
    sta.b actor_scratch_3
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    ldy.b setup_progress
    lda.b word_zero
    sta.w burst_dot_x,y
    sta.w burst_dot_y,y
    lda.b actor_scratch_2
    sta.w burst_dot_speed_x,y
    lda.b actor_scratch_3
    sta.w burst_dot_speed_y,y
    plb
    lda.b setup_progress
    clc
    adc.w #$0008
    sta.b setup_progress
    cmp.w #$2800
    bcc .L1
    rts

; @routine C2:3C0E EnemyBurstDrawDot
; WHAT IT DOES: Draws one dot into the picture.
; HOW: Works out the tile and the row in it (32 bytes a tile, 16 tiles a row, two bytes for each half of the
; colour number) and sets the dot's bit in three of the row's four bytes; in the first one only for every
; other dot, so that half of the dots have colour 15 and half colour 14.
; WAITS: no.
; Entry: place, down in the upper byte and across in the lower; the dot's record in $021A. Exit: nothing.
    %at($C23C0E, $C23BEB)
EnemyBurstDrawDot:
    sta.b actor_scratch_1
    and.w #$FF00
    xba
    lsr a
    lsr a
    lsr a
    xba
    asl a
    sta.b actor_scratch_2
    lda.b actor_scratch_1
    and.w #$00FF
    lsr a
    lsr a
    lsr a
    xba
    lsr a
    lsr a
    lsr a
    clc
    adc.b actor_scratch_2
    sta.b actor_scratch_2
    lda.b actor_scratch_1+1
    and.w #$0007
    asl a
    clc
    adc.b actor_scratch_2
    adc.w #$6000
    sta.b actor_scratch_pointer
    sep #$30
    lda.b actor_scratch_1
    and.b #$07
    tax
    lda.l dot_bits,x
    sta.b actor_scratch_3
    lda.b setup_progress
    bit.b #$08
    beq .L1
    ldy.b #$00
    lda.b actor_scratch_3
    ora.b (actor_scratch_pointer),y
    sta.b (actor_scratch_pointer),y
.L1:
    ldy.b #$01
    lda.b actor_scratch_3
    ora.b (actor_scratch_pointer),y
    sta.b (actor_scratch_pointer),y
    ldy.b #$10
    lda.b actor_scratch_3
    ora.b (actor_scratch_pointer),y
    sta.b (actor_scratch_pointer),y
    ldy.b #$11
    lda.b actor_scratch_3
    ora.b (actor_scratch_pointer),y
    sta.b (actor_scratch_pointer),y
    rep #$30
    rts

; @routine C2:3C78 EnemyBurstWipeUpdate
; WHAT IT DOES: The state routine of the actor that wipes the burst's picture.
; HOW: The state in $94 picks one of two routines.
; WAITS: no.
; Entry: self, the actor's record. Exit: true when it is over.
    %at($C23C78, $C23C55)
EnemyBurstWipeUpdate:
    lda.w actor_state,x
    asl a
    tax
    jmp.w (EnemyBurstWipeStateTable,x)

; @routine C2:3C84 EnemyBurstWipeStart
; WHAT IT DOES: First frame of the wiping.
; HOW: Goes on to the next state and wipes at once.
; WAITS: no.
; Entry: nothing. Exit: true when it is over.
    %at($C23C84, $C23C61)
EnemyBurstWipeStart:
    ldx.b actor_now
    inc.w actor_state,x

; @routine C2:3C89 EnemyBurstWipe
; WHAT IT DOES: Clears the burst's picture each frame, so that the dots leave no trail.
; HOW: 8 KB of zeros at $7F:6000, from the last word to the first; after 84 frames it is over, 9 later than
; the burst.
; WAITS: no.
; Entry: nothing. Exit: true when it is over.
    %at($C23C89, $C23C66)
EnemyBurstWipe:
    ldx.b actor_now
    lda.w actor_frames,x
    cmp.w #$0054
    bcs .L2
    phb
    sep #$20
    lda.b #$7F
    pha
    plb
    rep #$20
    ldx.w #$1FFE
.L1:
    stz.w burst_picture,x
    dex
    dex
    bpl .L1
    plb
    clc
    rts
.L2:
    sec
    rts

; The jump table of EnemyBurstUpdate.
    %at($C23AE3, $C23AC0)
EnemyBurstStateTable:
    dw lo16(EnemyBurstStart)
    dw lo16(EnemyBurstFly)

; The jump table of EnemyBurstWipeUpdate.
    %at($C23C80, $C23C5D)
EnemyBurstWipeStateTable:
    dw lo16(EnemyBurstWipeStart)
    dw lo16(EnemyBurstWipe)
