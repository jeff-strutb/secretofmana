; The screens that list the save slots and show what is in one.

; @routine C7:5229 SaveOpenStartList
; WHAT IT DOES: Opens the list of what the game can be started from.
; HOW: Checks the save slots. If none is good the remembered choice is cleared and the first
; line stays chosen, else the choice goes to the second line. While the choice is lit up
; the screen kind is set to 6, which leaves out the sound.
; WAITS: in the common menu code.
; Entry: nothing. Exit: Y, passed on from the routine that lights up the choice.
    %at($C75229, $C752DD)
SaveOpenStartList:
    lda.b #$08
    jsl MenuSoundFar
    stz.w menu_player
    lda.b #$00
    sta.w help_text
    jsl MenuDrawScreenFar
    jsl MenuSpritesHideAllFar
    jsl MenuSendSpritesFar
    jsl MenuSetLitColors
    lda.b #$00
    sta.w menu_choice
    jsr.w SaveCheckSlots
    lda.w save_bad_copies
    inc a
    beq .L1
    inc.w menu_choice
    bra .L2
.L1:
    lda.b #$00
    sta.l saved_last_file
.L2:
    lda.b #$06
    sta.w menu_screen
    jsl MenuMarkChoice
    lda.b #$00
    sta.w menu_screen
    jsl MenuFinishOpenFar
    rtl

; @routine C7:5273 SaveOpenListInGame
; WHAT IT DOES: Opens the list of save slots from within the game.
; HOW: Finds the player who leads first, so that the menu listens to his controller.
; WAITS: in the common menu code.
; Entry: nothing. Exit: Y, passed on.
    %at($C75273, $C75327)
SaveOpenListInGame:
    jsr.w MenuFindLeadingPlayer
    bra SaveOpenList

; @routine C7:5278 SaveOpenListAtStart
; WHAT IT DOES: Opens the list of save slots before a game runs.
; HOW: Takes the first player for the one who leads.
; WAITS: in the common menu code.
; Entry: nothing. Exit: Y, passed on.
    %at($C75278, $C7532C)
SaveOpenListAtStart:
    stz.w menu_player

; @routine C7:527B SaveOpenList
; WHAT IT DOES: Opens the list of the four save slots.
; HOW: Asks for the slots' texts, has the common code build the screen, and starts on the slot
; used last, which the last byte of save memory remembers; anything above 3 there becomes 0.
; WAITS: in the common menu code.
; Entry: nothing. Exit: Y, passed on from the routine that lights up the choice.
    %at($C7527B, $C7532F)
SaveOpenList:
    lda.b #$FF
    sta.w help_text
    lda.b #$02
    tsb.w menu_state
    jsl MenuDrawScreenFar
    jsl MenuSpritesHideAllFar
    jsl MenuSendSpritesFar
    jsl MenuSetLitColors
    lda.l saved_last_file
    cmp.b #$04
    bcc .L1
    lda.b #$00
.L1:
    sta.l saved_last_file
    sta.w menu_choice
    jsl MenuMarkChoice
    jsl MenuFinishOpenFar
    rtl

; @routine C7:52AF SaveOpenSlot
; WHAT IT DOES: Opens the screen that shows what is in the slot chosen.
; HOW: Moves the slots' marks down so that this slot's are the lowest two bits, puts together and
; draws the lines of the three characters, and, unless the slot is empty, the texts at the
; side. Then the characters are shown.
; WAITS: in the common menu code.
; Entry: nothing. Exit: Y, passed on from the routine that shows the characters.
    %at($C752AF, $C75363)
SaveOpenSlot:
    jsr.w MenuFindLeadingPlayer
    lda.b #$01
    sta.w help_text
    jsl MenuDrawScreenFar
    jsr.w SaveLayMemberTiles
    jsr.w MenuLoadSpriteGraphics
    lda.w save_bad_copies
    sta.w save_bad_copies_shifted
    lda.w menu_choice
    sta.w window_kind
    beq .L2
.L1:
    lsr.w save_bad_copies_shifted
    lsr.w save_bad_copies_shifted
    dec a
    bne .L1
.L2:
    lda.b #$00
    sta.w save_member_shown
    ldx.w #$0000
.L3:
    jsr.w SaveTextMember
    inc.w save_member_shown
    lda.b #$03
    cmp.w save_member_shown
    bne .L3
    jsr.w SaveDrawMembers
    lda.w save_bad_copies_shifted
    and.b #$03
    cmp.b #$03
    beq .L4
    jsr.w SaveDrawSideTexts
.L4:
    jsl MenuSpritesHideAllFar
    jsr.w SaveShowParty
    jsl MenuSendSpritesFar
    jsl MenuFinishOpenFar
    rtl

; @routine C7:5369 SaveDrawMembers
; WHAT IT DOES: Draws the nine lines about the three characters.
; HOW: To video memory from $70C0 on, $300 bytes a line, $180 words apart.
; WAITS: in the drawing.
; Entry: where the text ends. Exit: nothing.
    %at($C75369, $C7541D)
SaveDrawMembers:
    phx
    ldx.w #$70C0
    stx.w text_vram_next
    ldx.w #$0300
    stx.w menu_dma_bytes
    ldx.w #$0180
    stx.w text_draw_step
    lda.b #$09
    sta.w menu_count_inner
    plx
    jsr.w TextDrawLines
    rts

; @routine C7:541E SaveDrawSideTexts
; WHAT IT DOES: Draws the four short texts about a slot: place, money, save number and
; Mana power.
; HOW: A table gives the routine that makes each text, two more where it goes in video memory
; and how many bytes. The first eight bytes of the text are set to line ends before.
; WAITS: in the drawing.
; Entry: nothing. Exit: nothing.
    %at($C7541E, $C754CB)
SaveDrawSideTexts:
    ldx.w #$0000
    ldy.w #$0008
    lda.b #$7F
.L1:
    sta.w window_map,x
    inx
    dey
    bne .L1
    stz.w weapon_skill_cursor
    stz.w magic_skill_cursor
.L2:
    ldx.w weapon_skill_cursor
    phx
    jsr.w (SaveSideTextTable,x)
    txy
    plx
    rep #$20
    lda.l save_side_text_vram,x
    sta.w text_vram_next
    lda.l save_side_text_bytes,x
    sta.w menu_dma_bytes
    tyx
    sep #$20
    lda.b #$01
    sta.w menu_count_inner
    jsr.w TextDrawLines
    lda.w weapon_skill_cursor
    inc a
    inc a
    sta.w weapon_skill_cursor
    cmp.b #$08
    bne .L2
    rts

; @routine C7:553F SaveLayMemberTiles
; WHAT IT DOES: Puts the tiles for the characters' lines on the screen map.
; HOW: Nine lines of twelve cells. A cell is two tiles, the upper one in its row and the lower
; one in the row below; the numbers count up from $2218.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C7553F, $C755E6)
SaveLayMemberTiles:
    ldx.w #ver($008E,$008A)
    rep #$20
    lda.w #$0009
    sta.w menu_count_inner
    ldy.w #$2218
.L1:
    lda.w #$000C
    sta.w menu_scratch
    tya
    phx
.L2:
    sta.w menu_tilemap,x
    inc a
    inc a
    sta.w menu_tilemap+64,x
    inc a
    inc a
    inx
    inx
    dec.w menu_scratch
    bne .L2
    tay
    pla
    clc
    adc.w #$0080
    tax
    tya
    dec.w menu_count_inner
    bne .L1
    sep #$20
    jsl MenuSendTileMapFar
    rts

; @routine C7:57D5 MenuUnmarkChoice
; WHAT IT DOES: Gives the choice on the screen its plain colors back.
; HOW: Color set 0 for its tiles.
; WAITS: no.
; Entry: Y, kept for the caller. Exit: Y, passed on.
    %at($C757D5, $C7587C)
MenuUnmarkChoice:
    lda.b #$00
    sta.w pad_setup_bits
    bra MenuColorChoice

; @routine C7:57DC MenuMarkChoice
; WHAT IT DOES: Lights up the choice on the screen.
; HOW: Color set 6 for its tiles.
; WAITS: no.
; Entry: Y, kept for the caller. Exit: Y, passed on.
    %at($C757DC, $C75883)
MenuMarkChoice:
    lda.b #$18
    sta.w pad_setup_bits

; @routine C7:57E1 MenuColorChoice
; WHAT IT DOES: Changes the colors of the box round a choice.
; HOW: Four bytes for each choice give the box: its place in the screen map, its height and its
; width, both two less than the box is. Every tile in it gets the color bits given. Then the
; choice makes its sound, except on screen kind 6, and the map is to be sent.
; WAITS: no.
; Entry: Y, kept for the caller; the color bits at $7E:A1CB. Exit: Y, from the sound routine or as
; it came.
    %at($C757E1, $C75888)
MenuColorChoice:
    rep #$20
    lda.w menu_choice
    and.w #$00FF
    asl a
    asl a
    tax
    lda.w choice_windows,x
    pha
    lda.w choice_windows+2,x
    sta.w window_rows
    sep #$20
    lda.w window_rows
    inc a
    inc a
    sta.w window_rows_left
    plx
.L1:
    lda.w window_columns
    inc a
    inc a
    sta.w window_columns_left
    phx
.L2:
    lda.w menu_tilemap+1,x
    and.b #$E3
    ora.w pad_setup_bits
    sta.w menu_tilemap+1,x
    inx
    inx
    dec.w window_columns_left
    bne .L2
    rep #$20
    pla
    clc
    adc.w #$0040
    tax
    sep #$20
    dec.w window_rows_left
    bne .L1
    lda.w menu_screen
    cmp.b #$06
    beq .L3
    jsl MenuSoundMoveFar
.L3:
    lda.b #$02
    tsb.w menu_flags
    rtl

; @routine C7:595C MenuSetLitColors
; WHAT IT DOES: Sets the three colors of the choice that is lit up.
; HOW: Six bytes from the table in bank D2 to colors $19 to $1B.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C7595C, $C75A03)
MenuSetLitColors:
    lda.b #$19
    sta.l CGADD
    lda.b #$00
    xba
    lda.b #$30
    tax
    lda.b #$06
.L1:
    xba
    lda.l menu_colors,x
    sta.l CGDATA
    inx
    xba
    dec a
    bne .L1
    rtl

; @routine C7:5979 SaveDrawList
; WHAT IT DOES: Draws the texts of all four slots in the list.
; HOW: Checks the slots, then makes two texts for each: first the level, the name and the HP of
; the first character, then the place and the save number. The marks move down two bits for
; every slot.
; WAITS: in the drawing.
; Entry: nothing. Exit: nothing.
    %at($C75979, $C75A20)
SaveDrawList:
    lda.b #$00
    sta.w window_kind
    jsr.w SaveCheckSlots
    lda.w save_bad_copies
    sta.w save_bad_copies_shifted
.L1:
    stz.w choice_count
    jsr.w SaveTextStart
    jsr.w SaveTextFirstName
    jsr.w TextPutLineEnd
if !JP == 0
    jsr.w TextPutTwoBlanks
    jsr.w TextPutBlank
endif
    stz.w save_member_shown
    jsr.w SaveTextHpNumbers
    ldy.w #$0000
    sty.w text_draw_step
    jsr.w SaveDrawSlotText
    ldx.w #$0000
    lda.b #$05
if !JP == 0
    jsr.w TextPutColumnDouble
else
    jsr.w TextPutColumn
endif
    jsr.w SaveTextPlace
    jsr.w TextPutLineEnd
if !JP == 0
    lda.b #$03
    jsr.w TextPutColumnDouble
else
    lda.b #$04
endif
if !JP == 0
    jsr.w TextPutBlank
else
    jsr.w TextPutColumn
endif
    jsr.w SaveTextNumber
    ldy.w #$02A0
    sty.w text_draw_step
    jsr.w SaveDrawSlotText
    lsr.w save_bad_copies_shifted
    lsr.w save_bad_copies_shifted
    inc.w window_kind
    lda.b #$04
    cmp.w window_kind
    bne .L1
    lda.b #$02
    trb.w menu_flags
    rtl

; @routine C7:5D68 SaveDrawSlotText
; WHAT IT DOES: Draws a text of two lines about a slot in the list.
; HOW: A table gives the slot's place in video memory, to which the caller's distance is added.
; $380 bytes a line, $1C0 words apart.
; WAITS: in the drawing.
; Entry: where the text ends; the distance at $7E:A199. Exit: nothing.
    %at($C75D68, $C75E11)
SaveDrawSlotText:
    rep #$20
    phx
    lda.w window_kind
    and.w #$00FF
    asl a
    tax
    lda.l save_list_vram,x
    clc
    adc.w text_draw_step
    sta.w text_vram_next
    sep #$20
    ldx.w #$0380
    stx.w menu_dma_bytes
    ldx.w #$01C0
    stx.w text_draw_step
    lda.b #$02
    sta.w menu_count_inner
    plx
    jsr.w TextDrawLines
    rts

; @routine C7:5D96 TextDrawLinesFar
; WHAT IT DOES: Draws the text made ready, for callers in other banks.
; HOW: Calls the drawing.
; WAITS: in the drawing.
; Entry: where the text ends. Exit: nothing.
    %at($C75D96, $C75E3F)
TextDrawLinesFar:
    jsr.w TextDrawLines
    rtl

; @routine C7:5D9A TextDrawLines
; WHAT IT DOES: Draws the text made ready at $7E:9C00, line by line, into video memory.
; HOW: Ends the text with a 0 and points the text reader at it. For each line it is read, drawn as
; tiles and sent; then the place in video memory moves on by the step given.
; WAITS: in the sending of the tiles.
; Entry: where the text ends; lines at $7E:A171, place at $7E:A18C, step at $7E:A199. Exit: nothing.
    %at($C75D9A, $C75E43)
TextDrawLines:
    stz.w window_map,x
    lda.b #$7E
    sta.l bank0(text_bank)
    rep #$20
    lda.w #$9C00
    sta.l bank0(text_pointer)
    sep #$20
    stz.w text_font_page
    lda.b #$01
    trb.w menu_state
    lda.b #$00
    sta.l bank0(text_state)
.L1:
    jsl TextMakeMenuLineFar
    jsl MenuWaitBlankFar
    jsl TextSendMenuLineFar
    rep #$20
    lda.w text_vram_next
    clc
    adc.w text_draw_step
    sta.w text_vram_next
    sep #$20
    dec.w menu_count_inner
    bne .L1
    rts

; @routine C7:5DDC MenuFindLeadingPlayer
; WHAT IT DOES: Finds the player whose controller the menu listens to.
; HOW: The first of the three players' bytes at $7E:00D9 with its top bit set, the mark of the one
; who leads; the first player when there is none.
; WAITS: no.
; Entry: nothing. Exit: nothing; the number is at $7E:A220 and $7E:19FD.
    %at($C75DDC, $C75E85)
MenuFindLeadingPlayer:
    ldx.w #$0000
.L1:
    lda.b #$80
    and.l bank0(player_hero_bits),x
    bne .L2
    inx
    cpx.w #$0003
    bne .L1
    ldx.w #$0000
.L2:
    txa
    sta.w menu_player
    sta.l bank0(menu_pad)
    rts

; The jump table of SaveDrawSideTexts.
    %at($C75F8F, $C76038)
SaveSideTextTable:
    dw lo16(SaveTextPlaceName)
    dw lo16(SaveTextMoney)
    dw lo16(SaveTextNumberAlone)
    dw lo16(SaveTextManaCount)
