; Whom a spell or an item goes to: the list of possible targets and the choice among them.
; $1812 to $1816 hold the records of up to three targets, 0 for none, and $1818 says whether all of them
; can be meant at once. $1822 is the address of the entry now chosen.

; @routine D0:DA60 RingListTargets
; WHAT IT DOES: Makes the list of those a spell or an item can go to.
; HOW: Looks at the three characters or at the three enemies. With a single target there is no choice of
; all at once.
; WAITS: no.
; Entry: nothing. Exit: how many there are, and whether there is none; two registers as they are left.
    %at($D0DA60, $D0DA5D)
RingListTargets:
    rep #$10
    sep #$20
    ldx.w #$FFFF
    lda.w target_kind
    bit.b #$01
    bne .L1
    dex
.L1:
    stx.w ring_target_all
    ldx.w #$E000
    lda.w target_kind
    bpl .L2
    ldx.w #$E600
.L2:
    rep #$20
    stz.w ring_target_count
    ldy.w #$1812
    jsr.w RingAddTarget
    jsr.w RingAddTarget
    jsr.w RingAddTarget
    lda.w ring_target_count
    and.w #$00FF
    dec a
    bne .L3
    pha
    lda.w #$FFFE
    sta.w ring_target_all
    pla
.L3:
    inc a
    rtl

; @routine D0:DAA1 RingAddTarget
; WHAT IT DOES: Puts a character or an enemy into the list of targets if he can be one.
; HOW: He must be in play and well on the screen. The medical herb needs an ailment it heals, the cup of
; wishes and spell $21 one who has fallen, all else one who has not. Bit 6 of $1842 allows only the boy,
; and only while the weapon at $CC55 is his. An enemy of a kind from $80 on can be a target only with bit
; 5, and then only kind $EA. The kinds $54 and $55 can be targets even when marked as dead.
; WAITS: no.
; Entry: the record, the place in the list. Exit: the next of both.
    %at($D0DAA1, $D0DA9E)
RingAddTarget:
    rep #$30
    phx
    lda.w #$0000
    sta.w at_pointer,y
    lda.l at_pointer+32,x
    cmp.w #$0008
    bcc .L2
    cmp.w #$00F8
    bcs .L2
    lda.l actor_screen_y,x
    cmp.w #$00D8
    bcs .L2
    sep #$20
    lda.l at_pointer,x
    dec a
    bne .L2
    cpx.w #$E600
    bcc .L3
    lda.w target_kind
    bpl .L1
    lda.l actor_kind,x
    bpl .L8
.L1:
    lda.b #$20
    bit.w target_kind
    beq .L2
    lda.l actor_kind,x
    cmp.b #$EA
    beq .L9
.L2:
    bra .L10
.L3:
    lda.b #$40
    bit.w target_kind
    beq .L4
    cpx.w #$E000
    bne .L10
    lda.l weapon_kinds_owned+1
    and.b #$C0
    cmp.b #$40
    bne .L10
.L4:
    lda.w ring_kind
    bne .L6
    lda.w menu_action_what
    cmp.b #$04
    beq .L5
    cmp.b #$05
    bra .L7
.L5:
    rep #$20
    lda.l actor_condition,x
    bit.w #$73FC
    beq .L10
    sep #$20
    bra .L9
.L6:
    dec a
    bne .L8
    lda.w ring_spell
    cmp.b #$21
.L7:
    bne .L8
    lda.l actor_condition+1,x
    bpl .L10
    bra .L9
.L8:
    lda.l actor_kind,x
    cmp.b #$54
    beq .L9
    cmp.b #$55
    beq .L9
    lda.l actor_condition+1,x
    bmi .L10
.L9:
    inc.w ring_target_count
    rep #$20
    txa
    sta.w at_pointer,y
.L10:
    rep #$20
    iny
    iny
    pla
    clc
    adc.w #$0200
    tax
    rts

; @routine D0:DB58 RingChooseTarget
; WHAT IT DOES: Lets the player choose a target from the list.
; HOW: Begins with the character whose ring it is, if he can be one, else with the first in the list.
; Waits until the button that opened the choice is up, then goes on into the loop for the pad.
; WAITS: for the vertical blank, until a choice is made or called off.
; Entry: a value handed on. Exit: whether one was chosen ($1822 is where it stands in the list); two
; registers as they are left.
    %at($D0DB58, $D0DB55)
RingChooseTarget:
    jsl RingSoundAccept
    jsl RingHideSprites
    sep #$30
    lda.w target_kind
    bmi .L1
    lda.w ring_character
    asl a
    tax
    rep #$30
    lda.w ring_motion,x
    php
    txa
    clc
    adc.w #$1812
    plp
    bne .L2
.L1:
    rep #$30
    lda.w #$1812
    ldx.w ring_motion
    bne .L2
    lda.w #$1814
    ldx.w ring_step
    bne .L2
    lda.w #$1816
.L2:
    sta.w ring_scratch
    sta.w ring_owner_record
    stz.w ring_opener_record
    jsr.w RingNextTarget
    sep #$20
    lda.b #$20
    tsb.w ring_pick_flags
    lda.b #$04
    tsb.w ring_flags
.L3:
    jsl RingFrameFar
    jsr.w RingMarkTargets
    rep #$20
    lda.w ring_pad
    bmi .L3

; @routine D0:DBB5 RingTargetButtons
; WHAT IT DOES: One frame of the choice of a target: takes it, calls it off, or goes to the next one.
; HOW: The choice ends with bit 5 of $1803 clear. Called off, the ring flies in again first. Up and left
; go back in the list, down and right go on; then the routines behind wait until the pad is let go and
; come back here.
; WAITS: for the vertical blank, until a choice is made or called off.
; Entry: a word of which the high byte is handed on, a value handed on. Exit: whether one was chosen; the
; low byte of the word is then 0; two registers as they are left.
    %at($D0DBB5, $D0DBB2)
RingTargetButtons:
    jsl RingFrameFar
    jsr.w RingMarkTargets
    sep #$20
    lda.w ring_pad_high
    bit.b #$40
    bne .L1
    bit.b #$80
    beq .L3
    lda.b #$00
.L1:
    pha
    lda.b #$20
    trb.w ring_pick_flags
    pla
    rep #$20
    bit.w #$0040
    beq .L2
    php
    jsl RingMakeAndSettle
    plp
.L2:
    rtl
.L3:
    sep #$20
    lda.w ring_pad_high
    ldx.w #$FFFE
    bit.b #$0A
    bne .L4
    ldx.w #$0002
    bit.b #$05
    beq RingTargetAgain
.L4:
    jsl RingSoundTarget
    lda.b #$04
    tsb.w ring_flags
    stx.w ring_opener_record
    jsr.w RingNextTarget

; @routine D0:DC02 RingTargetWaitUp
; WHAT IT DOES: Waits until the pad is let go and goes back to the choice of a target.
; HOW: Goes on marking the target in each frame. The button that calls the choice off does not hold it up.
; WAITS: for the vertical blank, until the pad is let go, and then as the choice does.
; Entry: a word of which the high byte is handed on, a value handed on. Exit: as the choice.
    %at($D0DC02, $D0DBFF)
RingTargetWaitUp:
    jsl RingFrameFar
    jsr.w RingMarkTargets
    sep #$20
    lda.w ring_pad_high
    and.b #$8F
    bne RingTargetWaitUp

; @routine D0:DC12 RingTargetAgain
; WHAT IT DOES: Goes back to the choice of a target for the next frame.
; HOW: A single branch to it.
; WAITS: as the choice does.
; Entry: a word of which the high byte is handed on, a value handed on. Exit: as the choice.
    %at($D0DC12, $D0DC0F)
RingTargetAgain:
    bra RingTargetButtons

; @routine D0:DC14 RingNextTarget
; WHAT IT DOES: Goes to the next target in the list, or the one before, and marks it.
; HOW: The list is a ring of four entries, the last one for all at once; empty ones are passed over. The
; step at $1840 is 2, -2, or 0 for the first time. Coming back to an empty entry where the choice began,
; the original would go into the wait with the wrong return address on the stack; the choice begins at an
; entry that is not empty, so it never does.
; WAITS: no.
; Entry: a value handed on. Exit: what the marking leaves.
    %at($D0DC14, $D0DC11)
RingNextTarget:
    rep #$30
    lda.w ring_opener_record
    clc
    adc.w ring_scratch
    ldx.w #$1812
    cmp.w #$181A
    bcs .L1
    tax
    cmp.w #$1812
    bcs .L1
    ldx.w #$1818
.L1:
    stx.w ring_scratch
    lda.b at_pointer,x
    bne .L2
    lda.w ring_scratch
    cmp.w ring_owner_record
    beq RingTargetWaitUp
    bra RingNextTarget
.L2:
    cmp.w #$FFFE
    beq RingNextTarget

; @routine D0:DC44 RingMarkTargets
; WHAT IT DOES: Shows the mark at the chosen target, or at all of them.
; HOW: Takes the three marks off the screen first. For all at once they are shown in every other frame;
; $181E counts 0 and 1.
; WAITS: no.
; Entry: a value handed on. Exit: the last mark's word or 0; two registers as they are left.
    %at($D0DC44, $D0DC41)
RingMarkTargets:
    lda.w #$082C
    sta.w ring_sprite_next
    jsl RingHideMarks
    ldx.w ring_scratch
    lda.b at_pointer,x
    inc a
    bne .L2
    lda.w ring_radius
    inc a
    cmp.w #$0002
    bcc .L1
    lda.w #$0000
.L1:
    sta.w ring_radius
    beq .L3
    ldx.w #$1812
    jsr.w RingMarkTarget
    jsr.w RingMarkTarget
.L2:
    jsr.w RingMarkTarget
.L3:
    rts

; @routine D0:DC74 RingMarkTarget
; WHAT IT DOES: Puts the mark's sprite beside one target.
; HOW: Above its head, four dots to the right; near the right edge the mark is turned round and stands on
; the left. $1832 is where the next sprite goes.
; WAITS: no.
; Entry: the place in the list, a value handed on. Exit: the sprite's second word, or 0 without a target;
; the next place in the list; the mark's tile, or the value handed on.
    %at($D0DC74, $D0DC71)
RingMarkTarget:
    phx
    lda.b at_pointer,x
    beq .L2
    tax
    sep #$20
    lda.l actor_screen_y,x
    sec
    sbc.b #$16
    sec
    sbc.l pads_held+3,x
    xba
    ldy.w #$0120
    lda.l at_pointer+32,x
    clc
    adc.b #$04
    cmp.b #$F0
    bcc .L1
    sec
    sbc.b #$18
    ldy.w #$4120
.L1:
    rep #$20
    ldx.w ring_sprite_next
    sta.b at_pointer,x
    inx
    inx
    lda.w #$0001
    jsl RingMarkColoursFar
    sta.b at_pointer,x
    tya
    clc
    adc.b at_pointer,x
    sta.b at_pointer,x
    inx
    inx
    stx.w ring_sprite_next
.L2:
    plx
    inx
    inx
    rts
