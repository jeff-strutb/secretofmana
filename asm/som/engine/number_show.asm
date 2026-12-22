; Numbers over the heads of objects: their digits, their tiles and their colours.

; @routine C1:810E EffectNumberStart
; WHAT IT DOES: Puts a number over an object's head.
; HOW: Only when no effect or another number is running ($E060 is 0 or $40). In the first case the tiles
; of the digits are opened out first. Then the colours, three pieces of 16 by 16 dots beside each
; other ($E0D0 on: x, y, tile), the start of the swing (height $28, pace 8) and the list of tiles of the
; three digits are made. For a hero the health on the screen is written anew.
; WAITS: for a hero until the vertical blank interrupt has cleared bit 1 of $EC.
; Entry: the high byte of a, the object's record, y, the overflow flag; the number at $1E.
; Exit: junk in a and y, the record, the overflow flag of the last sum.
    %at($C1810E, $C1810E)
EffectNumberStart:
    stx.b object_now
    sep #$20
    lda.w object_effect,x
    beq .L1
    cmp.b #$40
    beq .L2
    rts
.L1:
    jsr.w EffectPictureDigits
.L2:
    ldx.b object_now
    jsr.w EffectColoursOfEffect
    rep #$10
    ldx.b object_now
    sep #$20
    lda.b #$03
    sta.w object_held_pieces,x
    lda.b #$40
    sta.w object_effect,x
    rep #$20
    lda.w object_body_list_made+2,x
    and.w #$3000
    ora.w object_held_tile,x
    sta.w object_held_list_made+2,x
    clc
    adc.w #$0002
    sta.w object_held_list_made+6,x
    clc
    adc.w #$0002
    bit.w #$0010
    beq .L3
    adc.w #$0010
.L3:
    sta.w object_held_list_made+10,x
    lda.w #$00F4
    sta.w object_held_list_made,x
    lda.w #$00FC
    sta.w object_held_list_made+4,x
    lda.w #$0004
    sta.w object_held_list_made+8,x
    stz.w object_free_x,x
    lda.w object_height,x
    and.w #$007F
    sta.w object_free_y,x
    lda.w #$2808
    sta.w object_free_speed_x,x
    stz.w object_free_pause,x
    jsr.w EffectNumberList
    cpx.w #$0600
    bcs .L4
    jsr.w ScreenHealthShow
.L4:
    rep #$10
    ldx.b object_now
    rts

; @routine C1:8425 EffectNumberList
; WHAT IT DOES: Lists the tiles of a number for sending to video memory.
; HOW: Takes the number apart, empties the list and writes the digits' addresses, hundreds first. The
; tiles lie in work RAM at $2800 plus eight times the record's offset, in three sets: the first, 64
; bytes a digit, for 200 and more; one $280 further for 50 to 199; one $500 further with small digits, 32
; bytes each, for less than 50. The signed overflow of the last sum goes back because callers hand it on.
; WAITS: no.
; Entry: the object's record; the number at $1E. Exit: the last value in a, the list's address, the flag.
    %at($C18425, $C18425)
EffectNumberList:
    jsr.w EffectNumberDigits
    jsr.w EffectTilesEmpty
    rep #$30
    txa
    asl a
    asl a
    asl a
    clc
    adc.w #$2800
    sta.b scratch_i
    lda.b work_o
    cmp.w #$0032
    bcs .L1
    bra .L6
.L1:
    cmp.w #$00C8
    bcs .L2
    lda.b scratch_i
    clc
    adc.w #$0280
    sta.b scratch_i
.L2:
    lda.b scratch_e
    bmi .L3
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b scratch_i
    sta.w scratch_a,y
    clc
    adc.w #$0020
    sta.w scratch_e,y
.L3:
    lda.b scratch_c
    bmi .L4
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b scratch_i
    sta.w scratch_i,y
    clc
    adc.w #$0020
    sta.w scratch_m,y
.L4:
    lda.b scratch_a
    bmi .L5
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b scratch_i
    sta.w work_a,y
    clc
    adc.w #$0020
    sta.w object_now,y
.L5:
    rts
.L6:
    lda.b scratch_i
    clc
    adc.w #$0500
    sta.b scratch_i
    lda.b scratch_e
    bmi .L7
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b scratch_i
    sta.w scratch_a,y
.L7:
    lda.b scratch_c
    bmi .L8
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b scratch_i
    sta.w scratch_i,y
.L8:
    lda.b scratch_a
    bmi .L9
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b scratch_i
    sta.w work_a,y
.L9:
    rts

; @routine C1:84C9 EffectNumberDigits
; WHAT IT DOES: Takes a number apart into up to three digits.
; HOW: Divides by ten with the hardware. $00 gets the units, $02 the tens, $04 the hundreds; a digit that
; is not there is $CB00. One digit alone goes to the middle place, and two digits are moved half
; a digit to the left. A number over 999 has a wrong first digit.
; WAITS: no.
; Entry: the object's record; the number at $1E. Exit: nothing.
    %at($C184C9, $C184C9)
EffectNumberDigits:
    rep #$20
    lda.w #$CB00
    sta.b scratch_c
    sta.b scratch_e
    lda.b work_o
    sta.l WRDIVL
    sep #$20
    jsr.w EffectNumberDivide
    sta.b scratch_a
    stz.b scratch_b
    lda.l RDDIVL
    beq EffectNumberOneDigit
    jsr.w EffectNumberDivideByte
    sta.b scratch_c
    stz.b scratch_d
    lda.l RDDIVL
    beq EffectNumberTwoDigits
    sta.b scratch_e
    stz.b scratch_f
    rts

; @routine C1:84F9 EffectNumberDivideByte
; WHAT IT DOES: Divides a byte by ten.
; HOW: Hands it to the divider with a high byte of 0 and goes on in EffectNumberDivide.
; WAITS: no.
; Entry: the byte. Exit: the remainder; the quotient is in the divider.
    %at($C184F9, $C184F9)
EffectNumberDivideByte:
    sta.l WRDIVL
    lda.b #$00
    sta.l WRDIVH

; @routine C1:8503 EffectNumberDivide
; WHAT IT DOES: Divides what is in the divider by ten.
; HOW: Writes the divisor and gives the hardware its sixteen cycles.
; WAITS: no.
; Entry: the number in WRDIVL and WRDIVH. Exit: the remainder; the quotient is in RDDIVL.
    %at($C18503, $C18503)
EffectNumberDivide:
    lda.b #$0A
    sta.l WRDIVB
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    lda.l RDMPYL
    rts

; @routine C1:8516 EffectNumberOneDigit
; WHAT IT DOES: Puts the only digit of a number into the middle place.
; HOW: The units go to the place of the tens and leave their own empty.
; WAITS: no.
; Entry: the digit at $00. Exit: nothing.
    %at($C18516, $C18516)
EffectNumberOneDigit:
    rep #$20
    lda.b scratch_a
    sta.b scratch_c
    lda.w #$CB00
    sta.b scratch_a
    rts

; @routine C1:8522 EffectNumberTwoDigits
; WHAT IT DOES: Centres a number of two digits.
; HOW: Moves the effect 4 dots to the left.
; WAITS: no.
; Entry: the object's record. Exit: nothing.
    %at($C18522, $C18522)
EffectNumberTwoDigits:
    rep #$20
    lda.w #$FFFC
    sta.w object_free_x,x
    rts

; @routine C1:852B EffectTilesEmpty
; WHAT IT DOES: Fills an object's list of tiles for held things and effects with empty tiles.
; HOW: Sixteen words of $CB00, one after the other.
; WAITS: no.
; Entry: the object's record. Exit: the list's address.
    %at($C1852B, $C1852B)
EffectTilesEmpty:
    rep #$20
    ldy.w object_held_tiles,x
    lda.w #$CB00
    sta.w scratch_a,y
    sta.w scratch_c,y
    sta.w scratch_e,y
    sta.w scratch_g,y
    sta.w scratch_i,y
    sta.w scratch_k,y
    sta.w scratch_m,y
    sta.w scratch_o,y
    sta.w work_a,y
    sta.w work_c,y
    sta.w object_now,y
    sta.w work_g,y
    sta.w work_i,y
    sta.w work_k,y
    sta.w work_m,y
    sta.w work_o,y
    rts

; @routine C1:8564 EffectNumberColours
; WHAT IT DOES: Picks this frame's colours of a number.
; HOW: Each number has eight rows of colours, $E04F being the first and the low bits choosing. In the
; first, slowest swings it is row 0 as a swing sets out, row 1 in the middle and row 2 from phase $80 on;
; later it is row 1. At rest it is row 1 as well until the time is under $A0, then rows 3 to 7 follow, one
; for every $20 of it.
; WAITS: no.
; Entry: the object's record. Exit: y as EffectColoursLoad leaves it.
    %at($C18564, $C18564)
EffectNumberColours:
    sep #$20
    lda.w object_free_pause_left,x
    beq .L1
    cmp.b #$E0
    bcs .L2
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    eor.b #$07
    cmp.b #$03
    bcs .L4
    bcc .L2
.L1:
    lda.w object_free_speed_x,x
    cmp.b #$08
    bne .L2
    lda.w object_free_pause,x
    cmp.b #$80
    bcs .L3
    cmp.b #$30
    bcs .L2
    lda.b #$00
    bra .L4
.L2:
    lda.b #$01
    bra .L4
.L3:
    lda.b #$02
.L4:
    ora.w object_effect_colours,x
