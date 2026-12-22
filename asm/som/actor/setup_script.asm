; The setup scripts: what a boss's fight, or the map, needs before it starts.
; A script stands in bank C1: a byte that names the command, then its operands, words mostly, and
; $FF at the end. The place in the script is kept in $0230.

; @routine C2:21B7 ActorSetupRun
; WHAT IT DOES: Runs a setup script from its first command to its end.
; HOW: Steps over each command's byte before the command is run, so that it finds its operands.
; WAITS: no.
; Entry: script, its address in bank C1; index, what the low byte of X held. Exit: the low byte of X
; as the last command left it.
    %at($C221B7, $C22194)
ActorSetupRun:
    sta.b setup_script_at
    lda.w #$00C1
    sta.b setup_script_at+2
.L1:
    sep #$30
    lda.b [setup_script_at]
    cmp.b #$FF
    beq .L2
    rep #$30
    inc.b setup_script_at
    jsr.w ActorSetupCommand
    bra .L1
.L2:
    rep #$30
    rts

; @routine C2:21D2 ActorSetupCommand
; WHAT IT DOES: Runs one command of a setup script.
; HOW: Jumps through the table of 31 commands.
; WAITS: as the command does.
; Entry: command, 0 to 30. Exit: the low byte of X as the command left it.
    %at($C221D2, $C221AF)
ActorSetupCommand:
    and.w #$00FF
    asl a
    tax
    jmp.w (ActorSetupCommandTable,x)

; @routine C2:2218 ActorSetupColors
; WHAT IT DOES: Commands 0 and 1: puts a list of colors into one of the 16 sets.
; HOW: Operands: the number of the colors, the number of the set.
; WAITS: no.
; Entry: nothing. Exit: the low byte of X.
    %at($C22218, $C221F5)
ActorSetupColors:
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    tay
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    tax
    tya
    jmp.w EffectColorsLoad

; @routine C2:222A ActorSetupNothingFirst
; WHAT IT DOES: Commands 2 and 3: nothing.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2222A, $C22207)
ActorSetupNothingFirst:
    rts

; @routine C2:222B ActorSetupActor
; WHAT IT DOES: Command 4: brings an actor into play.
; HOW: Operands: the actor's flags, the address of its state routine.
; WAITS: no.
; Entry: nothing. Exit: the low byte of the new record's address.
    %at($C2222B, $C22208)
ActorSetupActor:
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    tay
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    tax
    jmp.w ActorMake

; @routine C2:223C ActorSetupNothingSecond
; WHAT IT DOES: Commands 5 and 6: nothing.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2223C, $C22219)
ActorSetupNothingSecond:
    rts

; @routine C2:223D ActorSetupClearActors
; WHAT IT DOES: Command 7: clears the actors' records and the sprite table.
; HOW: Goes on in the routine that does it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2223D, $C2221A)
ActorSetupClearActors:
    jmp.w ActorClearMemory

; @routine C2:2240 ActorSetupMusic
; WHAT IT DOES: Command 8: starts a piece of music.
; HOW: The operand is a word; its low byte is the number the sound program gets.
; WAITS: as the sound program does.
; Entry: nothing. Exit: nothing.
    %at($C22240, $C2221D)
ActorSetupMusic:
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    jmp.w SoundActorOrderOne

; @routine C2:2249 ActorSetupPictureToRam
; WHAT IT DOES: Commands 9 to 17: unpacks a picture into work RAM.
; HOW: The operand is the picture's number in the table at D0:BC52.
; WAITS: no.
; Entry: nothing. Exit: the low byte of X.
    %at($C22249, $C22226)
ActorSetupPictureToRam:
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    jmp.w ActorUnpackToRam

; @routine C2:2252 ActorSetupPictureToVram
; WHAT IT DOES: Command 18: unpacks a picture straight into video RAM.
; HOW: The operand is the picture's number in the table at D0:BC52.
; WAITS: no.
; Entry: nothing. Exit: the low byte of X.
    %at($C22252, $C2222F)
ActorSetupPictureToVram:
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    jmp.w ActorUnpackToVram

; @routine C2:225B ActorSetupPutWord
; WHAT IT DOES: Command 19: writes a word into work RAM.
; HOW: Operands: the address in bank 7E, the word. The address passes through $0233.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2225B, $C22238)
ActorSetupPutWord:
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    sta.b command_pointer
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    sta.b (command_pointer)
    rts

; @routine C2:226C ActorSetupSkipFirst
; WHAT IT DOES: Command 20: nothing any more; its operand is stepped over.
; HOW: Goes on in an empty routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2226C, $C22249)
ActorSetupSkipFirst:
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    jmp.w ActorSetupEmpty

; @routine C2:2275 ActorSetupSkipSecond
; WHAT IT DOES: Command 21: nothing any more; its operand is stepped over.
; HOW: Goes on in the same empty routine.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C22275, $C22252)
ActorSetupSkipSecond:
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    jmp.w ActorSetupEmpty

; @routine C2:227E ActorSetupPlacedActor
; WHAT IT DOES: Command 22: brings an actor into play and puts it where the map's list says.
; HOW: Operands as those of command 4; the rest is done by ActorPlaceFromMap.
; WAITS: as the routine that loads the enemy's data does.
; Entry: nothing. Exit: the low byte of X.
    %at($C2227E, $C2225B)
ActorSetupPlacedActor:
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    tay
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    tax
    jsr.w ActorMake
    jsr.w ActorPlaceFromMap
    rts

; @routine C2:23DA ActorSetupBoss
; WHAT IT DOES: Command 25: brings a boss into play and puts it where the map's list says.
; HOW: The operand is the boss's number; its record is filled from the table at D0:BC34.
; WAITS: as the routine that loads the enemy's data does.
; Entry: nothing. Exit: the low byte of X.
    %at($C223DA, $C223B7)
ActorSetupBoss:
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    jsr.w EnemyMakeFromDescription
    jsr.w ActorPlaceFromMap
    rts

; @routine C2:23E7 ActorSetupTurnPicture
; WHAT IT DOES: Command 26: unpacks a picture into the high bytes of video RAM, as mode 7 wants its dots.
; HOW: The operand is the picture's number in the table at D0:BC52.
; WAITS: no.
; Entry: nothing. Exit: the low byte of X.
    %at($C223E7, $C223C4)
ActorSetupTurnPicture:
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    jmp.w ActorUnpackTurnPicture

; @routine C2:2459 ActorSetupCall
; WHAT IT DOES: Command 28: runs a routine of this bank.
; HOW: Reads the operand and takes the first of the two steps over it; the rest is in ActorSetupJump.
; WAITS: as the routine does.
; Entry: nothing. Exit: nothing.
    %at($C22459, $C22436)
ActorSetupCall:
    lda.b [setup_script_at]
    inc.b setup_script_at

; @routine C2:245D ActorSetupJump
; WHAT IT DOES: Goes to the routine a setup script names.
; HOW: Takes the second step over the operand, then jumps through $0233. The scripts name one routine,
; C2:8F20 (C2:8F16 in the Japanese version), which unpacks one of two mode 7 pictures.
; WAITS: as the routine does.
; Entry: routine, its address in bank C2. Exit: nothing.
    %at($C2245D, $C2243A)
ActorSetupJump:
    inc.b setup_script_at
    sta.b command_pointer
    jmp.w (command_pointer)

; @routine C2:2464 ActorSetupTwicePackedPicture
; WHAT IT DOES: Command 29: unpacks a picture that is packed twice into video RAM.
; HOW: The operand is the picture's number in the table at D0:BC52.
; WAITS: no.
; Entry: nothing. Exit: the low byte of X.
    %at($C22464, $C22441)
ActorSetupTwicePackedPicture:
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    jmp.w ActorUnpackTwiceToVram

; @routine C2:246D ActorSetupTwicePackedTurnPicture
; WHAT IT DOES: Command 30: unpacks a picture that is packed twice into the high bytes of video RAM.
; HOW: The operand is the picture's number in the table at D0:BC52.
; WAITS: no.
; Entry: nothing. Exit: the low byte of X.
    %at($C2246D, $C2244A)
ActorSetupTwicePackedTurnPicture:
    lda.b [setup_script_at]
    inc.b setup_script_at
    inc.b setup_script_at
    jmp.w ActorUnpackTwiceTurnPicture

; @routine C2:272C ActorSetupEmpty
; WHAT IT DOES: Nothing; commands 20 and 21 end here.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2272C, $C22709)
ActorSetupEmpty:
    rts

; @routine C2:8F20 ActorSetupFightPicture
; WHAT IT DOES: The routine the setup scripts name: unpacks one of two mode 7 pictures.
; HOW: Picture $19 while the word at $E6B6 is 0, else $18.
; WAITS: as the unpacking does.
; Entry: nothing. Exit: nothing.
    %at($C28F20, $C28F16)
ActorSetupFightPicture:
    lda.w first_enemy_own_word
    bne .L1
    lda.w #$0019
    jsr.w ActorUnpackTurnPicture
    rts
.L1:
    lda.w #$0018
    jsr.w ActorUnpackTurnPicture
    rts

; The jump table of ActorSetupCommand.
    %at($C221DA, $C221B7)
ActorSetupCommandTable:
    dw lo16(ActorSetupColors)
    dw lo16(ActorSetupColors)
    dw lo16(ActorSetupNothingFirst)
    dw lo16(ActorSetupNothingFirst)
    dw lo16(ActorSetupActor)
    dw lo16(ActorSetupNothingSecond)
    dw lo16(ActorSetupNothingSecond)
    dw lo16(ActorSetupClearActors)
    dw lo16(ActorSetupMusic)
    dw lo16(ActorSetupPictureToRam)
    dw lo16(ActorSetupPictureToRam)
    dw lo16(ActorSetupPictureToRam)
    dw lo16(ActorSetupPictureToRam)
    dw lo16(ActorSetupPictureToRam)
    dw lo16(ActorSetupPictureToRam)
    dw lo16(ActorSetupPictureToRam)
    dw lo16(ActorSetupPictureToRam)
    dw lo16(ActorSetupPictureToRam)
    dw lo16(ActorSetupPictureToVram)
    dw lo16(ActorSetupPutWord)
    dw lo16(ActorSetupSkipFirst)
    dw lo16(ActorSetupSkipSecond)
    dw lo16(ActorSetupPlacedActor)
    dw lo16(ActorSetupBlankLayer)
    dw lo16(ActorSetupClearRecords)
    dw lo16(ActorSetupBoss)
    dw lo16(ActorSetupTurnPicture)
    dw lo16(ActorSetupClearTurnLayer)
    dw lo16(ActorSetupCall)
    dw lo16(ActorSetupTwicePackedPicture)
    dw lo16(ActorSetupTwicePackedTurnPicture)
