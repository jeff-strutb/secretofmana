; What the setup scripts do in one go: placing a new actor, its colors, and clearing screen and tables.

; @routine C2:2293 ActorPlaceFromMap
; WHAT IT DOES: Makes a new actor ready: its place from the map's list, no movement, its enemy data
; and its colors.
; HOW: The list's entry (offset in $0FA6) gives the place in steps of 16 dots and 12 bits for $72,
; the event started when it is beaten. Fractions, height and other fields are cleared.
; WAITS: as the routine that loads the enemy's data does.
; Entry: actor, its record. Exit: the low byte of X.
    %at($C22293, $C22270)
ActorPlaceFromMap:
    stx.b actor_now
    ldy.w setup_enemy_entry
    lda.w place_tile_x,y
    and.w #$007F
    asl a
    asl a
    asl a
    asl a
    sta.w actor_map_x,x
    lda.w place_tile_y,y
    and.w #$007F
    asl a
    asl a
    asl a
    asl a
    sta.w actor_map_y,x
    lda.w place_event,y
    and.w #$0FFF
    sta.w actor_end_event,x
    lda.w setup_variant
    sta.w actor_variant,x
    lda.w #$0001
    sta.w actor_in_use,x
    stz.w actor_x_part,x
    stz.w actor_y_part,x
    stz.w actor_feet,x
    lda.w actor_map_y,x
    sta.w actor_screen_y,x
    stz.w actor_struck_marks,x
    lda.w #$3000
    sta.w actor_first_piece_look,x
    stz.w actor_effect,x
    sep #$20
    stz.w actor_height+1,x
    stz.w actor_colour_pace,x
    stz.w actor_object_height,x
    lda.b #$01
    sta.w actor_facing,x
    rep #$20
    lda.w setup_enemy
    jsl EnemyDoorLoadValues
    lda.w setup_enemy
    ldx.b actor_now
    jsr.w ActorLoadColors
    ldx.b actor_now
    jsr.w ActorTouchesWall
    rts

; @routine C2:2309 ActorLoadColors
; WHAT IT DOES: Loads the color sets of a new enemy and notes in its record where they went.
; HOW: The table at CA:BE00 gives a list in bank C1: pairs of a set and the number of its colors, ended
; by $FF. Each set is moved up by how many enemies are already in play ($0FA4), and its number goes
; into the record from $18 on.
; WAITS: no.
; Entry: enemy, the enemy's number, $54 and up. Exit: nothing.
    %at($C22309, $C222E6)
ActorLoadColors:
    sec
    sbc.w #$0054
    asl a
    tax
    lda.w #$C100
    sta.b command_pointer+1
    lda.l enemy_color_lists,x
    sta.b command_pointer
    ldx.b actor_now
    lda.w setup_enemies_before
    sta.w actor_tile_and_palette,x
    sta.b strike_hero
.L1:
    lda.b [command_pointer]
    inc.b command_pointer
    and.w #$00FF
    cmp.w #$00FF
    beq .L2
    sep #$20
    clc
    adc.b strike_hero
    sta.w actor_palettes,x
    rep #$20
    inx
    phx
    tax
    lda.b [command_pointer]
    inc.b command_pointer
    and.w #$00FF
    jsr.w EffectColorsLoad
    plx
    bra .L1
.L2:
    rts

; @routine C2:234B ActorSetupBlankLayer
; WHAT IT DOES: Command 23 of the setup scripts: empties a background map, in work RAM and in video RAM.
; HOW: 512 times the tile word $0300 at 7F:BC00, 2048 times the same at VRAM $3800.
; WAITS: no.
; Entry: nothing. Exit: the low byte of the last count, 0.
    %at($C2234B, $C22328)
ActorSetupBlankLayer:
    lda.w #$BC00
    sta.l WMADDL
    sep #$20
    lda.b #$01
    sta.l WMADDH
    ldx.w #$0000
.L1:
    lda.b #$00
    sta.l WMDATA
    lda.b #$03
    sta.l WMDATA
    inx
    cpx.w #$0200
    bne .L1
    rep #$20
    lda.w #$3800
    sta.l VMADDL
    ldx.w #$0000
    lda.w #$0300
.L2:
    sta.l VMDATAL
    inx
    cpx.w #$0800
    bne .L2
    rts

; @routine C2:238A ActorSetupClearRecords
; WHAT IT DOES: Command 24 of the setup scripts: clears the actors' records from 7E:EC00 on, 4224 bytes,
; and the 512 bytes at 7E:0E60.
; HOW: Transfers a 0 from ROM again and again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2238A, $C22367)
ActorSetupClearRecords:
    lda.w #$EC00
    sta.l WMADDL
    lda.w #ver($0D52,$0D27)
    sta.l A1T7L
    lda.w #$1080
    sta.l DAS7L
    sep #$20
    lda.b #$00
    sta.l WMADDH
    lda.b #$08
    sta.l DMAP7
    lda.b #$80
    sta.l BBAD7
    lda.b #$C2
    sta.l A1B7
    lda.b #$80
    sta.l MDMAEN
    rep #$20
    lda.w #$0E60
    sta.l WMADDL
    lda.w #$0200
    sta.l DAS7L
    sep #$20
    lda.b #$80
    sta.l MDMAEN
    rep #$20
    rts

; @routine C2:23F0 ActorSetupClearTurnLayer
; WHAT IT DOES: Command 27 of the setup scripts: clears the 1024 bytes at 7F:BC00 and the first half of
; video RAM, where a mode 7 picture goes.
; HOW: Transfers a 0 from ROM again and again, 32768 bytes to VRAM $0000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C223F0, $C223CD)
ActorSetupClearTurnLayer:
    lda.w #$BC00
    sta.l WMADDL
    lda.w #ver($0D52,$0D27)
    sta.l A1T7L
    lda.w #$0400
    sta.l DAS7L
    sep #$20
    lda.b #$01
    sta.l WMADDH
    lda.b #$08
    sta.l DMAP7
    lda.b #$80
    sta.l BBAD7
    lda.b #$C2
    sta.l A1B7
    lda.b #$80
    sta.l MDMAEN
    rep #$20
    lda.w #$0000
    sta.l VMADDL
    lda.w #ver($0D52,$0D27)
    sta.l A1T7L
    lda.w #$8000
    sta.l DAS7L
    sep #$20
    lda.b #$09
    sta.l DMAP7
    lda.b #$18
    sta.l BBAD7
    lda.b #$C2
    sta.l A1B7
    lda.b #$80
    sta.l MDMAEN
    rep #$20
    rts
