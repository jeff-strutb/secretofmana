; How many of the eight Mana Seeds have been sealed, now and in a saved file.

; @routine C0:29FC StatusCountMana
; WHAT IT DOES: Counts what the status screen shows as Mana power.
; HOW: Of the eight places at $7E:CF90 it counts those that hold exactly 1.
; WAITS: no.
; Entry: nothing. Exit: the number, 0 to 8.
    %at($C029FC, $C02D98)
StatusCountMana:
    phx
    ldx.w #$0000
    ldy.w #$0000
.L1:
    lda.w mana_seeds,x
    inx
    cmp.b #$01
    bne .L2
    iny
.L2:
    cpx.w #$0008
    bne .L1
    tya
    plx
    rtl

; @routine C0:2A14 SaveCountMana
; WHAT IT DOES: The same count for a saved file, for its line on the file screen.
; HOW: A file keeps the eight in four bytes, one in each half; a half that is
; exactly 1 counts.
; WAITS: no.
; Entry: the file's offset in cartridge RAM. Exit: the number, 0 to 8.
    %at($C02A14, $C02DB0)
SaveCountMana:
    ldy.w #$0000
    lda.b #$04
.L1:
    xba
    lda.l saved_mana_seeds,x
    pha
    and.b #$0F
    cmp.b #$01
    bne .L2
    iny
.L2:
    pla
    and.b #$F0
    cmp.b #$10
    bne .L3
    iny
.L3:
    inx
    xba
    dec a
    bne .L1
    rtl
