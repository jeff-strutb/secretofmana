; One frame of the actors of this bank: each of the nine records gets its turn.

; @routine C2:01F9 ActorRunFrame
; WHAT IT DOES: Runs all actors for one frame and lets go the spell one of them has ready.
; HOW: If an actor left its record in $0360 and no picture pieces wait to be sent, bank C0 is asked about the
; spell; if it answers 0, the actor's $60 is cleared and bank C1 casts it. $0360 is cleared in both cases.
; WAITS: as the actors' routines do.
; Entry: y, a leftover. Exit: the registers as they are left; of the first only the high byte counts.
    %at($C201F9, $C201F9)
ActorRunFrame:
    php
    phd
    phb
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$30
    lda.w #$0200
    tcd
    jsr.w ActorRunAll
    lda.w spell_caster
    beq .L2
    lda.w tile_copies
    and.w #$00FF
    bne .L2
    ldx.w spell_caster
    jsl StatusDoorPairHit
    and.w #$00FF
    bne .L1
    lda.w spell_caster
    tax
    stz.w actor_effect,x
    and.w #$1FFF
    tax
    jsl low(EffectDoorCastSpell)
.L1:
    stz.w spell_caster
.L2:
    plb
    pld
    plp
    rtl

; @routine C2:0363 ActorBarHeroes
; WHAT IT DOES: Lets the first three actors keep the characters from walking through them.
; HOW: Makes each one with a first byte that is not 0 the running actor and calls the routine for one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20363, $C20363)
ActorBarHeroes:
    php
    phd
    phb
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$30
    lda.w #$0200
    tcd
    ldy.w #$0000
.L1:
    tya
    xba
    asl a
    clc
    adc.w #$E600
    tax
    stx.b actor_now
    lda.w actor_in_use,x
    and.w #$00FF
    beq .L2
    phy
    jsr.w ActorStopHeroes
    ply
.L2:
    iny
    cpy.w #$0003
    bne .L1
    plb
    pld
    plp
    rtl

; @routine C2:0DB2 ActorRunAll
; WHAT IT DOES: Gives each of the nine records its turn.
; HOW: Notes the number at $56, against which actors compare theirs; when it is 0 the turning layer's
; table is copied first. The list of picture pieces to send is emptied.
; WAITS: as the actors' routines do.
; Entry: y, a leftover. Exit: leftovers.
    %at($C20DB2, $C20D87)
ActorRunAll:
    stz.w unread_cleared_each_frame
    sep #$20
    lda.w actor_hero_distances+6
    sta.w actor_place_now
    bne .L1
    jsr.w ActorCopyLineTable
.L1:
    stz.b tile_copies
    ldx.w #$0000

; @routine C2:0DC7 ActorTakeTurn
; WHAT IT DOES: The turn of one record, then those of the ones after it.
; HOW: A record in use becomes the running actor: its number goes to $028B, its address to $0287, the address
; of its picture pieces to $0289. Without flag $4000 it only has a turn if the low two bits of its $99 are
; those of $02C9. With flag $2000 (shadows and the like) its routine is run at once. Any other one that is
; past its first state stands still while bit 0 of $CFFF or bit 6 of $1D04 is set; then the distances to
; the characters and the blows are worked out and its routine is run.
; WAITS: as the actor's routine does.
; Entry: number, the record's; y, a leftover. Exit: leftovers.
    %at($C20DC7, $C20D9C)
ActorTakeTurn:
    lda.w actor_taken,x
    beq ActorNextTurn
    phx
    rep #$20
    txa
    sta.b actor_now_number
    xba
    asl a
    clc
    adc.w #$E600
    tax
    stx.b actor_now
    lda.b actor_now_number
    xba
    lsr a
    clc
    adc.w #$F800
    sta.b actor_pieces_now
    lda.w actor_look,x
    bit.w #$4000
    bne .L1
    lda.w actor_look+1,x
    eor.w actor_place_now
    and.w #$0003
    bne ActorTurnOver
.L1:
    lda.w actor_look,x
    bit.w #$2000
    bne .L3
    lda.w actor_state,x
    beq .L2
    lda.l actors_halted
    bit.w #$0001
    bne ActorTurnOver
    lda.w text_status
    bit.w #$0040
    bne ActorTurnOver
.L2:
    jsr.w ActorNoteDistances
    jsr.w EnemyCheckBlows
    ldx.b actor_now
.L3:
    jsr.w ActorRunRoutine

; @routine C2:0E21 ActorEndTurn
; WHAT IT DOES: What follows an actor's own routine: it is taken out of play or its picture goes on.
; HOW: If the routine said the actor is done, the first word of the record, $8C and the mark at $0E60 are
; cleared. If not, the animation and the layer's place are seen to.
; WAITS: no.
; Entry: y, a leftover; gone, what the routine said; number, the record's. Exit: leftovers.
    %at($C20E21, $C20DF6)
ActorEndTurn:
    ldx.b actor_now
    bcc .L1
    stz.w actor_in_use,x
    stz.w actor_every_other_frame,x
    plx
    sep #$20
    stz.w actor_taken,x
    bra ActorNextTurn
.L1:
    jsr.w ActorAfterRoutine

; @routine C2:0E36 ActorTurnOver
; WHAT IT DOES: Goes on to the next record after an actor's turn.
; HOW: The original gets the record's number back from the stack.
; WAITS: as the actors that follow do.
; Entry: y, a leftover; number, the record's. Exit: leftovers.
    %at($C20E36, $C20E0B)
ActorTurnOver:
    plx
    sep #$20

; @routine C2:0E39 ActorNextTurn
; WHAT IT DOES: Gives the next record its turn, or ends after the ninth.
; HOW: Counts up; the rest of the loop is in the routine for one record.
; WAITS: as the actors that follow do.
; Entry: number, the record's; y, a leftover. Exit: 9 and a leftover.
    %at($C20E39, $C20E0E)
ActorNextTurn:
    inx
    cpx.w #$0009
    bne ActorTakeTurn
    rep #$20
    rts

; @routine C2:0E42 ActorAfterRoutine
; WHAT IT DOES: Notes the place of an actor drawn as a layer and lets the animation go on.
; HOW: With flag 8 its place, with half its height taken off, goes to $0FB0 and $0FB2. With flag $800 it
; has an animation.
; WAITS: no.
; Entry: self, the actor's record; y, a leftover. Exit: a leftover.
    %at($C20E42, $C20E17)
ActorAfterRoutine:
    lda.w actor_look,x
    bit.w #$0008
    beq .L1
    lda.w actor_map_x,x
    sta.w actor_layer_x
    lda.w actor_altitude,x
    lsr a
    eor.b word_ones
    inc a
    clc
    adc.w actor_map_y,x
    sta.w actor_layer_y
.L1:
    lda.w actor_look,x
    bit.w #$0800
    beq .L2
    jsr.w ActorAnimate
.L2:
    rts

; @routine C2:0E6A ActorCopyLineTable
; WHAT IT DOES: Copies the table of 77 bytes that $02CB points to, in bank C1, to $0F55.
; HOW: Through the work RAM port. Afterwards $0FA8 is 0 and $0FAA is $30.
; WAITS: no.
; Entry: nothing. Exit: 77, a leftover.
    %at($C20E6A, $C20E3F)
ActorCopyLineTable:
    lda.b #$C1
    sta.b actor_script+2
    lda.b #$00
    sta.l WMADDH
    rep #$20
    lda.w #$0F55
    sta.l WMADDL
    lda.b tile_slot_start_table
    sta.b actor_script
    sep #$30
    ldy.b #$00
.L1:
    lda.b [actor_script],y
    sta.l WMDATA
    iny
    cpy.b #$4D
    bne .L1
    stz.w tile_slots_first_end
    lda.b #$30
    sta.w tile_slots_second_end
    rep #$10
    rts

; @routine C2:0E9B ActorNoteDistances
; WHAT IT DOES: Notes in an actor's record how far and in which direction each of the three characters is.
; HOW: Three bytes a character from $50 on: the distance across, the one down, both $80 at most, and the
; side: bit 7 the character is to the right, bit 6 it is further down.
; WAITS: no.
; Entry: self, the actor's record. Exit: $600, a leftover.
    %at($C20E9B, $C20E70)
ActorNoteDistances:
    stz.w actor_hero_distances+2,x
    stz.w actor_hero_distances+5,x
    lda.w actor_map_x,x
    sta.b multiply_a
    lda.w actor_map_y,x
    sta.b multiply_b
    ldy.w #$0000
.L1:
    lda.b multiply_a
    sec
    sbc.w object_x,y
    bmi .L3
    cmp.w #$0080
    bcc .L2
    lda.w #$0080
.L2:
    sep #$20
    sta.w actor_hero_distances,x
    rep #$20
    bra .L5
.L3:
    eor.w #$FFFF
    inc a
    cmp.w #$0080
    bcc .L4
    lda.w #$0080
.L4:
    sep #$20
    sta.w actor_hero_distances,x
    lda.b #$80
    sta.w actor_hero_distances+2,x
    rep #$20
.L5:
    lda.b multiply_b
    sec
    sbc.w object_y,y
    bmi .L7
    cmp.w #$0080
    bcc .L6
    lda.w #$0080
.L6:
    sep #$20
    sta.w actor_hero_distances+1,x
    rep #$20
    bra .L9
.L7:
    eor.w #$FFFF
    inc a
    cmp.w #$0080
    bcc .L8
    lda.w #$0080
.L8:
    sep #$20
    sta.w actor_hero_distances+1,x
    lda.b #$40
    ora.w actor_hero_distances+2,x
    sta.w actor_hero_distances+2,x
    rep #$20
.L9:
    txa
    clc
    adc.w #$0003
    tax
    tya
    clc
    adc.w #$0200
    tay
    cmp.w #$0600
    bcc .L1
    ldx.b actor_now
    rts

; @routine C2:0F27 EnemyCheckBlows
; WHAT IT DOES: Finds who strikes whom around the running actor and settles what follows.
; HOW: Looks first for a character it strikes, then for one that strikes it, and asks bank C0 for the
; outcome: 1 a routine of bank C1 is given the actor and the two numbers that came with it, 2 the actor may
; show that it was struck. Anything else is nothing.
; WAITS: as the routines of the other banks do.
; Entry: y, a leftover. Exit: a leftover.
    %at($C20F27, $C20EFC)
EnemyCheckBlows:
    ldx.b actor_now
    jsr.w EnemyCheckStrikes
    jsr.w EnemyCheckStruck
    jsl StatusDoorActorStruck
    sta.b product_low
    and.w #$00FF
    beq .L2
    cmp.w #$0001
    beq .L1
    cmp.w #$0002
    bne .L2
    jsr.w EnemyShowStruck
    rts
.L1:
    stx.b multiply_a
    sty.b multiply_b
    lda.b actor_now
    and.w #$1FFF
    tax
    lda.b multiply_a
    jsl low(EffectShowNumber)
.L2:
    rts

; @routine C2:0F59 EnemyShowStruck
; WHAT IT DOES: Marks the running actor as struck and lets its colours flash.
; HOW: Only when the outcome's high byte is 8 or 9. Bits 4 to 6 of $34 are copied one place up, bit 0 is
; set for the actor's own routine to find, and $C0 at $0100 of the record orders the colours.
; WAITS: no.
; Entry: nothing; $0256 is the outcome. Exit: nothing.
    %at($C20F59, $C20F2E)
EnemyShowStruck:
    lda.b product_low
    xba
    and.w #$00FF
    cmp.w #$0008
    beq .L1
    cmp.w #$0009
    bne .L2
.L1:
    sep #$20
    ldx.b actor_now
    lda.w actor_struck_marks,x
    and.b #$70
    asl a
    ora.b #$01
    ora.w actor_struck_marks,x
    sta.w actor_struck_marks,x
    lda.b #$C0
    sta.w actor_colour_order,x
    rep #$20
.L2:
    rts

; @routine C2:0F83 ActorRunRoutine
; WHAT IT DOES: Runs an actor's state routine.
; HOW: Counts up its two frame counters, $96 and $AD, and jumps through the address at $8E of the record.
; WAITS: as the actor's routine does.
; Entry: self, the actor's record; y, a leftover. Exit: true if the actor is done with.
    %at($C20F83, $C20F58)
ActorRunRoutine:
    inc.w actor_frames,x
    inc.w actor_rested,x
    lda.w actor_routine,x
    sta.b actor_script
    jmp.w (actor_script)
