; The flight's landings: whether the ground allows one, and which map lies there.

; @routine C0:8159 FlightTryToLand
; WHAT IT DOES: Tries to land where the flight is, and begins to if the ground is good for it.
; HOW: The tile of the world map under the flyer is looked up. Tiles $A0 to $AF
; are the ground that comes out of the mist: $A0 to $AE only count when bit 7
; of $E3 is set, $AF when bit 6 is, else no landing. For every sixteenth of the
; world, 1024 dots square, a table has a bit for each tile, set where no landing is
; possible. While the view still fades the press of R is made up, and the
; landing has to be tried again. A landing goes to the view from above and
; starts the spin down at $FE.
; WAITS: no.
; Entry: a not used. Exit: nothing.
    %at($C08159, $C08159)
FlightTryToLand:
    sep #$30
    lda.b world_y+1
    and.b #$0C
    sta.b scratch_a
    lda.b world_x+1
    lsr a
    lsr a
    and.b #$03
    ora.b scratch_a
    asl a
    asl a
    asl a
    sta.b scratch_a
    asl a
    clc
    adc.b scratch_a
    xba
    rol a
    and.b #$01
    xba
    rep #$30
    sta.b scratch_a
    lda.b world_x
    lsr a
    lsr a
    lsr a
    and.w #$01FF
    sta.b scratch_c
    lda.b world_y
    lsr a
    lsr a
    and.w #$00FE
    xba
    ora.b scratch_c
    tax
    lda.l map_fields,x
    and.w #$00FF
    cmp.w #$00A0
    bcc .L2
    cmp.w #$00AF
    bne .L1
    bit.b screen_effects
    bvc .L5
    bvs .L2
.L1:
    bcs .L2
    bit.b screen_effects
    bpl .L5
.L2:
    sta.b scratch_c
    lsr a
    lsr a
    lsr a
    clc
    adc.b scratch_a
    tax
    sep #$20
    lda.l landing_forbidden,x
    sep #$10
    sta.b scratch_a
    lda.b scratch_c
    and.b #$07
    tax
    lda.b scratch_a
    cpx.b #$00
    beq .L4
.L3:
    lsr a
    dex
    bne .L3
.L4:
    and.b #$01
    beq .L6
.L5:
    rts
.L6:
    sep #$30
    lda.b #$03
    bit.b flight_view
    beq .L7
    lda.b #$10
    tsb.b pads_pressed
    rts
.L7:
    lda.b flight_view
    bmi .L8
    ora.b #$01
    sta.b flight_view
.L8:
    lda.b #$80
    sta.b flight_spin

; @routine C0:81ED FlightFindMapBelow
; WHAT IT DOES: Chooses the map that lies below the flyer, and how it is entered.
; HOW: The world is 16 by 16 squares of 256 dots; the square's number is the row
; times 16 plus the column. $E8 is set to 1, a sign for the map that is
; entered.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C081ED, $C081ED)
FlightFindMapBelow:
    sep #$30
    lda.b #$01
    sta.b map_arrival_kind
    lda.b world_y+1
    and.b #$0C
    sta.b scratch_a
    lda.b world_x+1
    and.b #$0C
    lsr a
    lsr a
    ora.b scratch_a
    asl a
    asl a
    asl a
    asl a
    sta.b scratch_a
    stz.b scratch_b
    rep #$20
    sep #$30
    lda.b world_y+1
    and.b #$03
    asl a
    asl a
    sta.b scratch_c
    lda.b world_x+1
    and.b #$03
    ora.b scratch_c
    rep #$30
    and.w #$00FF
    clc
    adc.b scratch_a

; @routine C0:8223 FlightChooseMap
; WHAT IT DOES: Notes the map and the place in it for a square of the world.
; HOW: Three bytes for each square: nine bits of the map's number, for $DC and, with
; bit 15 set, for $010E; the column in the upper seven bits of the second byte;
; the row in the third. $E0 at $E0 is the way the heroes come in.
; WAITS: no.
; Entry: a the number of the square. Exit: nothing.
    %at($C08223, $C08223)
FlightChooseMap:
    sta.b scratch_a
    lda.b scratch_a
    asl a
    adc.b scratch_a
    tax
    lda.l world_maps,x
    and.w #$01FF
    sta.b map_number
    ora.w #$8000
    sta.w door_number
    sep #$20
    lda.l world_maps+1,x
    lsr a
    sta.b map_next_x
    lda.l world_maps+2,x
    sta.b map_next_y
    lda.b #$E0
    sta.b leave_way_and_facing
    rts

; @routine C0:824E FlightLandByItself
; WHAT IT DOES: Ends a flight without the creature: the heroes come down on the map below.
; HOW: As a landing, but without the sign at $E8.
; WAITS: as the main loop of the map does.
; Entry: nothing. Exit: does not return.
    %at($C0824E, $C0824E)
FlightLandByItself:
    jsr.w FlightFindMapBelow
    sep #$20
    stz.b map_arrival_kind

; @routine C0:8255 FlightEnterMap
; WHAT IT DOES: Leaves the flight for the map that was chosen.
; HOW: The stack starts afresh and the map's main loop takes over.
; WAITS: as the main loop of the map does.
; Entry: nothing. Exit: does not return.
    %at($C08255, $C08255)
FlightEnterMap:
    rep #$10
    ldx.w #$01FF
    txs
    sep #$20
    jmp.w MapRun

; @routine C0:8260 FlightEnterSquare
; WHAT IT DOES: Leaves the flight for the map of a given square of the world.
; HOW: Looks the map up and goes to it.
; WAITS: as the main loop of the map does.
; Entry: a the number of the square. Exit: does not return.
    %at($C08260, $C08260)
FlightEnterSquare:
    jsr.w FlightChooseMap
    jmp.w MapRun
