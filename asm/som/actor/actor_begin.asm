; Setting up the actors of this bank: at the start, for a map with big enemies, and one new actor.

; @routine C2:001B ActorResetAll
; WHAT IT DOES: Puts this bank's variables in order when a map is started.
; HOW: Sets the random numbers going, writes the two constants the bank keeps in work RAM, $0000 at $02C5 and
; $FFFF at $02C7, and lets bank C0 clear the fighting variables.
; WAITS: no.
; Entry: seed, what the random numbers start from (its low byte). Exit: nothing.
    %at($C2001B, $C2001B)
ActorResetAll:
    php
    phd
    phb
    pha
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$30
    lda.w #$0200
    tcd
    pla
    pha
    jsr.w ActorRandomStart
    stz.b word_zero
    lda.w #$FFFF
    sta.b word_ones
    pla
    jsl StatusDoorMapStart
    plb
    pld
    plp
    rtl

; @routine C2:0040 ActorSetupBigEnemies
; WHAT IT DOES: Sets up the big enemies of a map: pictures, colours and actors.
; HOW: Runs the script that clears everything, clears the requests and the numbers of the turning layer,
; marks the 16 rows of colours as free, then goes through the map's list, 16 bytes an entry with the
; number of the enemy at $C80D and 0 at the end. Only numbers $57 to $7F count here. An entry names one of
; the game's progress counters and a lowest and a highest value; if the counter lies between them the
; script for the enemy is run. $0352 and $0351 are cleared by word stores that overlap. The clearing word
; is read from the constant 0 at $02C5.
; WAITS: as the setup script does.
; Entry: x, a leftover handed on to the first script. Exit: the registers as the last step leaves them.
    %at($C20040, $C20040)
ActorSetupBigEnemies:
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
    lda.w #ver($61BA,$643A)
    jsr.w ActorSetupRun
    stz.w actor_layer_wanted
    stz.w picture_copy_wanted
    stz.w burst_copy_wanted
    stz.w spell_caster
    stz.w actor_messages_off
    stz.w turn_matrix_a
    stz.w turn_matrix_b
    stz.w turn_matrix_c
    stz.w turn_matrix_d
    stz.w turn_centre_x
    stz.w turn_centre_y
    stz.w setup_enemies_before
    stz.w big_enemy_brought_back
    ldy.b word_zero
    lda.b word_zero
.L1:
    sta.w colour_row_palettes,y
    iny
    iny
    cpy.w #$0010
    bne .L1
    ldy.b word_zero
.L2:
    sty.w setup_enemy_entry
    lda.b word_zero
    sep #$20
    lda.w place_kind,y
    beq .L4
    cmp.b #$57
    bcc .L3
    cmp.b #$80
    bcs .L3
    sta.b setup_enemy_kind
    lda.w place_flag,y
    tax
    lda.w event_flags,x
    and.b #$0F
    sta.b setup_progress
    lda.w place_flag_range,y
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b setup_progress_low
    lda.b setup_progress
    cmp.b setup_progress_low
    bcc .L3
    lda.w place_flag_range,y
    and.b #$0F
    cmp.b setup_progress
    bcc .L3
    lda.b setup_enemy_kind
    rep #$20
    sta.w setup_enemy
    sec
    sbc.w #$0054
    asl a
    tax
    lda.l big_enemy_setup_scripts,x
    phy
    jsr.w ActorSetupRun
    ply
    inc.w setup_enemies_before
.L3:
    rep #$20
    tya
    clc
    adc.w #$0010
    tay
    bra .L2
.L4:
    plb
    pld
    plp
    rtl

; @routine C2:019E ActorReloadBigEnemy
; WHAT IT DOES: Brings back the pictures and colours of the big enemy set up last, after another screen was
; shown.
; HOW: Sets $0364 to $FFFF, runs the enemy's script from the second table and loads the rows of colours in
; use once more. If the actor in record 7 or 8 is the one that only calls bank C0 ($3D34), it is taken out
; of play. Last a routine of bank DB is called.
; WAITS: as the setup script does.
; Entry: nothing; $0FA2 is the enemy's number. Exit: nothing.
    %at($C2019E, $C2019E)
ActorReloadBigEnemy:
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
    lda.b word_ones
    sta.w big_enemy_brought_back
    lda.w setup_enemy
    sec
    sbc.w #$0054
    asl a
    tax
    lda.l big_enemy_reload_scripts,x
    jsr.w ActorSetupRun
    jsr.w ActorReloadColours
    lda.w fifth_actor_routine
    cmp.w #lo16(ActorHelperFarUpdate)
    bne .L1
    stz.w fifth_actor_in_use
.L1:
    lda.w sixth_actor_routine
    cmp.w #lo16(ActorHelperFarUpdate)
    bne .L2
    stz.w sixth_actor_in_use
.L2:
    jsl SpriteStoreSendAgain
    plb
    pld
    plp
    rtl

; @routine C2:01E3 ActorReloadColours
; WHAT IT DOES: Loads the colours of all rows in use again.
; HOW: $033F holds the number of the palette in each of the 16 rows, 0 for a row that is free.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C201E3, $C201E3)
ActorReloadColours:
    ldx.b word_zero
.L1:
    lda.w colour_row_palettes,x
    and.w #$00FF
    beq .L2
    phx
    jsr.w EffectColorsLoad
    plx
.L2:
    inx
    cpx.w #$0010
    bne .L1
    rts

; @routine C2:0396 ActorMarkGone
; WHAT IT DOES: Marks the big enemies among characters 3 to 5 that have $40 at $60 of their record.
; HOW: Looks at the three records from $E600 on; if the kind at $180 is a big enemy's, $57 to $7F, the
; byte at $61 becomes 1.
; WAITS: no.
; Entry: nothing. Exit: leftovers: the last record's offset, of which only the high byte counts, and 6.
    %at($C20396, $C20396)
ActorMarkGone:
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
    ldy.w #$0003
.L1:
    tya
    xba
    asl a
    tax
    sep #$20
    lda.w object_effect,x
    cmp.b #$40
    bne .L2
    lda.w object_body_kind,x
    cmp.b #$57
    bcc .L2
    cmp.b #$80
    bcs .L2
    lda.b #$01
    sta.w object_missiles_fly,x
.L2:
    rep #$30
    iny
    cpy.w #$0006
    bcc .L1
    plb
    pld
    plp
    rtl

; @routine C2:0CEA ActorClearMemory
; WHAT IT DOES: Clears the actors' records and the sprites: $E600 to $F7FF, $0800 to $0A1F, $0E60 to $105F.
; HOW: Three transfers from one byte of ROM, a 0 inside a routine that follows, to the work RAM port. The
; source address stays where it is, so only the target and the length are set again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20CEA, $C20CBF)
ActorClearMemory:
    lda.w #$E600
    sta.l WMADDL
    lda.w #ver($0D52,$0D27)
    sta.l A1T7L
    lda.w #$1200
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
    lda.w #$0800
    sta.l WMADDL
    lda.w #$0220
    sta.l DAS7L
    sep #$20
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

; @routine C2:0D53 ActorMake
; WHAT IT DOES: Makes a new actor in the first free of the nine records.
; HOW: $0E60 has a byte for each record, not zero while it is taken. The first three are for enemies: with
; bit 5 of the flags' high byte set the search starts at the fourth. The record, $E600 on and $200 each, gets
; the flags and the routine, and its counters and pointers are cleared. The two clears of $18 and $1A have
; no index: they clear work RAM $0018 to $001B and not the record's list of palettes.
; WAITS: no.
; Entry: routine, the address of the actor's state routine; flags, for $98.
; Exit: the new record and false, or 9 and true if there is no room.
    %at($C20D53, $C20D28)
ActorMake:
    stx.b actor_count_scratch
    sty.b picture_scratch_1
    sep #$20
    ldx.w #$0000
    lda.b picture_scratch_1+1
    bit.b #$20
    beq .L1
    ldx.w #$0003
.L1:
    lda.w actor_taken,x
    beq .L2
    inx
    cpx.w #$0009
    bne .L1
    rep #$20
    sec
    rts
.L2:
    lda.b #$01
    sta.w actor_taken,x
    rep #$20
    txa
    pha
    xba
    asl a
    clc
    adc.w #$E600
    tax
    lda.b picture_scratch_1
    sta.w actor_look,x
    lda.b actor_count_scratch
    stz.w actor_hit_by,x
    sta.w actor_routine,x
    stz.w actor_state,x
    stz.w actor_frames,x
    stz.w actor_rested,x
    stz.w actor_move_routine,x
    stz.w actor_flags,x
    stz.w actor_burst_offset,x
    stz.w actor_tile_and_palette,x
    stz.w actor_picture_shift,x
    stz.w actor_palettes
    stz.w actor_palettes+2
    pla
    clc
    rts
