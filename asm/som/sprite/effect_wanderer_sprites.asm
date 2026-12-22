; The sprites that drift over the screen in a changing wind.
; 
; Their record, $112 bytes:
; +0 24 wanderers of 10 bytes: +0 the sprite, +2 line, a fraction and a word,
; +5 place across, the same, +8 which of the three winds carries it
; +$F0 three winds of 6 bytes: speed down and speed across, 24 bits each with a fraction
; +$102 the last gust: byte 0 down, byte 3 across
; +$108 how many wanderers there are   +$10A which is sent out next
; +$10C frames until then   +$10E frames from one to the next
; +$110 frames until the next gust

; @routine D3:F4F1 EffectWanderersMake
; WHAT IT DOES: Makes the record of the wandering sprites.
; HOW: Takes $112 cleared bytes. Sprites are handed out from the last to the first, so it takes
; 40 and forgets them, to get the 24 at the front for the wanderers. None is sent out yet, and
; the first gust is due in a frame.
; WAITS: no.
; Entry: A, not used. Exit: the record.
    %at($D3F4F1, $D3F4F1)
EffectWanderersMake:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    lda.b 5,s
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    ldx.w #$0112
    lda.w #$0000
    jsl EffectDoorMemoryTake
    stx.b fp+3
    lda.w #$FFFF
    sta.w wanderer_wait,x
    lda.w #$0001
    sta.w wanderer_gust_wait,x
    stx.b fp+5
    lda.w #$0028
    sta.b fp+1
.L1:
    lda.w #$000F
    jsl EffectDoorSpriteTake
    dec.b fp+1
    bne .L1
    lda.w #$0018
    sta.b fp+1
.L2:
    lda.w #$000F
    jsl EffectDoorSpriteTake
    lda.w #$0000
    sta.w record_head,x
    txa
    ldx.b fp+5
    sta.w record_head,x
    clc
    txa
    adc.w #$000A
    tax
    stx.b fp+5
    dec.b fp+1
    bne .L2
    ldx.b fp+3
    plb
    sta.b 5,s
    tsc
    clc
    adc.w #$0004
    tcs
    pla
    plp
    pld
    rtl

; @routine D3:F567 EffectWindPush
; WHAT IT DOES: Adds a gust to one wind.
; HOW: Down, 1 dot and the gust's fraction; when the sum runs over, its whole part is set to 0,
; so a wind that blew up now blows down. Across, up to half a dot to either side.
; WAITS: no.
; Entry: the wind, the gust. Exit: nothing.
    %at($D3F567, $D3F567)
EffectWindPush:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    sep #$20
    lda.b #$01
    sta.b fp+4
    lda.w record_head,y
    sta.b fp+3
    rep #$20
    lda.w record_head,x
    clc
    adc.b fp+3
    sta.w record_head,x
    sep #$20
    bcc .L1
    stz.w record_head+2,x
.L1:
    lda.w record_head+3,y
    sta.b fp+1
    stz.b fp+2
    bit.b #$80
    beq .L2
    dec.b fp+2
.L2:
    rep #$20
    lda.w record_head+3,x
    clc
    adc.b fp+1
    sta.w record_head+3,x
    sep #$20
    lda.w record_head+5,x
    adc.b fp+2
    sta.w record_head+5,x
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine D3:F5B8 EffectWindSlow
; WHAT IT DOES: Slows one wind down, the more the faster it blows.
; HOW: Its strength is taken as half of the larger speed and a quarter of the smaller. That times
; the factor, divided by 64, is how many 128ths of both speeds are lost. The multiplier of the
; screen hardware works these out. Original bug: what is kept is cut to 7 bits, so when the
; loss comes to 0, nothing is kept in place of everything, and the wind dies down at once.
; WAITS: no.
; Entry: the factor in A's low byte, the wind. Exit: nothing.
    %at($D3F5B8, $D3F5B8)
EffectWindSlow:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0008
    tcd
    tcs
    lda.b 9,s
    and.w #$00FF
    sta.b fp+9
    lda.w record_head+3,x
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b fp+1
    lda.w record_head,x
    bpl .L2
    eor.w #$FFFF
    inc a
.L2:
    sta.b fp+3
    cmp.b fp+1
    bcs .L3
    sta.b fp+7
    lda.b fp+1
    sta.b fp+5
    bra .L4
.L3:
    sta.b fp+5
    lda.b fp+1
    sta.b fp+7
.L4:
    lda.b fp+7
    lsr a
    clc
    adc.b fp+5
    lsr a
    sep #$20
    sta.l M7A
    xba
    sta.l M7A
    lda.b fp+9
    sta.l M7B
    sta.l M7B
    rep #$20
    lda.l MPYL
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    eor.w #$FFFF
    inc a
    and.w #$007F
    sta.b fp+9
    lda.w record_head+3,x
    asl a
    sep #$20
    sta.l M7A
    xba
    sta.l M7A
    lda.b fp+9
    sta.l M7B
    sta.l M7B
    rep #$20
    lda.l MPYL
    lda.l MPYM
    bne .L5
    stz.w record_head+4,x
.L5:
    sta.w record_head+3,x
    lda.w record_head,x
    asl a
    sep #$20
    sta.l M7A
    xba
    sta.l M7A
    lda.b fp+9
    sta.l M7B
    sta.l M7B
    rep #$20
    lda.l MPYL
    lda.l MPYM
    bne .L6
    stz.w record_head+1,x
.L6:
    sta.w record_head,x
    tsc
    clc
    adc.w #$000A
    tcs
    plp
    pld
    rts

; @routine D3:F683 EffectWandererMove
; WHAT IT DOES: Moves one wanderer by its wind's speed and draws it.
; HOW: Two sums of 24 bits; the whole parts go into the sprite's record.
; WAITS: no.
; Entry: the wanderer, its wind. Exit: nothing.
    %at($D3F683, $D3F683)
EffectWandererMove:
    phd
    php
    rep #$20
    sep #$20
    lda.w record_head+3,y
    clc
    adc.w record_head+5,x
    sta.w record_head+5,x
    rep #$20
    lda.w record_head+4,y
    adc.w record_head+6,x
    sta.w record_head+6,x
    sep #$20
    lda.w record_head,y
    clc
    adc.w record_head+2,x
    sta.w record_head+2,x
    rep #$20
    lda.w record_head+1,y
    adc.w record_head+3,x
    sta.w record_head+3,x
    ldy.w record_head,x
    sta.w record_head+2,y
    lda.w record_head+6,x
    sta.w record_head+4,y
    tyx
    jsl EffectDoorSpriteShow
    plp
    pld
    rts

; @routine D3:F6C9 EffectWindsChange
; WHAT IT DOES: Changes the three winds now and then.
; HOW: Every 1 to 16 frames a random gust pushes all three alike; then each is slowed by a
; factor of its own, 5, 4 and 3, so the winds differ in strength.
; WAITS: no.
; Entry: the record of the wanderers. Exit: nothing.
    %at($D3F6C9, $D3F6C9)
EffectWindsChange:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    sep #$20
    dec.w wanderer_gust_wait,x
    bne .L3
    stx.b fp+3
    lda.b #$10
    jsl EffectDoorRandomBelow
    ldx.b fp+3
    inc a
    sta.w wanderer_gust_wait,x
    lda.b #$00
    jsl EffectDoorRandomBelow
    ldx.b fp+3
    sta.w wanderer_gust_across,x
    lda.b #$00
    jsl EffectDoorRandomBelow
    ldx.b fp+3
    sta.w vertical_blank_jump+2,x
    txy
    rep #$20
    clc
    tya
    adc.w #$0102
    tay
    clc
    txa
    adc.w #$00F0
    tax
    lda.w #$0003
    sta.b fp+1
.L1:
    jsr.w EffectWindPush
    clc
    txa
    adc.w #$0006
    tax
    dec.b fp+1
    bne .L1
    ldx.b fp+3
    clc
    txa
    adc.w #$00F0
    tax
    lda.w #$0003
    sta.b fp+1
.L2:
    lda.b fp+1
    inc a
    inc a
    jsr.w EffectWindSlow
    clc
    txa
    adc.w #$0006
    tax
    dec.b fp+1
    bne .L2
.L3:
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine D3:F747 EffectWandererSend
; WHAT IT DOES: Sends a wanderer out from above the screen.
; HOW: Line -16 and a random place across. One of four pictures, tiles $144 to $14A; the first
; three each have their own wind, the fourth takes one by chance.
; WAITS: no.
; Entry: the wanderer. Exit: nothing.
    %at($D3F747, $D3F747)
EffectWandererSend:
    phd
    php
    rep #$30
    phb
    pha
    tsc
    tcd
    pla
    phx
    sep #$20
    stx.b fp+1
    lda.b #$FF
    sta.w record_head+4,x
    rep #$20
    lda.w #$F000
    sta.w record_head+2,x
    lda.w #$0000
    jsl EffectDoorRandomBelow
    ldx.b fp+1
    sta.w record_head+6,x
    lda.w #$0004
    jsl EffectDoorRandomBelow
    pha
    asl a
    clc
    adc.w #$0144
    ldx.b fp+1
    ldy.w record_head,x
    sta.w record_head+6,y
    pla
    cmp.w #$0003
    bcc .L1
    lda.w #$0003
    jsl EffectDoorRandomBelow
    ldx.b fp+1
.L1:
    sta.w record_head+8,x
    sep #$20
    sta.b 3,s
    pla
    pla
    pla
    plp
    pld
    rts

; @routine D3:F79F EffectWanderersStep
; WHAT IT DOES: Moves the wandering sprites on by a frame.
; HOW: When the wait has run out, one more is sent out, up to 24; then the one that has been
; under way longest starts again from above. The winds change, and every wanderer goes with
; its own.
; WAITS: no.
; Entry: the record of the wanderers. Exit: nothing.
    %at($D3F79F, $D3F79F)
EffectWanderersStep:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0008
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    stx.b fp+3
    dec.w wanderer_wait,x
    bne .L3
    lda.w wanderer_interval,x
    sta.w wanderer_wait,x
    lda.w wanderer_count,x
    cmp.w #$0018
    bcs .L1
    inc a
    sta.w wanderer_count,x
.L1:
    lda.w wanderer_next,x
    cmp.w wanderer_count,x
    bcc .L2
    lda.w #$0000
    sta.w wanderer_next,x
.L2:
    sep #$20
    xba
    lda.b #$0A
    rep #$20
    sta.l WRMPYA
    pha
    pla
    lda.l RDMPYL
    clc
    adc.b fp+3
    tax
    jsr.w EffectWandererSend
    ldx.b fp+3
    inc.w wanderer_next,x
.L3:
    jsr.w EffectWindsChange
    ldx.b fp+3
    txa
    clc
    adc.w #$00F0
    sta.b fp+7
    lda.w wanderer_count,x
    beq .L5
    sta.b fp+1
.L4:
    stx.b fp+5
    lda.w record_head+8,x
    asl a
    clc
    adc.w record_head+8,x
    asl a
    clc
    adc.b fp+7
    tay
    jsr.w EffectWandererMove
    lda.b fp+5
    clc
    adc.w #$000A
    tax
    dec.b fp+1
    bne .L4
.L5:
    plb
    tsc
    clc
    adc.w #$0008
    tcs
    plp
    pld
    rtl
