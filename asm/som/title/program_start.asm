; How the title program starts and ends: it is set up, its first thread runs, and the game goes on.

; @routine E0:AD75 TitleProgramInit
; WHAT IT DOES: Sets up the whole title program: its memory, tables, messages, timers and screen.
; HOW: The memory comes first, then the program's tables are unpacked to $7E:5000 and every part makes what
; it needs. While title_sends_at_once is raised transfers are not left to the vertical blank. The four words in
; cartridge RAM behind the save files' first bytes, put together, start the random numbers. Three more
; pieces are unpacked, and the brightness is asked to go to 0.
; WAITS: no.
; Entry: nothing. Exit: A, of which only the high byte means anything.
    %title_at($E0AD75, $E0AD75)
TitleProgramInit:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.w #$032E
    sec
    sbc.w #$0000
    tax
    jsr.w TitleMemoryInit
    lda.w #$007E
    ldy.w #$5000
    xba
    ora.w #$00C7
    ldx.w #ver($B480,$B4C0)
    jsl SpriteDoorBlockCopy
    jsr.w TitleRegisterInit
    jsr.w TitleRegisterSetStart
    jsr.w TitleRegisterWrite
    jsr.w TitleRegisterKeep
    jsr.w TitleCopyInit
    inc.w title_sends_at_once
    lda.l save_memory+1
    eor.l save_memory+1025
    eor.l save_memory+2049
    eor.l save_memory+3073
    tax
    jsr.w TitleRandomSeed
    jsr.w TitleThreadInit
    jsr.w TitleMessageInit
    jsr.w TitleTimerInit
    jsr.w TitlePadInit
    jsr.w TitleTransferInit
    jsr.w TitleVramInit
    jsr.w TitlePaletteInit
    jsr.w TitleTilesInit
    jsr.w TitleTilemapInit
    lda.w #$007E
    ldy.w #$2000
    xba
    ora.w #$00DC
    ldx.w #$F240
    jsl SpriteDoorBlockCopy
    lda.w #$007E
    ldy.w #$4000
    xba
    ora.w #$00DC
    ldx.w #$E800
    jsl SpriteDoorBlockCopy
    lda.w #$007E
    ldy.w #$4C00
    xba
    ora.w #$00C7
    ldx.w #$C1C0
    jsl SpriteDoorBlockCopy
    lda.w #$0000
    jsr.w TitleRegisterTake
    lda.w #$0000
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    dec.w title_sends_at_once
    plb
    plp
    pld
    rts

; @routine E0:AE28 TitleProgramDone
; WHAT IT DOES: Stands where the program would be taken down after its threads have ended.
; HOW: The original only saves and restores registers.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0AE28, $E0AE28)
TitleProgramDone:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    plb
    plp
    pld
    rts

; @routine E0:AF0B TitleProgramIntro
; WHAT IT DOES: Runs the intro and then goes on into the game.
; HOW: Sets the program up, starts the intro's thread, and lets the threads run until the last has ended.
; Then the game's own start routines in bank C0 follow.
; WAITS: as the intro does.
; Entry: nothing. Exit: does not come back.
    %title_at($E0AF0B, $E0AF0B)
TitleProgramIntro:
    jsr.w TitleProgramInit
    ldx.w #ver($6488,$6499)
    lda.b #$7E
    jsr.w TitleThreadStart
    jsr.w TitleThreadRunAll
    jsr.w TitleProgramDone
    jsl TextDoorInit
    jsl RingDoorInit
    jml MenuDoorTitleChoice

; @routine E0:AF28 TitleProgramSky
; WHAT IT DOES: Runs the thread with the starry sky, and after it the intro.
; HOW: Sets the program up, starts the sky's thread, lets the threads run until the last has ended, and
; starts all over with TitleProgramIntro.
; WAITS: as the threads do.
; Entry: nothing. Exit: does not come back.
    %title_at($E0AF28, $E0AF28)
TitleProgramSky:
    jsr.w TitleProgramInit
    ldx.w #ver($5EC3,$5ED4)
    lda.b #$7E
    jsr.w TitleThreadStart
    jsr.w TitleThreadRunAll
    jsr.w TitleProgramDone
    jmp.w TitleProgramIntro
