; Sending the shared store of sprite tiles to the video memory again, after another screen has used it.

; @routine DB:F900 SpriteStoreSendAgain
; WHAT IT DOES: Sends every block of the shared store of sprite tiles that is in use to the video memory.
; HOW: Sets channels 6 and 7 up for tiles from bank $7F, one for the upper half of a block and one for the
; lower. Then all 77 slots are gone through; one whose byte has bit 7 is free.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($DBF900, $DBF900)
SpriteStoreSendAgain:
    sep #$30
    lda.b #$00
    pha
    plb
    ldx.b #$01
    stx.w DMAP6
    stx.w DMAP7
    ldx.b #$18
    stx.w BBAD6
    stx.w BBAD7
    ldx.b #$7F
    stx.w A1B6
    stx.w A1B7
    ldx.b #$00
.L1:
    lda.l tile_slot_blocks,x
    bmi .L2
    sta.b picture_scratch_1
    txa
    phx
    jsr.w SpriteStoreSendSlot
    plx
.L2:
    inx
    cpx.b #$4D
    bne .L1
    rep #$30
    rtl

; @routine DB:F936 SpriteStoreSendSlot
; WHAT IT DOES: Sends one block of 16 by 16 dots to its slot in the video memory.
; HOW: Eight blocks of 64 bytes stand side by side in work RAM, the lower halves $0200 bytes behind the upper
; ones. They lie at $7F:2000 to $3FFF and, from block 64 on, at $7F:6000. The slot's first tile comes from a
; table; the lower half goes 16 tiles further on.
; WAITS: no.
; Entry: the slot; the block is at $7E:0268. Exit: nothing.
    %at($DBF936, $DBF936)
SpriteStoreSendSlot:
    sta.b picture_scratch_2
    rep #$20
    lda.b picture_scratch_1
    and.w #$00F8
    asl a
    asl a
    sta.b picture_scratch_3
    lda.b picture_scratch_1
    and.w #$0007
    asl a
    clc
    adc.b picture_scratch_3
    asl a
    asl a
    asl a
    asl a
    asl a
    cmp.w #$2000
    bcc .L1
    clc
    adc.w #$2000
.L1:
    clc
    adc.w #$2000
    sta.l tile_copy_from
    lda.b picture_scratch_2
    asl a
    tax
    lda.l tile_slot_tiles,x
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$6000
    sta.l tile_copy_to
    lda.w #$0040
    sta.w DAS6L
    sta.w DAS7L
    lda.l tile_copy_from
    sta.w A1T6L
    clc
    adc.w #$0200
    sta.w A1T7L
    lda.l tile_copy_to
    sta.w VMADDL
    ldx.b #$40
    stx.w MDMAEN
    clc
    adc.w #$0100
    sta.w VMADDL
    ldx.b #$80
    stx.w MDMAEN
    sep #$20
    rts
