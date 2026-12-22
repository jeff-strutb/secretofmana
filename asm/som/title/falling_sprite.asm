; A thread with one small sprite that falls down and to the left, growing and shrinking.

; @routine E0:B312 TitleFallerThread
; WHAT IT DOES: The thread of one falling sprite: makes it, lets it fall, gives it back.
; HOW: One call after the other. Nothing found starts this thread.
; WAITS: for frames, as many as the sprite lives.
; Entry: X, not used. Exit: nothing.
    %title_at($E0B312, $E0B312)
TitleFallerThread:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    jsr.w TitleFallerInit
    stx.b fp+1
    jsr.w TitleFallerFall
    ldx.b fp+1
    jsr.w TitleFallerGive
    plb
    pla
    pla
    plp
    pld
    rtl

; @routine E0:B333 TitleFallerThreadEnd
; WHAT IT DOES: What the falling sprite's thread does when it is ended: nothing.
; HOW: The original only saves and restores registers.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0B333, $E0B333)
TitleFallerThreadEnd:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    plb
    plp
    pld
    rtl

; @routine E0:B342 TitleFallerInit
; WHAT IT DOES: Makes the falling sprite at a chance place.
; HOW: It starts on one of the 48 lines from 56 on and one of the 112 columns from 128 on, with palette 0
; and the tile's bit 8 clear. How long it keeps its full size, 1 to 16 frames, is up to chance too. The byte
; 8 written for the palette has its low three bits 0. If the routine that takes a sprite drops its caller,
; this one ends too.
; WAITS: no.
; Entry: nothing. Exit: the address of what the thread keeps, in bank 7F.
    %title_at($E0B342, $E0B342)
TitleFallerInit:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    sep #$20
    ldx.w #$0006
    lda.b #$00
    jsr.w TitleMemoryTakeFilled
    stx.b fp+1
    lda.b #$0B
    jsr.w TitleSpriteTake
    stx.b fp+3
    lda.b #$08
    sta.w title_record_head+1,x
    stz.w title_record_head,x
    lda.b #$30
    jsr.w TitleRandomBelow
    rep #$20
    clc
    adc.w #$0038
    ldx.b fp+3
    sta.w title_record_head+2,x
    lda.w #$0070
    jsr.w TitleRandomBelow
    clc
    adc.w #$0080
    ldx.b fp+3
    sta.w title_record_head+4,x
    lda.w #$0020
    sta.w title_record_head+6,x
    txa
    ldx.b fp+1
    sta.w title_record_head,x
    lda.w #$0010
    jsr.w TitleRandomBelow
    ldx.b fp+1
    inc a
    sta.w title_record_head+4,x
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine E0:B3A8 TitleFallerFall
; WHAT IT DOES: Shows the sprite and moves it, frame by frame, until its last phase is over.
; HOW: Draws it, waits a frame, takes a step.
; WAITS: a frame each time round.
; Entry: the address of what the thread keeps. Exit: nothing.
    %title_at($E0B3A8, $E0B3A8)
TitleFallerFall:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    stx.b fp+1
.L1:
    ldy.w title_record_head,x
    tyx
    jsr.w TitleSpriteDraw
    ldx.w #$0001
    jsr.w TitleThreadWait
    ldx.b fp+1
    jsr.w TitleFallerStep
    ldx.b fp+1
    lda.w title_record_head+2,x
    cmp.b #$0F
    bcc .L1
    pla
    pla
    plp
    pld
    rts

; @routine E0:B3D3 TitleFallerStep
; WHAT IT DOES: One frame of the falling sprite.
; HOW: Up to phase 7 it goes a line down and a column to the left, a tile further each time. In phase 7 it
; only moves, until the chance number of frames is over. After that it stands still and goes back through the
; tiles. Only low bytes are counted.
; WAITS: no.
; Entry: the address of what the thread keeps. Exit: nothing.
    %title_at($E0B3D3, $E0B3D3)
TitleFallerStep:
    phd
    php
    rep #$30
    sep #$20
    lda.w title_record_head+2,x
    cmp.b #$07
    bcc .L1
    beq .L2
    inc.w title_record_head+2,x
    txy
    ldx.w title_record_head,y
    dec.w title_record_head+6,x
    bra .L3
.L1:
    inc.w title_record_head+2,x
    txy
    ldx.w title_record_head,y
    inc.w title_record_head+2,x
    dec.w title_record_head+4,x
    inc.w title_record_head+6,x
    bra .L3
.L2:
    txy
    ldx.w title_record_head,y
    inc.w title_record_head+2,x
    dec.w title_record_head+4,x
    tyx
    dec.w title_record_head+4,x
    bne .L3
    inc.w title_record_head+2,x
.L3:
    plp
    pld
    rts

; @routine E0:B416 TitleFallerGive
; WHAT IT DOES: Gives back the falling sprite and the memory of what the thread keeps.
; HOW: The sprite is hidden first.
; WAITS: no.
; Entry: the address of what the thread keeps. Exit: nothing.
    %title_at($E0B416, $E0B416)
TitleFallerGive:
    phd
    php
    rep #$30
    sep #$20
    phx
    ldy.w title_record_head,x
    tyx
    jsr.w TitleSpriteGive
    plx
    jsr.w TitleMemoryGive
    plp
    pld
    rts
