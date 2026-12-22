; What cannot be chosen: the entries of a ring that are shown grey, and bags with nothing in them.

; @routine D9:FC90 RingAreBagsEmpty
; WHAT IT DOES: Tells whether the party has nothing to show on the ring that is to open.
; HOW: A character's menu needs a piece of armor, one of 36 places in the bags; selling needs that or an
; item, 48 places. A place is empty from $FE on. In the other menus the answer is always no.
; WAITS: no.
; Entry: X and Y, handed back if no place is looked at. Exit: true if there is nothing; else X the place
; found and Y a count.
    %at($D9FC90, $D9FC90)
RingAreBagsEmpty:
    rep #$30
    sep #$20
    lda.w ring_menu_kind
    beq .L1
    cmp.b #$02
    bne .L4
    ldy.w #$0000
    bra .L2
.L1:
    ldy.w #$000C
.L2:
    ldx.w #$0024
.L3:
    lda.l names_and_pack,x
    cmp.b #$FE
    bcc .L4
    inx
    iny
    cpy.w #$0030
    bcc .L3
    lda.b #$00
    rtl
.L4:
    lda.b #$01
    rtl

; @routine D9:FCBD RingMarkRefusedFar
; WHAT IT DOES: Far door to the marking of what cannot be chosen.
; HOW: A call and a far return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D9FCBD, $D9FCBD)
RingMarkRefusedFar:
    jsr.w RingMarkRefused
    rtl

; @routine D9:FCC1 RingMarkRefused
; WHAT IT DOES: Marks the entries of the ring that cannot be chosen now.
; HOW: At the smith's these are the weapons whose level is 8 or as high as their orbs allow. Else, if bit 2
; of the second byte of the character's ailments is set, everything is refused; if not, the table at D9:FD10
; has a routine for each ring, with a mask of the ailments that forbid it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D9FCC1, $D9FCC1)
RingMarkRefused:
    rep #$30
    sep #$20
    lda.w ring_menu_kind
    cmp.b #$03
    bne .L5
    ldx.w #$0000
    txy
.L1:
    lda.l weapon_kinds_owned,x
    cmp.b #$FF
    beq .L4
    lda.l weapon_levels,x
    cmp.b #$08
    bcs .L2
    cmp.l weapon_orbs,x
    bcc .L3
.L2:
    jsr.w RingRefuseKeeping
.L3:
    iny
    iny
.L4:
    inx
    cpx.w #$0008
    bcc .L1
    rts
.L5:
    rep #$30
    lda.w ring_record
    tax
    sep #$20
    lda.l at_pointer+17,x
    bit.b #$04
    bne RingRefuseAll
    rep #$30
    lda.w ring_kind
    and.w #$00FF
    asl a
    asl a
    tax
    jmp.w (RingRefuseTable,x)

; @routine D9:FD2C RingRefuseMagic
; WHAT IT DOES: Marks what cannot be chosen on the ring of magic.
; HOW: The effect the character is under, in the first part of the actor's record, decides first: while power
; is gathered or a spell runs all is refused, but a number over the head ($40) does not count. Then the
; ailments are looked at as for the other rings.
; WAITS: no.
; Entry: the ring's place in the table. Exit: nothing.
    %at($D9FD2C, $D9FD2C)
RingRefuseMagic:
    rep #$30
    phx
    lda.w ring_record
    sec
    sbc.w #$0180
    tax
    sep #$20
    lda.l actor_effect,x
    plx
    cmp.b #$40
    beq RingRefuseByState
    bit.b #$E0
    bne RingRefuseForState

; @routine D9:FD46 RingRefuseByState
; WHAT IT DOES: Marks what the character's ailments forbid to choose.
; HOW: The word of ailments is kept at $1820 and compared with the ring's mask. If none forbids the ring,
; only the weapons need a closer look.
; WAITS: no.
; Entry: the ring's place in the table. Exit: nothing.
    %at($D9FD46, $D9FD46)
RingRefuseByState:
    rep #$30
    phx
    ldx.w ring_record
    lda.l at_pointer+16,x
    sta.w ring_scratch_word
    plx
    lda.l ring_refusal_ailments,x
    and.w ring_scratch_word
    bne RingRefuseForState
    sep #$20
    lda.w ring_kind
    cmp.b #$03
    beq RingRefuseWeapons
    jmp.w RingRefuseNothing

; @routine D9:FD69 RingRefuseForState
; WHAT IT DOES: Marks the entries of a ring that the ailments forbid.
; HOW: Of the settings only some are refused, by the ailment; of any other ring all are.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D9FD69, $D9FD69)
RingRefuseForState:
    sep #$20
    lda.w ring_kind
    dec a
    dec a
    beq RingRefuseSettings

; @routine D9:FD72 RingRefuseAll
; WHAT IT DOES: Marks every entry of the ring as refused.
; HOW: All sixteen words, whether there is an entry or not.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D9FD72, $D9FD72)
RingRefuseAll:
    rep #$30
    ldx.w #$0000
.L1:
    jsr.w RingRefuseEntry
    inx
    inx
    cpx.w #$0020
    bcc .L1
    rts

; @routine D9:FD82 RingRefuseWeapons
; WHAT IT DOES: Marks the weapons that the character cannot take.
; HOW: A weapon that somebody holds is refused while the byte at $1C of the holder's record is not 0, as it
; is during a strike. While the Mana Magic works the boy can take nothing but the sword, and the others
; anything but it. Original
; bugs: the time of the same one of the two Mana Magic spells is asked for twice; and for the boy a kind of
; weapon the party does not have takes an entry all the same, so that the marks after it are one too far.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D9FD82, $D9FD82)
RingRefuseWeapons:
    rep #$30
    ldx.w #$0000
    txy
.L1:
    sep #$20
    lda.l mana_magic_timers
    beq .L3
    lda.l mana_magic_timers
    beq .L3
    lda.w ring_character
    bne .L2
    cpx.w #$0001
    beq .L3
    bra .L4
.L2:
    cpx.w #$0001
    bne .L3
    lda.l weapon_kinds_owned,x
    cmp.b #$FF
    beq .L6
    bra .L4
.L3:
    sep #$20
    lda.l weapon_kinds_owned,x
    cmp.b #$FF
    beq .L6
    and.b #$C0
    beq .L5
    phx
    rep #$20
    and.w #$00FF
    asl a
    asl a
    sec
    sbc.w #$0100
    asl a
    tax
    sep #$20
    lda.l object_deed,x
    plx
    cmp.b #$00
    beq .L5
.L4:
    jsr.w RingRefuseKeeping
.L5:
    iny
    iny
.L6:
    inx
    cpx.w #$0008
    bcc .L1
    rts

; @routine D9:FDE4 RingRefuseSettings
; WHAT IT DOES: Marks the settings that the character's ailments forbid.
; HOW: Each of the seven has a mask of ailments of its own.
; WAITS: no.
; Entry: nothing; the ailments are at $1820. Exit: nothing.
    %at($D9FDE4, $D9FDE4)
RingRefuseSettings:
    rep #$30
    ldx.w #$0000
.L1:
    lda.l setting_refusal_ailments,x
    and.w ring_scratch_word
    beq .L2
    jsr.w RingRefuseEntry
.L2:
    inx
    inx
    cpx.w #$000E
    bcc .L1

; @routine D9:FDFC RingRefuseNothing
; WHAT IT DOES: Nothing: on the rings of armor everything can be chosen.
; HOW: A return, which other ways end in too.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($D9FDFC, $D9FDFC)
RingRefuseNothing:
    rts

; @routine D9:FDFD RingRefuseKeeping
; WHAT IT DOES: Marks one entry as refused for a loop that needs its registers again.
; HOW: Saves them round the call.
; WAITS: no.
; Entry: twice the entry's number. Exit: nothing.
    %at($D9FDFD, $D9FDFD)
RingRefuseKeeping:
    phx
    php
    rep #$30
    tyx
    jsr.w RingRefuseEntry
    plp
    plx
    rts

; @routine D9:FE08 RingRefuseEntry
; WHAT IT DOES: Marks one entry of the ring as one that cannot be chosen.
; HOW: Bit 14 of its word at $18A0, which makes its icon grey too.
; WAITS: no.
; Entry: twice the entry's number. Exit: nothing.
    %at($D9FE08, $D9FE08)
RingRefuseEntry:
    lda.w ring_entry_marks,x
    ora.w #$4000
    sta.w ring_entry_marks,x
    rts

; The jump table of RingMarkRefused.
    %at($D9FD10, $D9FD10)
RingRefuseTable:
    dw lo16(RingRefuseByState)
    skip 2
    dw lo16(RingRefuseMagic)
    skip 2
    dw lo16(RingRefuseByState)
    skip 2
    dw lo16(RingRefuseByState)
    skip 2
    dw lo16(RingRefuseNothing)
    skip 2
    dw lo16(RingRefuseNothing)
    skip 2
    dw lo16(RingRefuseNothing)
    skip 2
