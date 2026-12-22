; The ring menu in motion: opening, closing, turning, and its sprites.

; @routine C0:6BF8 RingMove
; WHAT IT DOES: Moves the ring on by one frame: opening, closing or turning, whichever is under way.
; HOW: Assumes that the ring stands and is turned ($180C and $1807 are set, and cleared by what finds
; otherwise), then goes through the table at C0:6C0F by what the ring is doing.
; WAITS: no.
; Entry: a value that some ways through hand back. Exit: what the end of the drawing leaves.
    %at($C06BF8, $C06BF8)
RingMove:
    sep #$30
    lda.b #$01
    sta.w ring_out_of_sight
    sta.w ring_turning
    lda.w ring_motion
    asl a
    tax
    rep #$30
    lda.w ring_radius
    jmp.w (RingMotionTable,x)

; @routine C0:6C1D RingShrinkAway
; WHAT IT DOES: Draws the ring together until it is gone.
; HOW: Ten less each frame; below 16 the motion is over.
; WAITS: no.
; Entry: the radius; two values for the end of the motion. Exit: as the drawing leaves it.
    %at($C06C1D, $C06C1D)
RingShrinkAway:
    cmp.w #$0010
    bcc RingMotionDone
    clc
    adc.w #$FFF6
    bra RingSetRadius

; @routine C0:6C28 RingGrowOpen
; WHAT IT DOES: Opens the ring from its middle.
; HOW: Ten more each frame until the full radius is reached; then it settles.
; WAITS: no.
; Entry: the radius. Exit: as the drawing leaves it.
    %at($C06C28, $C06C28)
RingGrowOpen:
    cmp.w #$0024
    bcs RingSettle
    clc
    adc.w #$000A
    bra RingSetRadius

; @routine C0:6C33 RingGrowAway
; WHAT IT DOES: Drives the ring apart until it has left the screen.
; HOW: Ten more each frame; at 254 the motion is over.
; WAITS: no.
; Entry: the radius; two values for the end of the motion. Exit: as the drawing leaves it.
    %at($C06C33, $C06C33)
RingGrowAway:
    cmp.w #$00FE
    bcs RingMotionDone
    clc
    adc.w #$000A
    bra RingSetRadius

; @routine C0:6C3E RingShrinkOpen
; WHAT IT DOES: Brings the ring in from outside the screen.
; HOW: Ten less each frame; below the full radius it settles.
; WAITS: no.
; Entry: the radius. Exit: as the drawing leaves it.
    %at($C06C3E, $C06C3E)
RingShrinkOpen:
    cmp.w #$0024
    bcc RingSettle
    clc
    adc.w #$FFF6

; @routine C0:6C47 RingSetRadius
; WHAT IT DOES: Keeps the ring's new radius and draws it.
; HOW: Stores it and goes on with the drawing.
; WAITS: no.
; Entry: the radius. Exit: as the drawing leaves it.
    %at($C06C47, $C06C47)
RingSetRadius:
    sta.w ring_radius
    bra RingDraw

; @routine C0:6C4C RingMotionDone
; WHAT IT DOES: The ring has gone: on to what follows.
; HOW: A jump to the end of the motion, without drawing.
; WAITS: no.
; Entry: two values that may be handed back. Exit: as RingMotionNext leaves it.
    %at($C06C4C, $C06C4C)
RingMotionDone:
    jmp.w RingMotionNext

; @routine C0:6C4F RingSettle
; WHAT IT DOES: The ring has opened: it stands still at its full size and its text is written.
; HOW: Clears the motion and the turning, forgets a held left or right, and asks for the text with bit 2
; of $1802.
; WAITS: no.
; Entry: nothing. Exit: as the drawing leaves it.
    %at($C06C4F, $C06C4F)
RingSettle:
    stz.w ring_motion
    stz.w ring_step
    lda.w #$0024
    sta.w ring_radius
    sep #$20
    lda.w ring_pad_high
    and.b #$FC
    sta.w ring_pad_high
    lda.b #$04
    tsb.w ring_flags
    stz.w ring_turn

; @routine C0:6C6D RingDraw
; WHAT IT DOES: Draws the ring for this frame, and turns it when left or right was pressed.
; HOW: The frame round the chosen entry stands above the middle by the radius, in a shop that sells below
; it, and is off the screen while the ring opens or closes. If the ring turns and neither side is held any
; more, the entry that is coming to the top is looked at: if this step would take it past the top, the
; step is cut to what is left. A count in $1848 then makes the ring pause there.
; WAITS: no, but for the pause.
; Entry: nothing. Exit: what the last routine leaves.
    %at($C06C6D, $C06C6D)
RingDraw:
    rep #$30
    lda.w ring_middle_y
    sta.w ring_place_y
    lda.w ring_radius
    sta.w ring_place_radius
    lda.w #$0012
    sta.w ring_turn_step
    lda.w #$0848
    sta.w ring_sprite_next
    sep #$20
    ldx.w #$0838
    lda.w ring_motion
    bne .L3
    lda.w ring_menu_kind
    dec a
    bne .L1
    lda.w ring_middle_y
    clc
    adc.w ring_place_radius
    bra .L2
.L1:
    lda.w ring_middle_y
    sec
    sbc.w ring_place_radius
.L2:
    sec
    sbc.b #$08
    sta.b at_pointer+1,x
    sta.b at_pointer+5,x
    clc
    adc.b #$10
    bra .L4
.L3:
    lda.b #$E8
    sta.b at_pointer+1,x
    sta.b at_pointer+5,x
.L4:
    sta.b at_pointer+9,x
    sta.b at_pointer+13,x
    sep #$30
    lda.w ring_motion
    bne .L7
    lda.w ring_turn
    beq .L7
    lda.w ring_pad_high
    and.b #$03
    bne .L7
    jsr.w RingNextEntry
    rep #$30
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$18C0
    tax
    sep #$20
    lda.w ring_turn
    bmi .L5
    rep #$20
    lda.b at_pointer+8,x
    sec
    sbc.w #$0012
    and.w #$FC00
    beq .L7
    lda.b at_pointer+8,x
    bra .L6
.L5:
    rep #$20
    lda.b at_pointer+8,x
    clc
    adc.w #$0012
    cmp.w #$0400
    bcc .L7
    lda.w #$0400
    sec
    sbc.b at_pointer+8,x
.L6:
    sta.w ring_turn_step
    sep #$20
    lda.w ring_turn_delay
    bne RingTurnOn
.L7:
    jsr.w RingDrawEntries
    jmp.w RingMotionNext

; @routine C0:6D1C RingDrawEntries
; WHAT IT DOES: Moves and draws every entry of the ring.
; HOW: One record of 16 bytes at $18C0 for each. There is always at least one entry.
; WAITS: no.
; Entry: nothing. Exit: 0, the low byte of the address behind the last record, and what its drawing handed
; back.
    %at($C06D1C, $C06D1C)
RingDrawEntries:
    rep #$30
    ldx.w #$18C0
    lda.w ring_count
    and.w #$00FF
.L1:
    pha
    phx
    jsr.w RingDrawEntry
    pla
    clc
    adc.w #$0010
    tax
    pla
    dec a
    bne .L1
    rts

; @routine C0:6D37 RingNextEntry
; WHAT IT DOES: Tells which entry comes to the top when the ring turns on.
; HOW: The one before or behind the one at the top, by the way it turns, going round at both ends.
; WAITS: no.
; Entry: nothing. Exit: its place on the ring.
    %at($C06D37, $C06D37)
RingNextEntry:
    sep #$30
    ldx.w ring_entry
    dex
    lda.w ring_turn
    bmi .L1
    inx
    inx
.L1:
    txa
    cpx.w ring_count
    bcc .L2
    php
    lda.b #$00
    plp
    bpl .L2
    lda.w ring_count
    dec a
.L2:
    rts

; @routine C0:6D55 RingTurnOn
; WHAT IT DOES: Holds the ring still after a turn while left or right stays pressed, before it turns
; again.
; HOW: Draws it, then counts $1848 down with a frame and a reading of the pad each time. Letting go ends
; it.
; WAITS: a frame for each count.
; Entry: nothing. Exit: what the last frame left.
    %at($C06D55, $C06D55)
RingTurnOn:
    rep #$20
    jsr.w RingDrawEntries
.L1:
    sep #$20
    lda.w ring_turn_delay
    beq .L2
    dec.w ring_turn_delay
    jsr.w RingFrame
    sep #$20
    lda.w ring_pad_high
    bit.b #$03
    bne .L1
    stz.w ring_turn_delay
.L2:
    rts

; @routine C0:6D74 RingDrawEntry
; WHAT IT DOES: Turns one entry of the ring by this frame's step and puts its sprite, and the mark of who
; has it equipped, on the list.
; HOW: While the ring opens or closes all entries spin, one way or the other by the motion; at rest they
; go the way that was pressed. An entry that passes the top becomes the chosen one ($180A), with a sound.
; Angle, middle and radius go to D9:FC00, which gives the place; in a shop that sells, the ring stands on
; its head. An entry outside the screen is put at line $E8; one inside it says so in $180C. An entry with
; bit 15 in its first word blinks: $1822 counts, and it is hidden from 5 to 9. The mark is a second
; sprite, given by its own address, five to the right and five down; when buying there is none.
; WAITS: no.
; Entry: the entry's record. Exit: the address of its mark, or where the next sprite goes if it has none.
    %at($C06D74, $C06D74)
RingDrawEntry:
    sep #$20
    lda.w ring_motion
    beq .L1
    cmp.b #$03
    bcs .L3
    bra .L2
.L1:
    lda.w ring_turn
    beq .L9
    bmi .L3
.L2:
    rep #$20
    lda.b at_pointer+8,x
    tay
    sec
    sbc.w ring_turn_step
    bra .L4
.L3:
    rep #$20
    lda.b at_pointer+8,x
    tay
    clc
    adc.w ring_turn_step
.L4:
    pha
    and.w #$03FF
    sta.b at_pointer+8,x
    beq .L5
    pla
    and.w #$FC00
    beq .L9
    tya
    cmp.w #$0000
    beq .L9
    bra .L6
.L5:
    pla
    sep #$20
    stz.w ring_turning
.L6:
    sep #$20
    lda.w ring_turn
    clc
    adc.w ring_entry
    stz.w ring_entry
    cmp.w ring_count
    bcc .L7
    bpl .L8
    lda.w ring_count
    dec a
.L7:
    sta.w ring_entry
.L8:
    sep #$20
    lda.w ring_motion
    bne .L9
    rep #$20
    jsl RingSoundTurn
.L9:
    rep #$30
    phx
    lda.w ring_middle_x
    sta.w ring_place_x
    lda.b at_pointer+8,x
    pha
    lda.w ring_menu_kind
    and.w #$00FF
    dec a
    bne .L10
    lda.b 1,s
    clc
    adc.w #$0200
    sta.b 1,s
.L10:
    pla
    sta.w ring_place_angle
    jsl RingPlaceOnCircle
    plx
    sta.b at_pointer+4,x
    sty.b at_pointer+2,x
    jsr.w RingIsOutside
    bcc .L11
    lda.w #$00E8
    sta.b at_pointer+4,x
    bra .L12
.L11:
    stz.w ring_out_of_sight
.L12:
    ldy.w ring_sprite_next
    sep #$20
    lda.b at_pointer,x
    bpl .L14
    inc.w ring_scratch
    lda.w ring_scratch
    cmp.b #$05
    bcc .L14
    cmp.b #$09
    bcc .L13
    stz.w ring_scratch
.L13:
    lda.b #$E8
    sta.b at_pointer+4,x
.L14:
    lda.b at_pointer+4,x
    xba
    lda.b at_pointer+2,x
    rep #$20
    sta.w at_pointer,y
    iny
    iny
    lda.w ring_scratch
    beq .L15
    lda.b at_pointer,x
    bpl .L15
    lda.b at_pointer+6,x
    clc
    adc.w ring_scratch
    bra .L16
.L15:
    lda.b at_pointer+6,x
.L16:
    sta.w at_pointer,y
    iny
    iny
    sty.w ring_sprite_next
    lda.b at_pointer+10,x
    beq .L18
    tay
    sep #$20
    lda.w ring_menu_kind
    dec a
    beq .L18
    lda.b at_pointer+4,x
    cmp.b #$E8
    beq .L17
    xba
    lda.b at_pointer+2,x
    rep #$20
    clc
    adc.w #$0505
    sta.w at_pointer,y
    lda.b at_pointer+2,x
    cmp.w #$00FB
    bcc .L18
.L17:
    sep #$20
    lda.b #$E8
    sta.w at_pointer+1,y
.L18:
    rep #$30
    rts

; @routine C0:6E8D RingIsOutside
; WHAT IT DOES: Tells whether an entry of the ring lies outside the screen.
; HOW: 256 dots wide and 232 lines high; what is left of or above it counts as far to the right or below.
; WAITS: no.
; Entry: the entry's record. Exit: true if it is outside.
    %at($C06E8D, $C06E8D)
RingIsOutside:
    lda.b at_pointer+2,x
    cmp.w #$0100
    bcs .L1
    lda.b at_pointer+4,x
    cmp.w #$00E8
    bcs .L1
    clc
    rts
.L1:
    sec
    rts

; @routine C0:6E9F RingMotionNext
; WHAT IT DOES: When every entry has left the screen or the middle is reached, goes on to what follows:
; the next ring opens, or the menu is over.
; HOW: $180C is still set only if no entry was drawn inside the screen this frame. Then the choice is
; remembered and the table at C0:6EE9 gives the next motion for the one that ended. Motion 3 has no next
; one. Motion 5 goes on only at the full radius. Motion 6 ends the ring: all its sprites go and a frame is
; waited.
; WAITS: for the vertical blank when the ring ends.
; Entry: two values that are handed on when nothing has ended. Exit: what the last routine leaves.
    %at($C06E9F, $C06E9F)
RingMotionNext:
    lda.w ring_out_of_sight
    beq .L3
    jsl RingRemember
    lda.w ring_motion
    rep #$10
    cmp.w #$0003
    beq .L3
    tay
    clc
    adc.w #$6EE9
    tax
    lda.l rules_data_bank,x
    and.w #$00FF
    tax
    lda.w ring_radius
    cpy.w #$0005
    bne .L1
    cmp.w #$0024
    beq .L2
    bra .L3
.L1:
    cpy.w #$0006
    bne .L2
    jsl RingHideSprites
    stz.w ring_motion
    jmp.w RingWaitFrame
.L2:
    stx.w ring_motion
    jsr.w RingOpenNext
.L3:
    jsl RingGlow
    rts

; The jump table of RingMove.
    %at($C06C0F, $C06C0F)
RingMotionTable:
    dw lo16(RingDraw)
    dw lo16(RingGrowOpen)
    dw lo16(RingGrowAway)
    dw lo16(RingShrinkOpen)
    dw lo16(RingShrinkAway)
    dw lo16(RingShrinkOpen)
    dw lo16(RingGrowAway)
