; The intro's flyers: each is a thread that moves nine sprites over the scenery, right to left.

; @routine E0:9793 TitleFlyerDraw
; WHAT IT DOES: Puts a flyer's nine sprites where its place and its frame want them.
; HOW: A table gives for each of the ten frames where its shape begins; a shape is nine pairs of bytes,
; how far down and how far right a sprite lies, in six bits. Bits 6 and 7 of the two bytes together, with
; the flyer's own, turn the sprite over. Each sprite then goes to the list that is sent to the hardware.
; WAITS: no.
; Entry: the direct page with the flyer. Exit: nothing.
    %title_at($E09793, $E09793)
TitleFlyerDraw:
    php
    rep #$20
    lda.b dp+1
    and.w #$00FF
    asl a
    tax
    lda.l title_flyer_shapes,x
    tay
    ldx.w #$0000
    lda.w #$0009
    sta.b dp+32
.L1:
    stx.b dp+34
    lda.b dp+12,x
    tyx
    tay
    lda.l title_flyer_shapes,x
    and.w #$003F
    clc
    adc.b dp+7
    sta.w title_record_head+2,y
    sep #$20
    lda.l title_flyer_shapes,x
    inx
    eor.l title_flyer_shapes,x
    eor.b dp+0
    and.b #$C0
    sta.w title_record_head,y
    rep #$20
    lda.l title_flyer_shapes,x
    inx
    and.w #$003F
    clc
    adc.b dp+10
    sta.w title_record_head+4,y
    phx
    tyx
    jsr.w TitleSpriteDraw
    ply
    ldx.b dp+34
    inx
    inx
    dec.b dp+32
    bne .L1
    plp
    rts

; @routine E0:97EF TitleFlyerGiveSprites
; WHAT IT DOES: Gives a flyer's nine sprites back.
; HOW: One after the other. The counter is the byte that held the frame.
; WAITS: no.
; Entry: the direct page with the flyer. Exit: A as the last call leaves it; only the high byte means
; anything.
    %title_at($E097EF, $E097EF)
TitleFlyerGiveSprites:
    php
    sep #$20
    ldy.w #$0000
    lda.b #$09
    sta.b dp+1
.L1:
    phy
    ldx.b dp+12,y
    jsr.w TitleSpriteGive
    ply
    iny
    iny
    dec.b dp+1
    bne .L1
    plp
    rts

; @routine E0:9808 TitleFlyerInit
; WHAT IT DOES: Makes a flyer: takes its nine sprites and lets chance choose its place and speed.
; HOW: The sprites are taken from the last to the first, with tiles counted down from one number and going
; on from another, all in palette 7. It starts at the right edge, 64 lines from line 32 on (in Japan 96
; from line 64 on), flies left by 2 to 4 dots a step and rises by up to half a dot. A taking routine that
; drops its caller ends this one too.
; WAITS: no.
; Entry: A, whose high byte goes on; X, which goes on; the direct page for the flyer. Exit: nothing.
    %title_at($E09808, $E09808)
TitleFlyerInit:
    php
    sep #$20
    ldy.w #$0012
    lda.b #$09
    sta.b dp+32
if !JP == 0
    lda.b #$F3
else
    lda.b #$F7
endif
    sta.b dp+34
.L1:
    phy
    lda.b #$01
    jsr.w TitleSpriteTake
    lda.b dp+34
    dec a
    sta.w title_record_head+6,x
if !JP == 0
    cmp.b #$F0
else
    cmp.b #$F4
endif
    bne .L2
    lda.b #$C0
.L2:
    sta.b dp+34
    lda.b #$07
    sta.w title_record_head+1,x
    ply
    dey
    dey
    stx.b dp+12,y
    dec.b dp+32
    bne .L1
    stz.b dp+6
    stz.b dp+9
    stz.b dp+0
    stz.b dp+1
    lda.b #$80
    jsr.w TitleRandomBelow
    ora.b #$80
    sta.b dp+2
    lda.b #$FF
    sta.b dp+3
    lda.b #$00
    jsr.w TitleRandomBelow
    sta.b dp+4
    lda.b #$02
    jsr.w TitleRandomBelow
    clc
    adc.b #$FC
    sta.b dp+5
if !JP == 0
    lda.b #$40
else
    lda.b #$60
endif
    jsr.w TitleRandomBelow
    rep #$20
    and.w #$00FF
    clc
    adc.w #ver($0020,$0040)
    sta.b dp+7
    lda.w #$0100
    sta.b dp+10
    plp
    rts

; @routine E0:9875 TitleFlyerStep
; WHAT IT DOES: Draws a flyer and moves it on by a step.
; HOW: The place has three bytes each way, the speed two.
; WAITS: no.
; Entry: the direct page with the flyer. Exit: nothing.
    %title_at($E09875, $E09875)
TitleFlyerStep:
    php
    sep #$20
    jsr.w TitleFlyerDraw
    lda.b dp+2
    clc
    adc.b dp+6
    sta.b dp+6
    lda.b dp+3
    adc.b dp+7
    sta.b dp+7
    lda.b dp+3
    and.b #$80
    beq .L1
    lda.b #$FF
.L1:
    adc.b dp+8
    sta.b dp+8
    lda.b dp+4
    clc
    adc.b dp+9
    sta.b dp+9
    lda.b dp+5
    adc.b dp+10
    sta.b dp+10
    lda.b dp+5
    and.b #$80
    beq .L2
    lda.b #$FF
.L2:
    adc.b dp+11
    sta.b dp+11
    plp
    rts

; @routine E0:98AF TitleFlyerThread
; WHAT IT DOES: The thread of one flyer: waits a while, flies across the screen, and says that it is done.
; The program starts it from its table of threads.
; HOW: The wait is 0 to 255 frames, and 0 waits for a message instead. Then a step every second frame, and
; the next of ten frames every fourth step, until the flyer is 40 dots out on the left. The message at the
; end goes to the thread that started this one.
; WAITS: for the frames between the steps.
; Entry: nothing. Exit: nothing.
    %title_at($E098AF, $E098AF)
TitleFlyerThread:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    jsr.w TitleThreadOwnDirectPage
    lda.w #$0000
    jsr.w TitleRandomBelow
    tax
    jsr.w TitleThreadWait
    jsr.w TitleFlyerInit
    stz.b dp+30
.L1:
    jsr.w TitleFlyerStep
    ldx.w #$0002
    jsr.w TitleThreadWait
    lda.b dp+30
    inc a
    sta.b dp+30
    and.w #$0003
    bne .L3
    sep #$20
    lda.b dp+1
    inc a
    cmp.b #$0A
    bcc .L2
    lda.b #$00
.L2:
    sta.b dp+1
    rep #$20
.L3:
    lda.b dp+10
    clc
    adc.w #$0028
    and.w #$8000
    beq .L1
    jsr.w TitleFlyerGiveSprites
    jsr.w TitleThreadParent
    pha
    jsr.w TitleMessageTake
    pla
    jsr.w TitleMessageSend
    plb
    plp
    pld
    rtl

; @routine E0:990D TitleFlyerThreadEnd
; WHAT IT DOES: What a flyer's thread does when it is ended: gives its nine sprites back.
; HOW: The table of threads names it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0990D, $E0990D)
TitleFlyerThreadEnd:
    phd
    php
    rep #$30
    sep #$20
    jsr.w TitleThreadOwnDirectPage
    jsr.w TitleFlyerGiveSprites
    plp
    pld
    rtl
