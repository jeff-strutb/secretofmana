; Spell effects: values for the picture registers, kept in a list until the vertical blank.
; 
; A change is a node of 4 bytes: +0 the register, counted from $2100, +1 the next node as an
; offset in the block (0 for none), +2 the value, 16 bits. A free node has the address of the
; next free one in +0. There are two lists. Each has a head shaped like a node, so that the
; first node's offset is at head + 1, and behind the head the address of the last node.
; 
; What was sent is noted in the shadow, $60 bytes: a byte for each register from 0 on, and from
; $40 on the 16-bit values of the registers that are written twice.

; @routine C1:43F1 EffectRegistersOpen
; WHAT IT DOES: Takes the memory for the shadow and the nodes, and empties both lists.
; HOW: The shadow starts with full brightness, $30 at $2130 and $E0 at $2132 (no colour added).
; The nodes are chained one after the other; the first is left out, as offset 0 means none.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C143F1, $C143F1)
EffectRegistersOpen:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$0000
    ldx.w #$0060
    jsr.w EffectMemoryTakeFilled
    stx.w register_shadow
    sep #$20
    lda.b #$0F
    sta.w record_head,x
    lda.b #$30
    sta.w shadow_blend_select,x
    lda.b #$E0
    sta.w shadow_blend_colour,x
    ldx.w #$0100
    jsr.w EffectMemoryTake
    rep #$20
    stx.w register_nodes
    txa
    clc
    adc.w #$0004
    sta.w register_node_free
    tax
    ldy.w #$003E
.L1:
    clc
    adc.w #$0004
    sta.w record_head,x
    tax
    dey
    bne .L1
    stz.w record_head,x
    stz.w register_list_once
    lda.w #$842E
    sta.w register_list_once_last
    stz.w register_list_steady
    lda.w #$842A
    sta.w register_list_steady_last
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts

; @routine C1:445D EffectRegistersReset
; WHAT IT DOES: Was to give 38 picture registers their starting values; nothing calls it.
; HOW: Pairs of register and value at DC:FCC2, each put on the list. A lack of nodes is not
; looked for.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1445D, $C1445D)
EffectRegistersReset:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    ldx.w #$FCC2
    stx.b fp+2
    lda.b #$DC
    sta.b fp+4
    lda.b #$26
    sta.b fp+1
.L1:
    lda.b [fp+2]
    jsr.w EffectRegisterTake
    ldy.w #$0001
    lda.b [fp+2],y
    sta.w record_head+2,x
    stz.w record_head+3,x
    jsr.w EffectRegisterAdd
    ldx.b fp+2
    inx
    inx
    stx.b fp+2
    dec.b fp+1
    bne .L1
    plb
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine C1:44A1 EffectRegistersShadow
; WHAT IT DOES: Tells where the values are that the picture registers have now.
; HOW: Reads the shadow's address.
; WAITS: no.
; Entry: nothing. Exit: the address.
    %at($C144A1, $C144A1)
EffectRegistersShadow:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    ldx.w register_shadow
    plb
    plp
    pld
    rts

; @routine C1:44B3 EffectRegisterTake
; WHAT IT DOES: Takes a node for a change to a picture register.
; HOW: The first of the free ones. It is given the value that the register has now, from the
; shadow, so that the caller may change one byte of it.
; WAITS: no.
; Entry: the register, counted from $2100. Exit: the node, or 0 if none is free.
    %at($C144B3, $C144B3)
EffectRegisterTake:
    phd
    php
    rep #$30
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    ldx.w register_node_free
    beq .L2
    and.w #$00FF
    pha
    lda.w record_head,x
    sta.w register_node_free
    pla
    sta.w record_head,x
    txy
    tax
    lda.l register_high_places,x
    and.w #$00FF
    beq .L1
    cmp.w #$0001
    beq .L1
    tax
.L1:
    txa
    clc
    adc.w register_shadow
    tax
    lda.w record_head,x
    sta.w record_head+2,y
    tyx
.L2:
    plb
    plp
    pld
    rts

; @routine C1:44F7 EffectRegisterGive
; WHAT IT DOES: Was to give a node back unused; nothing calls it.
; HOW: Puts it at the front of the free ones.
; WAITS: no.
; Entry: the node, or 0 for none. Exit: nothing.
    %at($C144F7, $C144F7)
EffectRegisterGive:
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
    beq .L1
    lda.w register_node_free
    sta.w record_head,x
    stx.w register_node_free
.L1:
    plb
    plp
    pld
    rts

; @routine C1:4514 EffectRegisterAdd
; WHAT IT DOES: Puts a change to a register on the list for the next vertical blank.
; HOW: Links it behind the last node.
; WAITS: no.
; Entry: the node, or 0 for none. Exit: nothing.
    %at($C14514, $C14514)
EffectRegisterAdd:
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
    beq .L1
    sec
    sbc.w register_nodes
    sep #$20
    ldy.w register_list_once_last
    sta.w record_head+1,y
    stz.w record_head+1,x
    rep #$20
    stx.w register_list_once_last
.L1:
    plb
    plp
    pld
    rts

; @routine C1:453C EffectRegistersSend
; WHAT IT DOES: Writes both lists' values to the picture registers, in the vertical blank.
; HOW: The low byte first, then the high one to the next register or to the same one. The
; brightness is noted in the shadow and written with the screen still dark.
; WAITS: no.
; Entry: X, handed back if there is nothing to write. Exit: the last register written.
    %at($C1453C, $C1453C)
EffectRegistersSend:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$2100
    sta.b fp+1
    lda.w #$0000
    sta.b fp+3
    ldy.w #$842A
.L1:
    lda.w record_head+1,y
    and.w #$00FF
    beq .L5
    clc
    adc.w register_nodes
    tay
    pha
    lda.w record_head,y
    and.w #$00FF
    tax
    lda.w record_head+2,y
    sep #$20
    txy
    bne .L2
    ldx.w register_shadow
    sta.w record_head,x
    tyx
    ora.b #$80
.L2:
    sta.b [fp+1],y
    lda.l register_high_places,x
    beq .L4
    cmp.b #$01
    bne .L3
    iny
.L3:
    xba
    sta.b [fp+1],y
.L4:
    ply
    rep #$20
    bra .L1
.L5:
    ldy.w #$842E
.L6:
    lda.w record_head+1,y
    and.w #$00FF
    beq .L10
    clc
    adc.w register_nodes
    tay
    pha
    lda.w record_head,y
    and.w #$00FF
    tax
    lda.w record_head+2,y
    sep #$20
    txy
    bne .L7
    ldx.w register_shadow
    sta.w record_head,x
    tyx
    ora.b #$80
.L7:
    sta.b [fp+1],y
    lda.l register_high_places,x
    beq .L9
    cmp.b #$01
    bne .L8
    iny
.L8:
    xba
    sta.b [fp+1],y
.L9:
    ply
    rep #$20
    bra .L6
.L10:
    plb
    sep #$20
    pla
    pla
    pla
    pla
    plp
    pld
    rts

; @routine C1:45E0 EffectRegistersNote
; WHAT IT DOES: Notes in the shadow what was sent, and empties the second list.
; HOW: The first list stays as it is and is sent again every time; nothing in the game puts
; anything on it. The second list's nodes are freed one by one, each once the next is known.
; WAITS: no.
; Entry: X, not used. Exit: only A's high byte: that of the second list's address.
    %at($C145E0, $C145E0)
EffectRegistersNote:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w register_shadow
    sta.b fp+1
    ldy.w #$842A
.L1:
    lda.w record_head+1,y
    and.w #$00FF
    beq .L4
    clc
    adc.w register_nodes
    tax
    pha
    lda.w record_head,x
    and.w #$00FF
    tay
    lda.w record_head+2,x
    sep #$20
    sta.b (fp+1),y
    tyx
    lda.l register_high_places,x
    beq .L3
    cmp.b #$01
    bne .L2
    iny
    xba
    sta.b (fp+1),y
    bra .L3
.L2:
    lda.b (fp+1),y
    rep #$20
    pha
    lda.l register_high_places,x
    and.w #$00FF
    tay
    pla
    sta.b (fp+1),y
    sep #$20
.L3:
    ply
    rep #$20
    bra .L1
.L4:
    ldy.w #$842E
.L5:
    lda.w record_head+1,y
    and.w #$00FF
    beq .L9
    clc
    adc.w register_nodes
    tax
    pha
    cpy.w #$842E
    beq .L6
    lda.w register_node_free
    sta.w record_head,y
    sty.w register_node_free
.L6:
    lda.w record_head,x
    and.w #$00FF
    tay
    lda.w record_head+2,x
    sep #$20
    sta.b (fp+1),y
    tyx
    lda.l register_high_places,x
    beq .L8
    cmp.b #$01
    bne .L7
    iny
    xba
    sta.b (fp+1),y
    bra .L8
.L7:
    lda.b (fp+1),y
    rep #$20
    pha
    lda.l register_high_places,x
    and.w #$00FF
    tay
    pla
    sta.b (fp+1),y
    sep #$20
.L8:
    ply
    rep #$20
    bra .L5
.L9:
    cpy.w #$842E
    beq .L10
    lda.w register_node_free
    sta.w record_head,y
    sty.w register_node_free
.L10:
    stz.w register_list_once
    lda.w #$842E
    sta.w register_list_once_last
    plb
    sep #$20
    pla
    pla
    plp
    pld
    rts
