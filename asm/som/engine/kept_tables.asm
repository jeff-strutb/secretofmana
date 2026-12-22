; Tables copied whole: the colours of the sprites kept for later, and the steps of events' walks.

; @routine C2:AB30 ScreenSpriteColoursBack
; WHAT IT DOES: Brings the kept colours of the sprites back.
; HOW: Copies 128 colours, the last one first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AB30, $C2AB30)
ScreenSpriteColoursBack:
    rep #$30
    phy
    ldy.w #$00FE
.L1:
    lda.w sprite_palettes_kept,y
    sta.w sprite_palettes,y
    dey
    dey
    bpl .L1
    ply
    rtl

; @routine C2:AB42 ScreenSpriteColoursKeep
; WHAT IT DOES: Keeps the colours of the sprites.
; HOW: Copies 128 colours, the last one first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AB42, $C2AB42)
ScreenSpriteColoursKeep:
    rep #$30
    phy
    ldy.w #$00FE
.L1:
    lda.w sprite_palettes,y
    sta.w sprite_palettes_kept,y
    dey
    dey
    bpl .L1
    ply
    rtl

; @routine C2:AEF4 ObjectStepTableCopy
; WHAT IT DOES: Copies the speeds that go with the animation numbers from $8F on to work RAM.
; HOW: 28 entries of four bytes, from $C2:AF05 to $7E:C700: speed ahead, speed down, speed
; upwards; $80 leaves a speed as it is.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2AEF4, $C2AEF4)
ObjectStepTableCopy:
    phb
    rep #$30
    ldx.w #$AF05
    ldy.w #$C700
    lda.w #$006F
    mvn $7E,$02
    plb
    rtl
