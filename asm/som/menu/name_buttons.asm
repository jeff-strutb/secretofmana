; What the buttons do on the screen where a name is spelled.

; @routine C0:318E MenuNameAddLetter
; WHAT IT DOES: B on the name screen: puts the letter in the frame at the end of the name.
; HOW: Not if B was held at the last look, not past six letters, and not if the frame stands on an empty
; place. The letter is written on the screen map, the writing place goes on by one tile and the taking
; sound plays.
; WAITS: no.
; Entry: Y, handed through. Exit: Y, the sound's if it played.
    %at($C0318E, $C0352A)
MenuNameAddLetter:
    jsr.w MenuPadOffset
    lda.w menu_pads_held_before+1,x
    and.b #$80
    bne MenuNameNothing
    lda.w name_length
    cmp.b #$06
    beq MenuNameNothing
    jsl NameEntryPickLetter
    bcs MenuNameNothing
    jsl NameEntryDrawLetter
    inc.w window_put_column
    inc.w window_put_column
    inc.w name_length
    jsr.w MenuSoundConfirm

; @routine C0:31B5 MenuNameNothing
; WHAT IT DOES: The common return of the letter routines.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C031B5, $C03551)
MenuNameNothing:
    rts

; @routine C0:31B6 MenuNameSelect
; WHAT IT DOES: Select on the name screen: takes the last letter away.
; HOW: Only if Select was not held at the last look.
; WAITS: no.
; Entry: Y, handed through. Exit: Y.
    %at($C031B6, $C03552)
MenuNameSelect:
    jsr.w MenuPadOffset
    lda.w menu_pads_held_before+1,x
    and.b #$20
    bne MenuNameRubOutNothing
    bra MenuNameRubOut

; @routine C0:31C2 MenuNameY
; WHAT IT DOES: Y on the name screen: takes the last letter away.
; HOW: Only if Y was not held at the last look.
; WAITS: no.
; Entry: Y, handed through. Exit: Y.
    %at($C031C2, $C0355E)
MenuNameY:
    jsr.w MenuPadOffset
    lda.w menu_pads_held_before+1,x
    and.b #$40
    bne MenuNameRubOutNothing

; @routine C0:31CC MenuNameRubOut
; WHAT IT DOES: Takes the last letter of the name away, if there is one.
; HOW: The writing place goes back by one tile, empty tiles are written there and the cancel sound plays.
; WAITS: no.
; Entry: Y, handed through. Exit: Y, the sound's if it played.
    %at($C031CC, $C03568)
MenuNameRubOut:
    lda.w name_length
    beq MenuNameNothing
    dec.w window_put_column
    dec.w window_put_column
    jsl NameEntryEraseLetter
    dec.w name_length
    jsr.w MenuSoundCancel

; @routine C0:31E1 MenuNameRubOutNothing
; WHAT IT DOES: The common return of the routines that take a letter away.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C031E1, $C0357D)
MenuNameRubOutNothing:
    rts

; @routine C0:31E2 MenuNameDone
; WHAT IT DOES: Start on the name screen: takes the name.
; HOW: Not while Start is still held. With at least one letter the name is stored and compared with the
; names of the others; if it differs a sound plays and the screen is left. An empty name, or one that is
; taken, gives the refusing sound.
; WAITS: no.
; Entry: Y, handed through. Exit: Y, the sound's if one played.
    %at($C031E2, $C0357E)
MenuNameDone:
    jsr.w MenuPadOffset
    lda.w menu_pads_held_before+1,x
    and.b #$10
    bne .L2
    lda.w name_length
    beq .L1
    jsl NameEntryStoreName
    jsl NameEntryCheckUnique
    lda.w menu_count_inner
    beq .L1
    lda.b #$07
    jsr.w MenuSound
    lda.b #$01
    tsb.w menu_flags
    bra .L2
.L1:
    lda.b #$03
    jsr.w MenuSound
.L2:
    rts

; @routine C0:3210 MenuNameLeftOrUp
; WHAT IT DOES: American version: left on the name screen, the frame goes one letter to the left.
; Japanese version: up, the frame goes one line up.
; HOW: Sets the pause before the direction repeats, moves the frame, and from the first place goes round
; to the last.
; WAITS: no.
; Entry: nothing. Exit: Y as the drawing leaves it.
    %at($C03210, $C035AC)
MenuNameLeftOrUp:
    jsr.w MenuNameRepeatPause
if !JP == 0
    lda.w menu_sprite_x
else
    lda.w menu_sprite_y
endif
    sec
if !JP == 0
    sbc.b #$08
    cmp.b #$13
    bcs MenuNameFrameToColumn
    lda.b #$DB
    bra MenuNameFrameToColumn
else
    sbc.b #$10
    cmp.b #$48
    bcs MenuNameFrameToLine
    lda.b #$C8
    bra MenuNameFrameToLine
endif

if !JP
; @routine_jp C0:35BD MenuNameDown
; WHAT IT DOES: Down on the name screen: the frame goes one line down.
; HOW: Sets the pause before the direction repeats; from the last line it goes round to the first.
; WAITS: no.
; Entry: nothing. Exit: Y as the drawing leaves it.
    %at($C035BD, $C035BD)
MenuNameDown:
    jsr.w MenuNameRepeatPause
    lda.w menu_sprite_y
    clc
    adc.b #$10
    cmp.b #$D0
    bcc MenuNameFrameToLine
    lda.b #$48
endif

if !JP
; @routine_jp C0:35CC MenuNameFrameToLine
; WHAT IT DOES: Puts the frame on a line and plays the cursor's sound.
; HOW: Stores the line and draws the frame.
; WAITS: no.
; Entry: the line. Exit: the sound's Y.
    %at($C035CC, $C035CC)
MenuNameFrameToLine:
    sta.w menu_sprite_y
    jsl NameEntryPlaceFrame
    jsr.w MenuSoundCursor
    rts
endif

if !JP
; @routine_jp C0:35D7 MenuNameLeft
; WHAT IT DOES: Left on the name screen: the frame goes one letter to the left.
; HOW: Sets the pause before the direction repeats; from the first column it goes round to the last.
; WAITS: no.
; Entry: nothing. Exit: Y as the drawing leaves it.
    %at($C035D7, $C035D7)
MenuNameLeft:
    jsr.w MenuNameRepeatPause
    lda.w menu_sprite_x
    sec
    sbc.b #$08
    cmp.b #$10
    bcs MenuNameFrameToColumn
    lda.b #$D8
    bra MenuNameFrameToColumn
endif

; @routine C0:3221 MenuNameRight
; WHAT IT DOES: Right on the name screen: the frame goes one letter to the right.
; HOW: Sets the pause before the direction repeats; from the last column it goes round to the first.
; WAITS: no.
; Entry: nothing. Exit: Y as the drawing leaves it.
    %at($C03221, $C035E8)
MenuNameRight:
    jsr.w MenuNameRepeatPause
    lda.w menu_sprite_x
    clc
    adc.b #$08
    cmp.b #$E0
    bcc MenuNameFrameToColumn
if !JP == 0
    lda.b #$13
else
    lda.b #$10
endif

; @routine C0:3230 MenuNameFrameToColumn
; WHAT IT DOES: Puts the frame on a column and plays the cursor's sound.
; HOW: Stores the column and draws the frame. With up or down held as well there is no sound here.
; WAITS: no.
; Entry: the column. Exit: Y as the last routine leaves it.
    %at($C03230, $C035F7)
MenuNameFrameToColumn:
    sta.w menu_sprite_x
    jsl NameEntryPlaceFrame
    jsr.w MenuPadOffset
    lda.b pads_held+1,x
    and.b #$0C
    bne .L1
    jsr.w MenuSoundCursor
.L1:
    rts

; @routine C0:3244 MenuNameNoButton
; WHAT IT DOES: On the name screen with no button held: the next look at the pads is in the next frame.
; HOW: Sets the count of frames one short of the value at which the pads are looked at.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03244, $C0360B)
MenuNameNoButton:
    lda.b #$03
    sta.w menu_pad_wait
    rts

; @routine C0:324A MenuNameRepeatPause
; WHAT IT DOES: Makes the first step of a held direction wait longer before the next.
; HOW: If no direction was held at the last look, the count of frames starts 18 short of the next look.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0324A, $C03611)
MenuNameRepeatPause:
    jsr.w MenuPadOffset
    lda.w menu_pads_held_before+1,x
    and.b #$0F
    bne .L1
    lda.b #$F2
    sta.w menu_pad_wait
.L1:
    rts
