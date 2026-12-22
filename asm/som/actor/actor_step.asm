; What every actor of bank C2 does each frame: its movement, its height, and the small actors' turn.

; @routine C2:11F4 ActorStep
; WHAT IT DOES: Moves an actor for one frame, unless something holds it still.
; HOW: An actor with bit 0 of its flags rises and falls first. Then its movement routine is run through the
; address in its record. That is left out while bit 0 of $CFFF is set, while the text wants the window's map
; sent, while the byte at $60 of the record is $C0, and when the address is 0.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C211F4, $C211C9)
ActorStep:
    lda.w actor_flags,x
    bit.w #$0001
    beq .L1
    jsr.w ActorFall
.L1:
    lda.l actors_halted
    bit.w #$0001
    bne .L2
    lda.w text_status
    bit.w #$0040
    bne .L2
    lda.w actor_effect,x
    and.w #$00FF
    cmp.w #$00C0
    beq .L2
    lda.w actor_move_routine,x
    beq .L2
    sta.b actor_script
    jmp.w (actor_script)
.L2:
    rts

; @routine C2:1226 ActorFall
; WHAT IT DOES: Moves an actor up or down through the air and lets gravity work on its speed.
; HOW: Height and speed are 32 bits, the upper half whole dots. Below the ground both become 0. The pull is
; added to the speed afterwards, also on the ground.
; WAITS: no.
; Entry: self, the actor's record. Exit: nothing.
    %at($C21226, $C211FB)
ActorFall:
    lda.w actor_rise_part,x
    clc
    adc.w actor_altitude_part,x
    sta.w actor_altitude_part,x
    lda.w actor_rise,x
    adc.w actor_altitude,x
    sta.w actor_altitude,x
    bpl .L1
    stz.w actor_altitude_part,x
    stz.w actor_altitude,x
    stz.w actor_rise_part,x
    stz.w actor_rise,x
.L1:
    lda.w actor_rise_part,x
    clc
    adc.w leap_pull_part
    sta.w actor_rise_part,x
    lda.w actor_rise,x
    adc.w leap_pull
    sta.w actor_rise,x
    rts

; @routine C2:133F ActorStepBetween
; WHAT IT DOES: Moves and draws those of the nine actors that are in use, each every second time, so that
; they flicker instead of taking sprites from the others.
; HOW: The word at $8C of a record is 0 for an actor this routine leaves alone; its bit 1 is turned over at
; each call and the actor is handled when it comes out set. While bit 6 of $ED is set all are handled and
; nothing is turned over. The number of the next free sprite is taken from the sprite table's offset and put
; back after.
; WAITS: no.
; Entry: nothing. Exit: 9, the count of actors.
    %at($C2133F, $C21314)
ActorStepBetween:
    lda.w actor_step_flags
    lsr a
    lsr a
    sta.b actor_next_sprite
    lda.w actor_hit_by
    sta.b unread_sprite_high_place
    lda.w #$0080
    sta.b unread_sprite_constant
    ldy.w #$0000
.L1:
    tya
    xba
    asl a
    clc
    adc.w #$E600
    sta.b actor_now
    tax
    lda.w actor_every_other_frame,x
    beq .L3
    lda.w map_has_fights
    bit.w #$0040
    bne .L2
    lda.w actor_every_other_frame,x
    eor.w #$0002
    sta.w actor_every_other_frame,x
    bit.w #$0002
    beq .L3
.L2:
    phy
    jsr.w ActorStep
    jsr.w ActorShow
    ply
.L3:
    iny
    cpy.w #$0009
    bne .L1
    lda.b actor_next_sprite
    asl a
    asl a
    sta.w actor_step_flags
    lda.w #$0001
    sta.w unread_actors_drawn_mark
    rts
