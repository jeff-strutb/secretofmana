; When two characters exchange what they wear or hold, the two icons hop from one to the other.
; Each flight has 16 bytes, at $1832 and at $1842: 0 column, 1 line, 2 height, 3 speed upwards in eighths
; of a dot, 4 step across, 6 fraction of the column, 8 step down, 10 fraction of the line, 12 the sprite.

; @routine D0:DCBE RingSwapFly
; WHAT IT DOES: Shows the two icons of an exchange hopping across, if there was one.
; HOW: Only when the menu's result is 2 and bit 5 of $1804 is set. A sound at the start and one at the
; end; the flights are moved once a frame until one of them has landed.
; WAITS: for the vertical blank, until the flight is over.
; Entry: a word of which the high byte is handed on, a value handed on. Exit: what the last frame leaves.
    %at($D0DCBE, $D0DCBB)
RingSwapFly:
    php
    rep #$30
    sep #$20
    lda.w menu_action
    cmp.b #$02
    bne .L2
    lda.b #$20
    bit.w ring_end_flags
    beq .L2
    jsr.w RingSwapStart
    jsl RingSoundEndIn
.L1:
    jsl RingFrameFar
    jsr.w RingSwapMoveBoth
    sep #$30
    lda.w ring_stays_open
    beq .L1
    jsl RingWaitFrameFar
    jsl RingSoundEndOut
.L2:
    plp
    rtl

; @routine D0:DCF0 RingSwapStart
; WHAT IT DOES: Sets up the two flights of an exchange.
; HOW: Each starts at its wearer; the way across and the way down between the two are cut into steps, the
; same for both flights but for the sign. The sprites are those of the two entries picked.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D0DCF0, $D0DCED)
RingSwapStart:
    rep #$30
    stz.w ring_stays_open
    sep #$20
    ldx.w swap_first_record
    ldy.w #$1832
    jsr.w RingSwapFrom
    ldx.w swap_second_record
    ldy.w #$1842
    jsr.w RingSwapFrom
    ldx.w #$1832
    lda.w target_kind
    sta.w ring_scratch_word+1
    lda.w ring_sprite_next
    jsr.w RingSwapStep
    ldx.w #$1836
    lda.w spell_cost
    sta.w ring_scratch_word+1
    lda.w ring_sprite_next+1
    jsr.w RingSwapStep
    rep #$30
    ldx.w #$1832
    lda.w first_pick
    jsr.w RingSwapSprite
    ldx.w #$1842
    lda.w ring_entry

; @routine D0:DD38 RingSwapSprite
; WHAT IT DOES: Notes which sprite a flight moves.
; HOW: The icons' sprites begin at $0848, four bytes for each entry of the ring.
; WAITS: no.
; Entry: the entry of the ring, the flight. Exit: nothing.
    %at($D0DD38, $D0DD35)
RingSwapSprite:
    and.w #$00FF
    asl a
    asl a
    clc
    adc.w #$0848
    sta.b at_pointer+12,x
    rts

; @routine D0:DD44 RingSwapStep
; WHAT IT DOES: Works out the step a frame between two columns, or two lines, for both flights.
; HOW: The distance in 256ths divided by $33, the 51 frames of a hop; the first flight gets it towards the
; other place, the second one the other way. The fractions start at 0. For the lines the caller gives the
; flight plus 4.
; WAITS: no.
; Entry: where the first one starts, the first flight; $1821 has where the second one starts. Exit:
; nothing.
    %at($D0DD44, $D0DD41)
RingSwapStep:
    sep #$20
    php
    sta.w ring_scratch_word
    ldy.w #$FFFF
    sec
    sbc.w ring_scratch_word+1
    bcs .L1
    lda.w ring_scratch_word+1
    sec
    sbc.w ring_scratch_word
    ldy.w #$0001
.L1:
    rep #$20
    xba
    and.w #$FF00
    phy
    tay
    php
    sep #$20
    lda.b #$33
    jsl RingDivide
    rep #$20
    lda.w RDDIVL
    plp
    ply
    cpy.w #$FFFF
    bne .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b at_pointer+4,x
    eor.w #$FFFF
    inc a
    sta.b at_pointer+20,x
    lda.w #$0000
    sta.b at_pointer+6,x
    sta.b at_pointer+22,x
    plp
    rts

; @routine D0:DD8F RingSwapFrom
; WHAT IT DOES: Puts a flight at its start, above a character.
; HOW: The place on the screen from the character's record, on the ground, with speed $50 upwards.
; WAITS: no.
; Entry: the place of the record, the flight. Exit: nothing.
    %at($D0DD8F, $D0DD8C)
RingSwapFrom:
    sep #$20
    lda.l object_screen_x,x
    sec
    sbc.b #$08
    sta.w at_pointer,y
    lda.l object_screen_y,x
    sec
    sbc.b #$18
    sta.w at_pointer+1,y
    lda.b #$00
    sta.w at_pointer+2,y
    lda.b #$50
    sta.w at_pointer+3,y
    rts

; @routine D0:DDB0 RingSwapMoveBoth
; WHAT IT DOES: Moves both flights on by a frame.
; HOW: The first, then the second.
; WAITS: no.
; Entry: nothing. Exit: what the second one leaves.
    %at($D0DDB0, $D0DDAD)
RingSwapMoveBoth:
    rep #$30
    ldx.w #$1832
    jsr.w RingSwapMove
    rep #$30
    ldx.w #$1842

; @routine D0:DDBD RingSwapMove
; WHAT IT DOES: Moves one flying icon on by a frame.
; HOW: The speed upwards falls by 3 a frame and changes the height by an eighth of it. Once the height is
; below the ground the flight counts as landed at $1826 and its sprite goes off the screen. Else line and
; column go on by their steps, and the sprite is shown at the line less the height, or off the screen
; where that is above its top.
; WAITS: no.
; Entry: the flight. Exit: a word of which only the high byte means anything, the low byte of the
; sprite's address.
    %at($D0DDBD, $D0DDBA)
RingSwapMove:
    lda.b at_pointer+12,x
    tay
    sep #$20
    lda.b at_pointer+3,x
    sec
    sbc.b #$03
    sta.b at_pointer+3,x
    lsr a
    lsr a
    lsr a
    bit.b #$10
    beq .L1
    ora.b #$E0
.L1:
    clc
    adc.b at_pointer+2,x
    sta.b at_pointer+2,x
    cmp.b #$E8
    bcs .L3
    eor.b #$FF
    inc a
    pha
    rep #$20
    lda.b at_pointer+10,x
    clc
    adc.b at_pointer+8,x
    sep #$20
    sta.b at_pointer+10,x
    xba
    clc
    adc.b at_pointer+1,x
    sta.b at_pointer+1,x
    clc
    adc.b 1,s
    sta.b 1,s
    pla
    cmp.b #$F0
    bcc .L2
    lda.b #$E8
.L2:
    xba
    rep #$20
    and.w #$FF00
    pha
    lda.b at_pointer+6,x
    clc
    adc.b at_pointer+4,x
    sep #$20
    sta.b at_pointer+6,x
    xba
    clc
    adc.b at_pointer,x
    sta.b at_pointer,x
    rep #$20
    and.w #$00FF
    ora.b 1,s
    sta.w at_pointer,y
    pla
    rts
.L3:
    sep #$20
    inc.w ring_stays_open
    lda.b #$E8
    sta.w at_pointer+1,y
    rts
