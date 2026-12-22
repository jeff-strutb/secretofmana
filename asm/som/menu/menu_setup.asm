; Opening the menu, fading between its screens, its interrupt and its sounds.

; @routine C0:1F88 MenuFinishOpen
; WHAT IT DOES: Marks a screen as set up and starts its counters over.
; HOW: Clears the setting-up flag, the interrupt's count and the count of frames
; between two looks at the pad.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01F88, $C022E5)
MenuFinishOpen:
    lda.b #$80
    trb.w menu_flags
    lda.b #$00
    sta.w menu_blank_count
    xba
    stz.w menu_pad_wait
    rts

; @routine C0:20A7 MenuInterrupt
; WHAT IT DOES: The menu's vertical blank interrupt: lets the background drift.
; HOW: Every fourth time it moves layer 1 by one dot down and one across, from one
; count. The jump to it is written to $0100 when the menu opens.
; WAITS: no.
; Entry: nothing. Exit: nothing; it ends the interrupt.
    %at($C020A7, $C02404)
MenuInterrupt:
    phx
    phy
    phb
    pha
    php
    sep #$20
    lda.b #$7E
    pha
    plb
    lda.l RDNMI
    lda.w menu_blank_count
    inc a
    sta.w menu_blank_count
    and.b #$03
    bne .L1
    lda.w menu_scroll
    inc a
    sta.w menu_scroll
    pha
    sta.l BG1HOFS
    lda.b #$00
    sta.l BG1HOFS
    pla
    sta.l BG1VOFS
    lda.b #$00
    sta.l BG1VOFS
.L1:
    plp
    pla
    plb
    ply
    plx
    rti

; @routine C0:2781 MenuClearBuffers
; WHAT IT DOES: Empties the menu's sprite list and tile map.
; HOW: Zeros $536 bytes from $7E:9C00, the list and the names and texts after it, and
; $800 from $7E:9000.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C02781, $C02B1F)
MenuClearBuffers:
    ldx.w #$0000
    ldy.w #$0536
.L1:
    stz.w window_map,x
    inx
    dey
    bne .L1
    ldx.w #$0800
    ldy.w #$0000
    lda.b #$00
.L2:
    sta.w menu_tilemap,y
    iny
    dex
    bne .L2
    rts

; @routine C0:27E0 MenuSetVideo
; WHAT IT DOES: Sets the picture chip up for the menu.
; HOW: Mode 5, 512 dots across. Layer 1 is the background with its map at VRAM $4800,
; layer 2 the windows with theirs at $5800; both and the sprites show on both screens.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C027E0, $C02B7E)
MenuSetVideo:
    phb
    lda.b #$00
    pha
    plb
    lda.b #$05
    sta.w BGMODE
    lda.b #$48
    sta.w BG1SC
    lda.b #$58
    sta.w BG2SC
    lda.b #$64
    sta.w BG12NBA
    stz.w BG2HOFS
    stz.w BG2HOFS
    stz.w MOSAIC
    lda.b #$FF
    sta.w BG2VOFS
    sta.w BG2VOFS
    lda.b #$30
    sta.w CGWSEL
    lda.b #$13
    sta.w TM
    sta.w TS
    lda.b #$02
    sta.w OBSEL
    plb
    rts

if !JP == 0
; @routine C0:281E MenuStartFor
; WHAT IT DOES: Starts the menu for the way it was opened.
; HOW: Hands the number on; in the original it goes over the stack.
; WAITS: no.
; Entry: the number the menu was opened with. Exit: nothing.
    %at($C0281E, $C0281E)
MenuStartFor:
    pha
endif

; @routine C0:281F MenuStart
; WHAT IT DOES: Everything the menu needs once: cleared variables, the picture chip,
; the background, the frame tiles, the colors and its own interrupt.
; HOW: The screen is turned off for it. The four bytes at $0100, where the interrupt
; jumps, are kept at $A21B and a jump to MenuInterrupt is put there.
; WAITS: no.
; Entry: the number the menu was opened with, for the colors. Exit: nothing.
    %at($C0281F, $C02BBC)
MenuStart:
    lda.b #$7E
    pha
    plb
    lda.b #$01
    sta.l NMITIMEN
    lda.b #$00
    sta.l HDMAEN
    stz.w menu_scroll
    stz.w menu_flags
    stz.w menu_choice
    stz.w magic_skill_cursor
    lda.b #$05
    sta.l bank0(text_mode)
    lda.b #$00
    sta.l bank0(text_status)
    sta.l bank0(text_send_wanted)
    sta.l bank0(text_state)
    lda.b #$10
    tsb.w menu_state
    lda.b #$80
    sta.l INIDISP
    sta.l VMAIN
    jsr.w MenuSendBackground
    jsr.w MenuSetVideo
    jsr.w TextLoadFrameTiles
    jsr.w TextWidenFrameTiles
    ldx.w #$0420
    stx.w menu_dma_bytes
    ldx.w #$6000
    stx.w text_vram_next
    jsr.w TextSendMenuLine
    jsr.w MenuSendCursorTiles
if !JP == 0
    pla
    jsr.w MenuSendColorsFor
else
    jsr.w MenuSendColors
endif
    rep #$20
    lda.l bank0(vertical_blank_jump)+2
    sta.w nmi_jump_kept+2
    lda.l bank0(vertical_blank_jump)
    sta.w nmi_jump_kept
    lda.w #ver($20A7,$2404)
    sta.l bank0(vertical_blank_jump)+1
    sep #$20
    lda.b #$C0
    sta.l bank0(vertical_blank_jump)+3
    lda.b #$5C
    sta.l bank0(vertical_blank_jump)
    rts

; @routine C0:28A6 MenuBeginScreen
; WHAT IT DOES: Gets ready for the next menu screen.
; HOW: Interrupt and picture off, no choices yet, no screen to follow. $A20D is set to
; the screen's record in bank C7, six bytes a screen: text, windows, labels.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C028A6, $C02C42)
MenuBeginScreen:
    lda.b #$01
    sta.l NMITIMEN
    lda.b #$80
    sta.l INIDISP
    stz.w menu_choice_count
    lda.b #$FF
    sta.w menu_next_screen
    lda.b #$80
    sta.w menu_flags
    rep #$20
    lda.w menu_screen
    and.w #$00FF
    asl a
    sta.w menu_scratch
    asl a
    clc
    adc.w menu_scratch
    adc.w #ver($780A,$7749)
    sta.w menu_record
    sep #$20
    rts

; @routine C0:28D9 MenuIdleCount
; WHAT IT DOES: Leaves the game select screen when nobody has touched the pad for 1,800 frames.
; HOW: Counts frames while the first pad's buttons of the last look are all up; a
; button starts the count over.
; WAITS: no.
; Entry: Y of the main loop. Exit: the count, or Y as it came on any other screen.
    %at($C028D9, $C02C75)
MenuIdleCount:
    lda.w menu_screen
    cmp.b #$00
    bne .L3
    lda.w menu_pads_held_before
    ora.w menu_pads_held_before+1
    bne .L1
    ldy.w menu_idle_frames
    iny
    cpy.w #$0708
    bne .L2
    lda.b #$01
    tsb.w menu_flags
    bra .L3
.L1:
    ldy.w #$0000
.L2:
    sty.w menu_idle_frames
.L3:
    rts

; @routine C0:28FF MenuWaitBlank
; WHAT IT DOES: Waits for a vertical blank to start.
; HOW: Lets one that is running end first.
; WAITS: for the start of the next vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C028FF, $C02C9B)
MenuWaitBlank:
    lda.l HVBJOY
    and.b #$80
    bne MenuWaitBlank
.L1:
    lda.l HVBJOY
    and.b #$80
    beq .L1
    rts

; @routine C0:2910 MenuFadeOut
; WHAT IT DOES: Fades the picture to black, unless it is dark already.
; HOW: Brightness 15 down to 1 by twos, a step a frame, then 0.
; WAITS: eight vertical blanks.
; Entry: nothing. Exit: nothing.
    %at($C02910, $C02CAC)
MenuFadeOut:
    lda.l menu_state
    bit.b #$10
    bne .L2
    lda.b #$0F
.L1:
    pha
    jsr.w MenuWaitBlank
    pla
    sta.l INIDISP
    dec a
    dec a
    cmp.b #$FF
    bne .L1
    lda.b #$00
    sta.l INIDISP
.L2:
    rts

; @routine C0:2930 MenuFadeIn
; WHAT IT DOES: Fades a new screen in, with a sound on every screen but the first.
; HOW: Brightness 0 to 14 by twos, a step a frame, then 15.
; WAITS: nine vertical blanks.
; Entry: Y of the main loop. Exit: the same, or what the sound routine leaves.
    %at($C02930, $C02CCC)
MenuFadeIn:
    lda.w menu_screen
    beq .L1
    lda.b #$00
    jsr.w MenuSound
.L1:
    lda.b #$00
.L2:
    pha
    jsr.w MenuWaitBlank
    pla
    sta.l INIDISP
    inc a
    inc a
    cmp.b #$0F
    bcc .L2
    jsr.w MenuWaitBlank
    lda.b #$0F
    sta.l INIDISP
    rts

; @routine C0:2955 MenuFindMember
; WHAT IT DOES: Finds the party member the menu is opened for.
; HOW: Makes the bit of the character's number, 1, 2 or 4, and looks for it among the
; three members' bits at $D9. The first member stands in when nobody has it.
; WAITS: no.
; Entry: nothing. Exit: nothing; the member's number goes to $A220 as a word.
    %at($C02955, $C02CF1)
MenuFindMember:
    phb
    lda.b #$7E
    pha
    plb
    lda.l bank0(menu_character)
    asl a
    bne .L1
    inc a
.L1:
    ldx.w #$0000
    sta.w menu_scratch
.L2:
    lda.b player_hero_bits,x
    and.b #$7F
    cmp.w menu_scratch
    beq .L3
    inx
    cpx.w #$0003
    bne .L2
    ldx.w #$0000
.L3:
    txa
    sta.w menu_player
    lda.b #$00
    sta.w menu_player+1
    plb
    rts

; @routine C0:29D2 MenuSound
; WHAT IT DOES: Plays one of the menu's nine sounds.
; HOW: Copies the sound program's four-byte order from a table to $1E00 and calls its door.
; WAITS: as the sound program's door does.
; Entry: the sound's number. Exit: A, whose high byte is the order's last byte; Y, 4.
    %at($C029D2, $C02D6E)
MenuSound:
    tax
    phb
    lda.b #$00
    pha
    plb
    txa
    rep #$20
    and.w #$00FF
    asl a
    asl a
    tax
    sep #$20
    ldy.w #$0000
    lda.b #$04
.L1:
    xba
    lda.l menu_sound_orders,x
    sta.w sound_order,y
    inx
    iny
    xba
    dec a
    bne .L1
    plb
    jsl SoundOrderDoor
    rts
