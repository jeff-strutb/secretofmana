; Spell effects: the work RAM they share out among themselves.
; 
; The memory at $7E:8200 is dealt in blocks of 64 bytes, up to 240 of them. A map with one
; byte a block tells how many blocks of the same piece follow, counting the block itself, so
; a piece of three blocks reads 3, 2, 1; 0 is a free block.

; @routine C1:3BD3 EffectMemoryOpen
; WHAT IT DOES: Starts the sharing out of work RAM afresh for a spell effect.
; HOW: Clears the front of the memory, where the effects' variables and the map itself lie,
; and takes it as the first piece. Then takes $125F bytes from block $38 on, $7E:9000 to
; $7E:A27F, so that nobody gets them, and sets the first free block back to where it was.
; WAITS: no.
; Entry: how many bytes the variables take. Exit: nothing.
    %at($C13BD3, $C13BD3)
EffectMemoryOpen:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    phx
    txy
    ldx.w #$8200
    lda.b #$00
    jsr.w EffectMemoryFill
    plx
    jsr.w EffectMemoryTake
    ldx.w effect_block_first
    phx
    ldx.w #$0038
    stx.w effect_block_first
    ldx.w #$125F
    jsr.w EffectMemoryTake
    plx
    stx.w effect_block_first
    plb
    plp
    pld
    rts

; @routine C1:3C04 EffectMemoryFindBlocks
; WHAT IT DOES: Finds so many free blocks in a row, marks them as taken and hands back their
; address.
; HOW: Goes through the map from the first free block on and starts counting again behind
; every taken one. Notes the highest block ever looked at. If the piece begins at the first
; free block, that moves on to the next free one behind the piece, or to 0 if there is none.
; The first free block is trusted to be free: were it taken, a piece found right behind it
; would be put on top of it.
; WAITS: no.
; Entry: how many blocks, in the low byte. Exit: the address, or 0 if there is no room.
    %at($C13C04, $C13C04)
EffectMemoryFindBlocks:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0005
    tcd
    tcs
    lda.b 6,s
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    sta.b fp+2
    stz.b fp+3
    lda.b #$01
    sta.b fp+7
    ldx.w effect_block_first
    stx.b fp+4
    lda.b #$F0
    sec
    sbc.w effect_block_first
    sta.b fp+1
    lda.b fp+2
    sta.b fp+6
.L1:
    lda.w effect_blocks,x
    bne .L2
    dec.b fp+6
    beq .L4
    bra .L3
.L2:
    lda.b fp+2
    sta.b fp+6
    stx.b fp+4
.L3:
    inx
    dec.b fp+1
    bne .L1
    ldx.w #$0000
    bra .L10
.L4:
    lda.b #$F0
    sec
    sbc.b fp+1
    cmp.w effect_blocks_most
    beq .L5
    bcc .L5
    sta.w effect_blocks_most
.L5:
    rep #$20
    lda.b fp+4
    cmp.w effect_block_first
    bne .L8
    clc
    adc.b fp+2
    tay
    sep #$20
.L6:
    lda.w effect_blocks,y
    beq .L7
    iny
    dec.b fp+1
    bne .L6
    ldy.w #$0000
.L7:
    sty.w effect_block_first
    rep #$20
    lda.b fp+4
    dec a
.L8:
    inc a
    tax
    sta.b fp+4
    sep #$20
    lda.b fp+2
    sta.b fp+1
.L9:
    lda.b fp+1
    sta.w effect_blocks,x
    lda.b fp+7
    sta.w effect_blocks_taken,x
    inx
    dec.b fp+1
    bne .L9
    rep #$20
    lda.b fp+4
    asl a
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$8200
    tax
    sep #$20
.L10:
    plb
    rep #$20
    tsc
    clc
    adc.w #$0007
    tcs
    plp
    pld
    rts

; @routine C1:3CB8 EffectMemoryFreeBlocks
; WHAT IT DOES: Marks the blocks of a piece of memory as free again.
; HOW: An address that is 0, or not that of a block, or whose block is free, is let be. The
; map tells how many blocks to clear. If the address lay inside a piece, the counts of the
; blocks in front of it are made smaller by what was cut off. The first free block moves down
; if this one lies lower.
; WAITS: no.
; Entry: the address. Exit: nothing.
    %at($C13CB8, $C13CB8)
EffectMemoryFreeBlocks:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    stx.b fp+2
    txa
    beq .L5
    sec
    sbc.w #$8200
    and.w #$003F
    bne .L5
    lda.b fp+2
    sec
    sbc.w #$8200
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    sep #$20
    sta.b fp+1
    rep #$20
    and.w #$00FF
    tax
    sep #$20
    lda.w effect_blocks,x
    sta.b fp+4
    beq .L4
    lda.w effect_blocks,x
    sta.b fp+6
    phx
.L1:
    stz.w effect_blocks,x
    stz.w effect_blocks_taken,x
    inx
    dec.b fp+6
    bne .L1
    plx
    lda.b fp+4
.L2:
    dex
    lda.w effect_blocks,x
    sec
    sbc.b fp+4
    beq .L3
    bcc .L3
    sta.w effect_blocks,x
    bra .L2
.L3:
    lda.b fp+1
    cmp.w effect_block_first
    bcs .L4
    sta.w effect_block_first
.L4:
    rep #$20
.L5:
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine C1:3D29 EffectMemoryTake
; WHAT IT DOES: Takes a piece of work RAM as it is.
; HOW: Rounds the length up to blocks of 64 bytes.
; WAITS: no.
; Entry: how many bytes. Exit: the address in bank $7E, or 0 if there is no room.
    %at($C13D29, $C13D29)
EffectMemoryTake:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    txa
    clc
    adc.w #$003F
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    lsr a
    jsr.w EffectMemoryFindBlocks
    plb
    plp
    pld
    rts

; @routine C1:3D48 EffectMemoryTakeFilled
; WHAT IT DOES: Takes a piece of work RAM and fills it with one value.
; HOW: Original bug: if there is no room the address is 0, and the start of work RAM is
; filled.
; WAITS: no.
; Entry: the value in the low byte; how many bytes. Exit: the address in bank $7E.
    %at($C13D48, $C13D48)
EffectMemoryTakeFilled:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0003
    tcd
    tcs
    lda.b 4,s
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    sta.b fp+1
    stx.b fp+4
    jsr.w EffectMemoryTake
    stx.b fp+2
    lda.b fp+1
    ldy.b fp+4
    jsr.w EffectMemoryFill
    ldx.b fp+2
    plb
    rep #$20
    tsc
    clc
    adc.w #$0005
    tcs
    plp
    pld
    rts

; @routine C1:3D7D EffectMemoryGive
; WHAT IT DOES: Gives a piece of work RAM back.
; HOW: Hands the address on.
; WAITS: no.
; Entry: the address, or 0 for none. Exit: nothing.
    %at($C13D7D, $C13D7D)
EffectMemoryGive:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    jsr.w EffectMemoryFreeBlocks
    plb
    plp
    pld
    rts
