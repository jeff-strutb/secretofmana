; The weapon and magic skill screens: levels and experience, and the data of the chosen skill.

; @routine C7:62FD MenuSetupMagicSkills
; WHAT IT DOES: Sets up the magic skill screen.
; HOW: Help text 6, then as the weapon skill screen.
; WAITS: in the sending of the tiles.
; Entry: nothing. Exit: Y as the windows' drawing leaves it.
    %at($C762FD, $C763A6)
MenuSetupMagicSkills:
    lda.b #$06
    sta.w help_text
    bra MenuSetupSkills

; @routine C7:6304 MenuSetupWeaponSkills
; WHAT IT DOES: Sets up the weapon skill screen.
; HOW: Help text 5, then the part both skill screens share.
; WAITS: in the sending of the tiles.
; Entry: nothing. Exit: Y as the windows' drawing leaves it.
    %at($C76304, $C763AD)
MenuSetupWeaponSkills:
    lda.b #$05
    sta.w help_text

; @routine C7:6309 MenuSetupSkills
; WHAT IT DOES: The part of the set-up that both skill screens share.
; HOW: Draws the screen and the character's name, hides the sprites, then loads the icons and writes the
; list of the kind the help text's number tells. The windows are drawn anew and the grid's cursor is not
; lit yet.
; WAITS: in the sending of the tiles.
; Entry: nothing. Exit: Y as the windows' drawing leaves it.
    %at($C76309, $C763B2)
MenuSetupSkills:
    jsl MenuDrawScreenFar
    jsl TextMakeMemberName
    jsl MenuSpritesHideAllFar
    jsl MenuSetLitColors
    lda.w help_text
    cmp.b #$05
    beq .L1
    jsr.w MenuLoadMagicIcons
    jsr.w MenuListMagicSkills
    bra .L2
.L1:
    jsr.w MenuLoadWeaponIcons
    jsr.w MenuListWeaponSkills
.L2:
    jsl MenuDrawWindowsAnew
    jsl MenuFinishOpenFar
    lda.b #$08
    trb.w menu_state
    rtl

; @routine C7:6401 MenuShowSkillData
; WHAT IT DOES: Shows the data of the skill the cursor is on.
; HOW: Two routines, one for magic and one for weapons, by the screen's number.
; WAITS: in the sending of the tiles.
; Entry: nothing. Exit: Y as the marking of the choice leaves it.
    %at($C76401, $C764AA)
MenuShowSkillData:
    lda.w menu_screen
    cmp.b #$08
    bne .L1
    jsr.w MenuShowMagicData
    bra .L2
.L1:
    jsr.w MenuShowWeaponData
.L2:
    rtl

; @routine C7:6411 MenuShowWeaponData
; WHAT IT DOES: Shows a weapon's type, its energy orbs and its description.
; HOW: Starts with six line ends, which leave the lines empty for a weapon the party has not got; the
; text's end is then set at the choice's number of lines. The orbs are two numbers with a stroke between
; them, each stored one less than shown. The description goes by the number of the weapon as it is now.
; WAITS: in the sending of the tiles.
; Entry: nothing. Exit: Y as the marking of the choice leaves it.
    %at($C76411, $C764BA)
MenuShowWeaponData:
    jsr.w TextPutSixLineEnds
    lda.b #$00
    xba
    lda.w menu_choice
    tax
    lda.w weapon_kinds_owned,x
    cmp.b #$FF
    beq .L1
    ldx.w #$0000
if !JP == 0
    jsr.w TextPutBlank
else
    jsr.w TextPutBlankJp
endif
if !JP == 0
    ldy.w #$7BA5
else
    ldy.w #$77E9
endif
    jsr.w TextPutMenuText
if !JP == 0
    lda.b #$04
else
    lda.b #$07
endif
if !JP == 0
    jsr.w TextPutColumnDouble
else
    jsr.w TextPutColumn
endif
    phx
    rep #$20
    lda.w menu_choice
    and.w #$00FF
    asl a
    tax
    lda.l weapon_kind_names,x
    tay
    sep #$20
    plx
    jsr.w TextPutMenuText
    jsr.w TextPutLineEnd
    lda.b #$04
if !JP == 0
    jsr.w TextPutColumnDouble
else
    jsr.w TextPutColumn
endif
if !JP == 0
    ldy.w #$7BAA
else
    ldy.w #$77EE
endif
    jsr.w TextPutMenuText
if !JP == 0
    jsr.w TextPutTwoBlanks
endif
    lda.b #$00
    xba
    lda.w menu_choice
    tay
    lda.w weapon_levels,y
    phy
    inc a
    tay
    jsr.w TextPutSmallNumber
    ldy.w #ver($7BB5,$77F6)
    jsr.w TextPutMenuText
    ply
    lda.b #$00
    xba
    lda.w weapon_orbs,y
    inc a
    tay
    jsr.w TextPutSmallNumber
    jsr.w TextPutLineEnd
    rep #$20
    phx
    lda.w menu_choice
    and.w #$00FF
    tay
    jsl RingWeaponNumberDoor
    asl a
    tax
    lda.l weapon_description_pointers,x
    tay
    plx
    sep #$20
    jsr.w TextPutDescription
.L1:
    jsr.w MenuDrawSkillData
    rts

; @routine C7:649E MenuShowMagicData
; WHAT IT DOES: Lists the spells the character knows of the chosen element, with their descriptions.
; HOW: Six bits say which spells are known. The spells are numbered six an element, and the ones from 42
; on have the names and texts of the six before them. Original bug: the loop's count is in the register
; the description's place comes back in, so after a spell the loop goes on for that many rounds more. No
; bits are left by the last of them, so nothing is written but the running number at $7E:A1D0.
; WAITS: in the sending of the tiles.
; Entry: nothing. Exit: Y as the marking of the choice leaves it.
    %at($C7649E, $C76544)
MenuShowMagicData:
    jsr.w TextPutSixLineEnds
    lda.w menu_choice
    sta.w menu_count_rows
    jsr.w MenuGetSpellsKnown
    and.b #$3F
    beq .L4
    pha
    rep #$20
    lda.w menu_choice
    and.w #$00FF
    asl a
    sta.w menu_scratch
    asl a
    clc
    adc.w menu_scratch
    sep #$20
    ldy.w #$0006
    ldx.w #$0000
    sta.w text_shown_count
    pla
.L1:
    lsr a
    bcc .L3
    pha
    lda.b #$56
    sta.w window_map,x
    inx
    lda.w text_shown_count
    cmp.b #$2A
    bcc .L2
    sec
    sbc.b #$06
.L2:
    sta.w window_map,x
    pha
    inx
    lda.b #$08
if !JP == 0
    jsr.w TextPutColumnDouble
else
    jsr.w TextPutColumn
endif
if !JP == 0
    lda.b #$C5
else
    lda.b #$F5
endif
    sta.w window_map,x
    inx
    lda.b #$00
    xba
    pla
    rep #$20
    asl a
    phx
    tax
    lda.l spell_description_pointers,x
    tay
    sep #$20
    plx
    jsr.w TextPutDescription
    jsr.w TextPutLineEnd
    pla
.L3:
    inc.w text_shown_count
    dey
    bne .L1
.L4:
    jsr.w MenuDrawSkillData
    rts

; @routine C7:6512 MenuDrawSkillData
; WHAT IT DOES: Draws the lines made for the chosen skill and lights the choice again.
; HOW: Six lines. Drawing the windows anew takes the light off the choice; for the lighting the screen's
; number is 6 for a moment.
; WAITS: in the sending of the tiles.
; Entry: where the text ends. Exit: Y as the marking of the choice leaves it.
    %at($C76512, $C765B8)
MenuDrawSkillData:
    phx
    ldx.w #ver($6500,$64A0)
    stx.w text_vram_next
    ldx.w #$03C0
    stx.w menu_dma_bytes
    ldx.w #$01E0
    stx.w text_draw_step
    lda.b #$06
    sta.w menu_count_inner
    plx
    jsr.w TextDrawLines
    jsl MenuDrawWindowsAnew
    lda.w menu_screen
    pha
    lda.b #$06
    sta.w menu_screen
    jsl MenuMarkChoice
    pla
    sta.w menu_screen
    lda.b #$40
    tsb.w menu_flags
    rts

; @routine C7:6549 MenuListMagicSkills
; WHAT IT DOES: Writes the list of the eight elements: level, experience and name.
; HOW: An element without a known spell gets an empty line.
; WAITS: in the sending of the tiles.
; Entry: nothing. Exit: nothing.
    %at($C76549, $C765EF)
MenuListMagicSkills:
    ldx.w #$0000
    ldy.w #$0000
    lda.b #$00
    sta.w menu_count_rows
.L1:
    stx.w menu_work_word
    jsr.w TextPutTwoBlanks
if !JP == 0
    jsr.w TextPutTwoBlanks
else
    jsr.w MenuGetSpellsKnown
endif
if !JP == 0
    jsr.w MenuGetSpellsKnown
endif
    and.b #$3F
    beq .L2
    phy
    jsr.w MenuPutMagicLevel
if !JP == 0
    lda.b #$C5
else
    lda.b #$F5
endif
    sta.w window_map,x
    inx
    jsr.w MenuPutMagicExperience
    ply
    lda.w menu_count_rows
    clc
    adc.b #$2A
    sta.w window_map+1,x
    lda.b #$56
    sta.w window_map,x
    inx
    inx
.L2:
    jsr.w TextPutLineEnd
    stx.w menu_work_word
    ldx.w menu_work_word
    iny
    lda.w menu_count_rows
    inc a
    sta.w menu_count_rows
    cmp.b #$08
    bne .L1
    phx
    ldx.w #ver($7040,$6FE0)
    stx.w text_vram_next
    ldx.w #$0380
    stx.w menu_dma_bytes
    ldx.w #$01C0
    stx.w text_draw_step
    lda.b #$08
    sta.w menu_count_inner
    plx
    jsr.w TextDrawLines
    rts

; @routine C7:65B4 MenuListWeaponSkills
; WHAT IT DOES: Writes the list of the eight kinds of weapon: level, experience and name.
; HOW: A kind the party has not got ($FF) gets an empty line. The name is the weapon's as it is now.
; WAITS: in the sending of the tiles.
; Entry: nothing. Exit: nothing.
    %at($C765B4, $C76657)
MenuListWeaponSkills:
    ldx.w #$0000
    ldy.w #$0000
    lda.b #$00
    sta.w menu_count_rows
.L1:
    stx.w menu_work_word
    jsr.w TextPutTwoBlanks
if !JP == 0
    jsr.w TextPutTwoBlanks
endif
    lda.w weapon_kinds_owned,y
    inc a
    beq .L2
    phy
    jsr.w MenuPutWeaponLevel
if !JP == 0
    lda.b #$C5
else
    lda.b #$F5
endif
    sta.w window_map,x
    inx
    jsr.w MenuPutWeaponExperience
    ply
    jsl RingWeaponNumberDoor
    sta.w window_map+1,x
    lda.b #$55
    sta.w window_map,x
    inx
    inx
.L2:
    jsr.w TextPutLineEnd
    stx.w menu_work_word
    iny
    lda.w menu_count_rows
    inc a
    sta.w menu_count_rows
    cmp.b #$08
    bne .L1
    phx
    ldx.w #ver($7040,$6FE0)
    stx.w text_vram_next
    ldx.w #$0380
    stx.w menu_dma_bytes
    ldx.w #$01C0
    stx.w text_draw_step
    plx
    lda.b #$08
    sta.w menu_count_inner
    jsr.w TextDrawLines
    rts

; @routine C7:6619 MenuPutWeaponExperience
; WHAT IT DOES: Adds the two digits of a weapon skill's experience to the text.
; HOW: The stored byte goes through the weapon tables' routine, which is given the character's record and
; the kind of weapon.
; WAITS: no.
; Entry: the place in the text; the kind at $7E:A175. Exit: the next place.
    %at($C76619, $C766B9)
MenuPutWeaponExperience:
    phx
    ldx.w #$0050
    stx.w menu_count_inner
    jsr.w MenuFindSkillByte
    lda.w member_kind,x
    pha
    rep #$20
    lda.l bank0(menu_character)
    and.w #$00FF
    xba
    asl a
    tax
    lda.w menu_count_rows
    and.w #$00FF
    tay
    sep #$20
    pla
    jsl StatusDoorWeaponValue
    rep #$20
    and.w #$00FF
    tay
    sep #$20
    plx
    jsr.w TextPutSmallNumber
    rts

; @routine C7:664E MenuPutMagicExperience
; WHAT IT DOES: Adds the two digits of a magic skill's experience to the text.
; HOW: The byte is shown as it is stored.
; WAITS: no.
; Entry: the place in the text; the element at $7E:A175. Exit: the next place.
    %at($C7664E, $C766EE)
MenuPutMagicExperience:
    phx
    ldx.w #$0058
    stx.w menu_count_inner
    jsr.w MenuFindSkillByte
    lda.w member_kind,x
    tay
    plx
    jsr.w TextPutSmallNumber
    rts

; @routine C7:6661 MenuGetSpellsKnown
; WHAT IT DOES: Fetches which spells of an element the character knows.
; HOW: A byte an element in the character's record; the low six bits are the spells.
; WAITS: no.
; Entry: the element at $7E:A175. Exit: the byte.
    %at($C76661, $C76701)
MenuGetSpellsKnown:
    phx
    ldx.w #$0048
    stx.w menu_count_inner
    jsr.w MenuFindSkillByte
    lda.w member_kind,x
    plx
    rts

; @routine C7:6670 MenuPutMagicLevel
; WHAT IT DOES: Adds a magic skill's level to the text.
; HOW: Names the place of the magic levels to the shared routine.
; WAITS: no.
; Entry: the place in the text; the element at $7E:A175. Exit: the next place.
    %at($C76670, $C76710)
MenuPutMagicLevel:
    phx
    ldx.w #$0044
    stx.w menu_count_inner
    bra MenuPutSkillLevel

; @routine C7:6679 MenuPutWeaponLevel
; WHAT IT DOES: Adds a weapon skill's level to the text.
; HOW: Names the place of the weapon levels to the shared routine.
; WAITS: no.
; Entry: the place in the text; the kind at $7E:A175. Exit: the next place.
    %at($C76679, $C76719)
MenuPutWeaponLevel:
    phx
    ldx.w #$0040
    stx.w menu_count_inner

; @routine C7:6680 MenuPutSkillLevel
; WHAT IT DOES: Adds a skill's level, one digit, to the text.
; HOW: Two skills share a byte in the character's record, the even one in the upper half. The level is
; also left at $7E:A15A. In the Japanese version a page byte goes before the digit.
; WAITS: no.
; Entry: the place in the text; at $7E:A171 the levels' place in the record, at $A175 the skill.
; Exit: the next place.
    %at($C76680, $C76720)
MenuPutSkillLevel:
    lda.l bank0(menu_character)
    rep #$20
    xba
    and.w #$FF00
    asl a
    sta.w menu_scratch
    lda.w menu_count_rows
    and.w #$00FF
    lsr a
    php
    clc
    adc.w menu_scratch
    adc.w menu_count_inner
    tax
    plp
    sep #$20
    bcc .L1
    lda.w member_kind,x
    and.b #$0F
    bra .L2
.L1:
    lda.w member_kind,x
    and.b #$F0
    lsr a
    lsr a
    lsr a
    lsr a
.L2:
    sta.w menu_sprite_y
    clc
if !JP == 0
    adc.b #$B5
else
    adc.b #$80
    xba
    lda.b #$60
endif
    plx
if !JP
    sta.w window_map,x
    inx
    xba
endif
    sta.w window_map,x
    inx
    rts

; @routine C7:66BF MenuFindSkillByte
; WHAT IT DOES: Works out where a skill's byte lies in the character's record.
; HOW: 512 bytes a character, plus the skill, plus the place given.
; WAITS: no.
; Entry: the place at $7E:A171, the skill at $A175. Exit: A 0; X the offset from $7E:E180.
    %at($C766BF, $C76767)
MenuFindSkillByte:
    rep #$20
    lda.l bank0(menu_character)
    and.w #$00FF
    xba
    asl a
    sta.w menu_scratch
    lda.w menu_count_rows
    and.w #$00FF
    clc
    adc.w menu_scratch
    adc.w menu_count_inner
    tax
    lda.w #$0000
    sep #$20
    rts
