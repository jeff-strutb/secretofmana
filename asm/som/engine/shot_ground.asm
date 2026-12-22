; The ground under a shot: its height, and fields that a shot sets off.

; @routine C2:C171 ObjectShotAddGround
; WHAT IT DOES: Adds the height of the ground to the height of a new shot.
; HOW: The high byte of the height is cleared; from then on it counts the frames after a hit.
; WAITS: no.
; Entry: the shot's record. Exit: nothing.
    %at($C2C171, $C2C171)
ObjectShotAddGround:
    jsr.w ObjectShotGroundHeight
    sep #$20
    clc
    adc.w missile_height,y
    sta.w missile_height,y
    lda.b #$00
    sta.w missile_lies_time,y
    rts

; @routine C2:C183 ObjectShotOverGround
; WHAT IT DOES: Tells how high the ground under a flying shot is, and lets a shot set off a field that waits
; for one.
; HOW: Only shots of a hero whom a player leads do that, while no event runs. Such a field has $F in the high
; half of its third byte; the other half and the fourth byte are the number of the event. The shot ends
; there. For the kinds from 3 on the ground counts as flat.
; WAITS: no.
; Entry: the object's record, the shot's record. Exit: the height, $FF for a shot that has set off an event.
    %at($C2C183, $C2C183)
ObjectShotOverGround:
    sep #$20
    lda.w object_player,x
    phx
    php
    jsr.w ObjectShotField
    xba
    plp
    beq .L1
    lda.b event_state
    bne .L1
    lda.l map_fields+2,x
    and.b #$F0
    cmp.b #$F0
    beq .L3
.L1:
    plx
    lda.w missile_kind,y
    cmp.b #$03
    xba
    bcc .L2
    lda.b #$00
.L2:
    rts
.L3:
    lda.l map_fields+3,x
    xba
    lda.l map_fields+2,x
    asl a
    asl a
    asl a
    asl a
    rep #$20
    lsr a
    lsr a
    lsr a
    lsr a
    plx
    stx.b led_hero
    phy
    jsl low(EventStartFar)
    ply
    sep #$20
    lda.b #$00
    sta.w missile_kind,y
    lda.b #$FF
    rts

; @routine C2:C1D1 ObjectShotGroundHeight
; WHAT IT DOES: Tells how high the ground under a shot is.
; HOW: Looks at the field and forgets where its bytes are.
; WAITS: no.
; Entry: the shot's record. Exit: the height.
    %at($C2C1D1, $C2C1D1)
ObjectShotGroundHeight:
    phx
    jsr.w ObjectShotField
    plx
    rts

; @routine C2:C1D7 ObjectShotField
; WHAT IT DOES: Looks up the field of the map under a shot.
; HOW: The first layer is at $7F:0000 with its ground at $7F:B800, the second at $7F:4000 and $7F:BC00. A row
; has 128 fields of 16 dots, a tile four bytes of ground, whose first has the height in bits 4 and 5.
; WAITS: no.
; Entry: the shot's record. Exit: the height, 0 to 48; in x where the ground's bytes are in bank 7F.
    %at($C2C1D7, $C2C1D7)
ObjectShotField:
    sep #$20
    ldx.w #$B800
    stx.b scratch_k
    ldx.w #$0000
    lda.w missile_way,y
    asl a
    bcc .L1
    ldx.w #$BC00
    stx.b scratch_k
    ldx.w #$4000
.L1:
    stx.b scratch_m
    rep #$20
    lda.w missile_x,y
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b scratch_o
    lda.w missile_y,y
    and.w #$0FF0
    asl a
    asl a
    asl a
    ora.b scratch_o
    clc
    adc.b scratch_m
    tax
    lda.l map_fields,x
    and.w #$00FF
    asl a
    asl a
    clc
    adc.b scratch_k
    tax
    sep #$20
    lda.l map_fields,x
    and.b #$30
    rts
