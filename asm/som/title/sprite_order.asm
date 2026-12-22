; Putting the title program's groups of four sprites into the order of their priorities.

; @routine E0:B840 TitleSpriteOrderApply
; WHAT IT DOES: Was meant to move the entries of the hardware's sprite table so that each group of four
; sprites lies at its new place.
; HOW: Copies the table aside and takes from the copy, group by group, the 16 bytes and the byte of high
; bits. Original bugs: the inner loop counts down the counter of the groups and not its own, so after the
; first group, which copies 32 words, that counter goes from 0 to $FFFF, every later group copies 65535
; words over bank 7F, and the routine never ends. The new place is also read as a word, with the next
; byte's number in its high half. If there is no memory the original returns with A at the wrong width and
; runs astray; here it just returns. Only TitleSpriteOrderSort calls it, and nothing calls that.
; WAITS: no, but it never ends once it has its memory.
; Entry: nothing. Exit: nothing.
    %title_at($E0B840, $E0B840)
TitleSpriteOrderApply:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0008
    tcd
    tcs
    sep #$20
    ldx.w #$0220
    jsr.w TitleMemoryTake
    cpx.w #$0000
    beq .L3
    stx.b fp+5
    txy
    ldx.w title_sprite_buffer
    rep #$20
    lda.w #$0220
    jsr.w TitleMemoryCopyUp
    ldx.w title_sprite_groups
    lda.w #$0020
    sta.b fp+1
.L1:
    phx
    ldy.w title_record_head,x
    lda.w title_record_head+10,y
    and.w #$007F
    pha
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b fp+5
    tay
    lda.w title_record_head+9,x
    pha
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w title_sprite_buffer
    tax
    lda.w #$0008
    sta.b fp+3
.L2:
    lda.w title_record_head,y
    sta.w title_record_head,x
    inx
    inx
    iny
    iny
    dec.b fp+1
    bne .L2
    pla
    clc
    adc.w title_sprite_buffer
    tay
    pla
    clc
    adc.b fp+5
    tax
    sep #$20
    lda.w title_page_owners+60,y
    sta.w title_page_owners+60,x
    rep #$20
    plx
    clc
    txa
    adc.w #$0010
    tax
    dec.b fp+1
    bne .L1
    ldx.b fp+5
    jsr.w TitleMemoryGive
.L3:
    tsc
    clc
    adc.w #$0008
    tcs
    plp
    pld
    rts

; @routine E0:B8CF TitleSpriteOrderSort
; WHAT IT DOES: Was meant to put the groups of four sprites into a new order after one of them got another
; priority.
; HOW: Only if the mark of a change is set, which it clears. For 32 sprite records it writes the record's
; address into a list of 256 bytes, at the sprite's priority times 64 plus a quarter of its number, so that
; the list is in the order of the priorities. Places are then given out along the list, from $7C down in
; steps of 4. An original slip: a quarter of the number is not an even step, so neighbours in the list
; overwrite each other. TitleSpriteOrderApply does the rest, and does not come back from it. Nothing in the
; program calls this one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0B8CF, $E0B8CF)
TitleSpriteOrderSort:
    phd
    php
    rep #$30
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    lda.w title_sprite_kind_changed
    beq .L3
    stz.w title_sprite_kind_changed
    ldx.w #$0100
    lda.b #$00
    jsr.w TitleMemoryTakeFilled
    cpx.w #$0000
    beq .L3
    stx.b fp+3
    rep #$20
    lda.w #$0020
    sta.b fp+1
    ldx.w title_sprites
.L1:
    lda.w title_record_head+10,x
    lsr a
    lsr a
    clc
    adc.b fp+3
    tay
    txa
    sta.w title_record_head,y
    clc
    adc.w #$0010
    tax
    dec.b fp+1
    bne .L1
    sep #$20
    ldx.b fp+3
    dex
    dex
    lda.b #$80
    sta.b fp+1
.L2:
    inx
    inx
    ldy.w title_record_head,x
    beq .L2
    lda.b fp+1
    sec
    sbc.b #$04
    sta.w title_record_head+9,y
    sta.b fp+1
    bne .L2
    ldx.b fp+3
    jsr.w TitleMemoryGive
    jsr.w TitleSpriteOrderApply
.L3:
    plb
    rep #$20
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts
