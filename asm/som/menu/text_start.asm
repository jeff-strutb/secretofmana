; Starting and clearing the text engine, the title's choice of a game, and the flight's text actor.

; @routine C0:00A5 FlightTextActorStart
; WHAT IT DOES: Sets up the actor that holds the place of the text during the flight.
; HOW: The original saves the registers and sets the widths round the call.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C000A5, $C000A5)
FlightTextActorStart:
    phb
    phx
    pha
    php
    rep #$10
    sep #$20
    lda.b #$7E
    pha
    plb
    jsr.w FlightTextActorSetUp
    plp
    pla
    plx
    plb
    rtl

; @routine C0:00B9 FlightTextActorFrame
; WHAT IT DOES: Nothing: the later frames of the actor that holds the place of the text in flight.
; HOW: A return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C000B9, $C000B9)
FlightTextActorFrame:
    rtl

; @routine C0:00BA SaveMenuOpen
; WHAT IT DOES: Opens the saving screen.
; HOW: Keeps the map, which goes into the saved game, and opens menu 7.
; WAITS: until the player leaves the menu.
; Entry: the map, X handed through. Exit: nothing.
    %at($C000BA, $C000BA)
SaveMenuOpen:
    php
    rep #$20
    sta.l saved_map
    lda.w #$0007
    plp
    jml MenuRun

; @routine C0:00C9 MenuTitleChoice
; WHAT IT DOES: Shows the saved games after the title and starts the chosen one, or a new game.
; HOW: Clears work RAM, marks the menu as coming from the title and runs menu 6. That leaves $07 in
; both bytes of the choice for a new game, which the title program then starts. Any other choice is a
; saved game: the sound program is told, the actors are cleared for its map and the map is started.
; WAITS: until the player has chosen.
; Entry: nothing. Exit: does not come back.
    %at($C000C9, $C000C9)
MenuTitleChoice:
    php
    sep #$20
    lda.b #$00
    sta.l bank0(menu_pad)
    sta.l leftover_call_flag
    lda.l menu_state
    ora.b #$10
    sta.l menu_state
    jsr.w MenuClearForTitle
    lda.b #$FF
    sta.l bank0(place_forbids)
    lda.b #$06
    jsl MenuRun
    rep #$20
    lda.l menu_idle_frames
    cmp.w #$0707
    beq .L1
    jsr.w SoundLeaveTitleMenu
    lda.l save_loaded_checksum
    jsl ActorDoorReset
    lda.l saved_map
    plp
    jml low(BootEnterGame)
.L1:
    plp
    jml SpriteDoorRestartFirst

; @routine C0:0E40 TextInit
; WHAT IT DOES: Clears everything the text engine and the windows use and gives them their first values.
; HOW: 256 bytes of flags and requests from $1D00, then $1260 bytes of tiles, window maps and variables
; from $9000. The eight window skins get the colours of their frames from the palettes in ROM and each
; the background pattern of its own number.
; WAITS: no.
; Entry: an offset added to $1D00, 0 in the game. Exit: nothing.
    %at($C00E40, $C00E40)
TextInit:
    php
    sep #$20
    rep #$10
    phb
    lda.b #$00
    pha
    plb
    lda.b #$30
    lda.b #$00
.L1:
    stz.w text_state,x
    inx
    dec a
    bne .L1
    lda.b #$01
    sta.w window_map_bytes
    lda.b #$7E
    pha
    plb
    ldy.w #$1260
    ldx.w #$0000
.L2:
    stz.w menu_tilemap,x
    inx
    dey
    bne .L2
    jsr.w WindowLoadSkinColours
    ldx.w #$9C00
    stx.w staff_roll_put_at
    lda.b #$01
    sta.w text_page_run
    lda.b #$06
    sta.w staff_roll_step
    ldx.w #$0008
    lda.b #$07
.L3:
    sta.w window_skin,x
    dec a
    dex
    bne .L3
    plb
    plp
    rtl

; @routine C0:0E8D WindowLoadSkinColours
; WHAT IT DOES: Takes the main colour of each of the eight window skins from the palettes in ROM.
; HOW: The skin's palette number times 6, the size of a palette of three colours; the second colour of
; it is kept.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00E8D, $C00E8D)
WindowLoadSkinColours:
    lda.b #$08
    sta.w menu_count_rows
    ldx.w #$0000
    ldy.w #$0000
.L1:
    phx
    lda.b #$00
    xba
    lda.l skin_frame_palette,x
    asl a
    sta.w menu_scratch
    asl a
    clc
    adc.w menu_scratch
    tax
    rep #$20
    lda.l window_palettes+2,x
    sta.w skin_main_colour,y
    plx
    sep #$20
    iny
    iny
    inx
    dec.w menu_count_rows
    bne .L1
    rts

; @routine C0:0EBF TextResetSteps
; WHAT IT DOES: Takes the text engine back to its first step: no window half open, no order half done.
; HOW: The write position goes to the start of the window's text, the text tile to the first one, and
; the step counters and the order being worked on to zero.
; WAITS: no.
; Entry: nothing. Exit: X, the first text tile.
    %at($C00EBF, $C00EBF)
TextResetSteps:
    pha
    phb
    php
    sep #$20
    rep #$10
    lda.b #$7E
    pha
    plb
    lda.w text_top_row
    sta.w text_row
    lda.w text_left_column
    sta.w text_column
    ldx.w #$0122
    stx.w text_free_tile
    stz.w window_open_step
    stz.w text_step
    stz.w window_close_step
    stz.w window_clear_step
    stz.w window_work_byte
    stz.w choice_step
    stz.w text_command
    stz.w text_line_shown
    stz.w text_shown_count
    stz.w text_line_buffer
    lda.l bank0(message_text_flags)
    and.b #$FE
    sta.l bank0(message_text_flags)
    plp
    plb
    pla
    rtl

; @routine C0:0FAA MenuClearForTitle
; WHAT IT DOES: Clears work RAM before the menu that chooses a game.
; HOW: The direct page, $600 bytes of actor records and $80 bytes of party data; then one player and one
; party member are marked as there.
; WAITS: no.
; Entry: nothing. Exit: X, which is 0.
    %at($C00FAA, $C00FAA)
MenuClearForTitle:
    ldx.w #$0000
.L1:
    stz.b at_pointer,x
    inx
    cpx.w #$0100
    bne .L1
    phb
    lda.b #$7E
    pha
    plb
    ldx.w #$0600
.L2:
    stz.w actor_records_from_one,x
    dex
    bne .L2
    ldx.w #$0080
.L3:
    stz.w names_and_pack_from_one,x
    dex
    bne .L3
    lda.b #$01
    sta.b player_hero_bits
    sta.w member_in_use
    plb
    rts

; @routine C0:0FD5 SoundLeaveTitleMenu
; WHAT IT DOES: Gives the sound program order $80 with the value $20, when a saved game starts.
; HOW: The order is a word at $1E00; a far call passes it on.
; WAITS: as the sound code does.
; Entry: nothing. Exit: nothing.
    %at($C00FD5, $C00FD5)
SoundLeaveTitleMenu:
    lda.w #$2080
    sta.l bank0(sound_order)
    jsl SoundOrderDoor
    rts

; @routine C0:0FE1 TextRestartAsTalk
; WHAT IT DOES: Drops the text that is on the screen so that a talk can begin.
; HOW: The steps go back to the first, the window becomes the talk window, the order to open it is set
; and every window is cleared at once. The last step takes the order away again.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00FE1, $C00FE1)
TextRestartAsTalk:
    phb
    lda.b #$7E
    pha
    plb
    jsl TextResetSteps
    lda.b #$00
    sta.w window_kind
    lda.b #$50
    sta.w text_command
    jsl TextClearAll
    plb
    rts

; @routine C0:1024 FlightTextActorSetUp
; WHAT IT DOES: Fills in the record of the actor that holds the place of the text in the flight, where the
; window is made of sprites, and keeps its address so that the window code can switch it off.
; HOW: The current actor's record; its place, shape and counters are fixed numbers.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01024, $C01024)
FlightTextActorSetUp:
    sep #$20
    ldx.w actor_now
    stz.w at_pointer,x
    rep #$20
    txa
    sta.l bank0(text_owner_flag)
    lda.w actor_pieces_now
    sta.l bank0(text_owner_sprites)
    lda.w #$07FF
    sta.w actor_screen_y,x
    lda.w #$0068
    sta.w flight_text_actor_x,x
    stz.w flight_text_actor_y,x
    lda.w #$017A
    sta.w actor_animation,x
    stz.w actor_animation_at,x
    lda.w #$0001
    sta.w actor_animation_runs,x
    sep #$20
    sta.w at_pointer+11,x
    lda.b #$CA
    sta.w actor_picture+2,x
    rts

; @routine C0:1063 TextClearAll
; WHAT IT DOES: Closes every window at once and clears the text state.
; HOW: The flags and the requests go to zero, the window map from $9C00 on ($536 bytes, with the first
; variables behind it) is cleared from the end, and the flags ask for the empty map to be sent.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01063, $C01063)
TextClearAll:
    lda.b #$00
    sta.l bank0(text_status)
    sta.l bank0(text_state)
    sta.l bank0(text_send_wanted)
    php
    sep #$20
    rep #$10
    phb
    lda.b #$7E
    pha
    plb
    ldx.w #$0536
.L1:
    stz.w window_map_from_one,x
    dex
    bne .L1
    lda.l bank0(text_status)
    ora.b #$44
    sta.l bank0(text_status)
    stz.w money_window_open
    jsl TextResetSteps
    plb
    plp
    rtl
