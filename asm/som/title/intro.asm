; The intro: the presenter's name, the logo, the prologue over the picture, and what ends it.

; @routine E0:CD50 TitleIntroThread
; WHAT IT DOES: The intro's thread: gets sprites, scroll, screen and buttons ready, then runs the intro. The
; program starts it from its table of threads.
; HOW: One call after the other.
; WAITS: as the intro does.
; Entry: nothing. Exit: nothing.
    %title_at($E0CD50, $E0CD50)
TitleIntroThread:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.w #$0F01
    jsr.w TitleSpriteInit
    lda.w #$0000
    ldx.w #$0100
    ldy.w #$00E0
    jsr.w TitleScreenAreaSet
    jsr.w TitleIntroScreenInit
    jsr.w TitleIntroNothing
    jsr.w TitlePadWatchAdapters
    jsr.w TitleIntroRun
    jsr.w TitlePadWatchAdaptersEnd
    plb
    plp
    pld
    rtl

; @routine E0:D0CC TitleIntroSkipThread
; WHAT IT DOES: The thread a button starts: shows the logo if it has not been seen yet, fades out and tells
; the intro.
; HOW: Without the logo it fades out a step a frame, puts the logo up, fades in a step a frame and holds it
; for half a second. Then it fades out a step every four frames and sends an empty message. The copy of the
; brightness register that reached 0 in the first fade is never queued, so it is lost to the pool, and so is
; the one found at full brightness if the picture was already bright.
; WAITS: for frames.
; Entry: nothing. Exit: nothing.
    %title_at($E0D0CC, $E0D0CC)
TitleIntroSkipThread:
    phd
    php
    rep #$30
    sep #$20
    lda.w title_intro_logo_shown
    bne .L5
.L1:
    lda.b #$00
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    beq .L2
    dec.w title_record_head+2,x
    beq .L2
    jsr.w TitleRegisterQueue
    ldx.w #$0001
    jsr.w TitleThreadWait
    bra .L1
.L2:
    ldx.w #$0000
    jsr.w TitleIntroShowScreen
.L3:
    lda.b #$00
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    cmp.b #$0F
    beq .L4
    lda.w title_record_head+2,x
    inc a
    sta.w title_record_head+2,x
    pha
    jsr.w TitleRegisterQueue
    pla
    cmp.b #$0F
    beq .L4
    ldx.w #$0001
    jsr.w TitleThreadWait
    bra .L3
.L4:
    ldx.w #$001E
    jsr.w TitleThreadWait
.L5:
    lda.b #$00
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    beq .L6
    dec.w title_record_head+2,x
    beq .L6
    jsr.w TitleRegisterQueue
    ldx.w #$0004
    jsr.w TitleThreadWait
    bra .L5
.L6:
    jsr.w TitleRegisterQueue
    jsr.w TitleThreadParent
    pha
    jsr.w TitleMessageTake
    pla
    jsr.w TitleMessageSend
    plp
    pld
    rtl

; @routine E0:D1DA TitleIntroFadeOut
; WHAT IT DOES: Fades the screen out, a step every four frames, unless the intro is broken off.
; HOW: Takes the brightness down through the register's copy. While the skipping thread runs it only waits.
; If the screen is dark to begin with, the copy it borrowed is not given back.
; WAITS: for frames, through TitleIntroWait.
; Entry: nothing. Exit: A's low byte 1, and X the register's copy; or A's low byte 0 if the intro was
; broken off, and X as the wait left it.
    %title_at($E0D1DA, $E0D1DA)
TitleIntroFadeOut:
    phd
    php
    rep #$30
    sep #$20
.L1:
    ldx.w #$0004
    jsr.w TitleIntroWait
    cmp.b #$00
    beq .L3
    lda.w title_intro_skip
    bne .L1
    lda.b #$00
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    cmp.b #$00
    beq .L2
    dec a
    sta.w title_record_head+2,x
    pha
    jsr.w TitleRegisterQueue
    pla
    cmp.b #$00
    bne .L1
.L2:
    lda.b #$01
.L3:
    plp
    pld
    rts

; @routine E0:D20D TitleIntroFadeIn
; WHAT IT DOES: Fades the screen in, a step every four frames, unless the intro is broken off.
; HOW: As TitleIntroFadeOut, the other way, up to 15.
; WAITS: for frames, through TitleIntroWait.
; Entry: nothing. Exit: A's low byte the brightness, and X the register's copy; or A's low byte 0 if the
; intro was broken off, and X as the wait left it.
    %title_at($E0D20D, $E0D20D)
TitleIntroFadeIn:
    phd
    php
    rep #$30
    sep #$20
.L1:
    ldx.w #$0004
    jsr.w TitleIntroWait
    cmp.b #$00
    beq .L2
    lda.w title_intro_skip
    bne .L1
    lda.b #$00
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    cmp.b #$0F
    bcs .L2
    inc a
    sta.w title_record_head+2,x
    pha
    jsr.w TitleRegisterQueue
    pla
    cmp.b #$0F
    bcc .L1
.L2:
    plp
    pld
    rts

; @routine E0:D23E TitleIntroOpening
; WHAT IT DOES: The intro's first part: the presenter's name while the scenery and the sound load, then the
; logo with its song, over which the makers' names begin.
; HOW: Starts the scenery's thread, fades the name in, waits until the sound program is there, starts song
; $2D, and waits for the scenery's news and answers it. After 270 frames it fades out, puts the logo up,
; starts song $2C, fades in and starts the thread with the names. Each step may be the last.
; WAITS: for frames, the sound program and the scenery, through TitleIntroWait.
; Entry: A, whose high byte goes on. Exit: A's low byte 0 if the intro was broken off, else the number of the
; thread with the names; X as the last routine called leaves it.
    %title_at($E0D23E, $E0D23E)
TitleIntroOpening:
    phd
    php
    rep #$30
    sep #$20
    ldx.w #ver($5F12,$5F23)
    lda.b #$7E
    jsr.w TitleThreadStart
    sta.w title_intro_scenery
    ldx.w #$03A0
    jsr.w TitleIntroShowScreen
    jsr.w TitleIntroFadeIn
    cmp.b #$00
    bne .L2
.L1:
    jmp.w .L5
.L2:
    lda.w title_intro_sound_ready
    bne .L4
.L3:
    ldx.w #$0001
    jsr.w TitleIntroWait
    cmp.b #$00
    beq .L1
    lda.w title_intro_sound_ready
    beq .L3
.L4:
    lda.b #$01
    sta.l bank0(sound_order)
    lda.b #$2D
    sta.l bank0(sound_order)+1
    lda.b #$0B
    sta.l bank0(sound_order)+2
    lda.b #$0F
    sta.l bank0(sound_order)+3
    jsl SoundOrderDoor
    ldx.w #$7FFF
    jsr.w TitleIntroWait
    cmp.b #$00
    beq .L5
    jsr.w TitleMessageGive
    jsr.w TitleMessageTake
    lda.w title_intro_scenery
    jsr.w TitleMessageSend
    ldx.w #$010E
    jsr.w TitleIntroWait
    cmp.b #$00
    beq .L5
    jsr.w TitleIntroFadeOut
    cmp.b #$00
    beq .L5
    ldx.w #$0000
    jsr.w TitleIntroShowScreen
    ldx.w #$001E
    jsr.w TitleIntroWait
    cmp.b #$00
    beq .L5
    lda.b #$01
    sta.l bank0(sound_order)
    lda.b #$2C
    sta.l bank0(sound_order)+1
    lda.b #$0F
    sta.l bank0(sound_order)+2
    lda.b #$0F
    sta.l bank0(sound_order)+3
    jsl SoundOrderDoor
    jsr.w TitleIntroFadeIn
    cmp.b #$00
    beq .L5
    lda.b #$01
    sta.w title_intro_logo_shown
    ldx.w #ver($5EAA,$5EBB)
    lda.b #$7E
    jsr.w TitleThreadStart
    sta.w title_intro_text
.L5:
    plp
    pld
    rts

; @routine E0:D3AA TitleIntroStopPicture
; WHAT IT DOES: Takes the picture's band and all sprites away.
; HOW: Ends the transfer line by line, switches layer 1 off, and ends each of the 20 threads in the list of
; those with sprites, empty places too.
; WAITS: no.
; Entry: nothing. Exit: A, of which only the high byte means anything, as the last routine called leaves it;
; X the address after the list.
    %title_at($E0D3AA, $E0D3AA)
TitleIntroStopPicture:
    phd
    php
    rep #$30
    phb
    tsc
    tcd
    sep #$20
    ldx.w title_intro_band_transfer
    jsr.w TitleTransferGive
    stz.w title_intro_band_transfer
    stz.w title_intro_band_transfer+1
    lda.b #$2C
    jsr.w TitleRegisterTake
    lda.w title_record_head+2,x
    and.b #$FE
    sta.w title_record_head+2,x
    jsr.w TitleRegisterQueue
    lda.b #$14
    sta.b fp+1
    ldx.w #$0318
.L1:
    phx
    lda.w title_record_head,x
    jsr.w TitleThreadEnd
    plx
    stz.w title_record_head,x
    inx
    dec.b fp+1
    bne .L1
    pla
    plp
    pld
    rts

; @routine E0:D3EA TitleIntroThreadEnd
; WHAT IT DOES: What the intro's thread does when it is ended: ends all it had started.
; HOW: The picture and the sprites if the band is there, then the threads with the text and the scenery. The
; table of threads names it.
; WAITS: no.
; Entry: A, whose high byte goes on. Exit: nothing.
    %title_at($E0D3EA, $E0D3EA)
TitleIntroThreadEnd:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    ldx.w title_intro_band_transfer
    beq .L1
    jsr.w TitleIntroStopPicture
.L1:
    lda.w title_intro_text
    jsr.w TitleThreadEnd
    lda.w title_intro_scenery
    jsr.w TitleThreadEnd
    plb
    plp
    pld
    rtl

; @routine E0:D40D TitleIntroClosing
; WHAT IT DOES: The intro's last part: fades out, lets the scenery's thread end and clears up, so that the
; intro can start again.
; HOW: After the fade it sends the scenery an empty message, forgets both threads, takes the picture away and
; waits three seconds.
; WAITS: for frames, through TitleIntroWait.
; Entry: nothing. Exit: A's low byte 0 if the intro was broken off; X as the last wait left it.
    %title_at($E0D40D, $E0D40D)
TitleIntroClosing:
    phd
    php
    rep #$30
    phb
    tsc
    tcd
    sep #$20
    jsr.w TitleIntroFadeOut
    cmp.b #$00
    beq .L1
    ldx.w #$0004
    jsr.w TitleIntroWait
    cmp.b #$00
    beq .L1
    jsr.w TitleMessageTake
    lda.w title_intro_scenery
    jsr.w TitleMessageSend
    stz.w title_intro_text
    stz.w title_intro_scenery
    jsr.w TitleIntroStopPicture
    ldx.w #$00B4
    jsr.w TitleIntroWait
.L1:
    sta.b 1,s
    pla
    plp
    pld
    rts

; @routine E0:D473 TitleIntroRun
; WHAT IT DOES: Plays the intro over and over until a button is pressed, then clears up.
; HOW: Starts the thread that loads the sound program, stops for good on a 50 Hz console, and goes through
; the parts: opening, prologue over the picture's band, the scroll, the wider band, and six groups of ten
; sprites. Afterwards it fades out, waits until the sound program is loaded if it is not yet, and ends the
; threads that are still there. The sound's thread is ended twice, the second time under number 0, if it
; was ready.
; WAITS: for frames, a button and the sound program, through TitleIntroWait.
; Entry: X, which is not used. Exit: nothing.
    %title_at($E0D473, $E0D473)
TitleIntroRun:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    lda.b #$7E
    ldx.w #ver($649C,$64AD)
    jsr.w TitleThreadStart
    sta.w title_intro_sound
    stz.w title_intro_sound_ready
    jsr.w TitleIntroCheckConsole
.L1:
    jsr.w TitleIntroOpening
    cmp.b #$00
    beq .L4
    ldx.w #$0564
    jsr.w TitleIntroWait
    cmp.b #$00
    beq .L4
    jsr.w TitleIntroBandOpen
    cmp.b #$00
    beq .L4
    ldx.w #$00F0
    jsr.w TitleIntroWait
    cmp.b #$00
    beq .L4
    jsr.w TitleIntroScroll
    cmp.b #$00
    beq .L4
    ldx.w #ver($00C6,$0096)
    jsr.w TitleIntroWait
    cmp.b #$00
    beq .L4
    jsr.w TitleIntroBandWiden
    cmp.b #$00
    beq .L4
    lda.b #$02
    sta.b fp+1
.L2:
    lda.b #$03
    sta.b fp+2
.L3:
    jsr.w TitleIntroStartSprites
    ldx.w #$012C
    jsr.w TitleIntroWait
    cmp.b #$00
    beq .L4
    dec.b fp+2
    bne .L3
    ldx.w #$012C
    jsr.w TitleIntroWait
    cmp.b #$00
    beq .L4
    dec.b fp+1
    bne .L2
    jsr.w TitleIntroClosing
    cmp.b #$00
    bne .L1
.L4:
    lda.w title_intro_sound_ready
    beq .L5
    lda.w title_intro_sound
    jsr.w TitleThreadEnd
    stz.w title_intro_sound
.L5:
    jsr.w TitleIntroFadeOut
.L6:
    lda.w title_intro_sound_ready
    bne .L7
    ldx.w #$0001
    jsr.w TitleIntroWait
    bra .L6
.L7:
    lda.w title_intro_sound
    jsr.w TitleThreadEnd
    lda.w title_intro_scenery
    beq .L8
    jsr.w TitleThreadEnd
    lda.w title_intro_text
    jsr.w TitleThreadEnd
.L8:
    jsr.w TitleIntroStopPicture
    pla
    pla
    plp
    pld
    rts

; @routine E0:D54C TitleIntroSoundThread
; WHAT IT DOES: The thread that loads the sound program, tells the intro when it is there, and then keeps
; four colors of the text's palette moving. The intro starts it from the table of threads.
; HOW: Order $F0 goes to the sound program's first entry, which returns when all is loaded. The intro gets an
; empty message. Once the text's palette is there, colors 8 to 11 of it are sent every six frames; only the
; Japanese version has TitlePaletteTurnUp turn them round first, so in the US version they stand still.
; WAITS: for the sound program, then for ever, frame by frame.
; Entry: nothing. Exit: none.
    %title_at($E0D54C, $E0D54C)
TitleIntroSoundThread:
    phd
    php
    rep #$30
    sep #$20
    phb
    lda.b #$7F
    pha
    plb
    rep #$20
    lda.w #$00F0
    sta.l bank0(sound_order)
    jsl SoundStartDoor
    jsr.w TitleThreadParent
    pha
    jsr.w TitleMessageTake
    pla
    jsr.w TitleMessageSend
.L1:
    ldx.w title_intro_palette
    bne .L2
    ldx.w #$0001
    jsr.w TitleThreadWait
    bra .L1
.L2:
    ldx.w title_intro_palette
    lda.w #$0B08
if !JP
    jsr.w TitlePaletteTurnUp
endif
    lda.w #$0002
    jsr.w TitleTransferTake
    lda.w title_intro_palette
    clc
    adc.w #$0010
    sta.w title_record_head+2,x
    lda.w #$0008
    sta.w title_record_head+5,x
    sep #$20
    lda.b #$08
    sta.w title_record_head+10,x
    lda.b #$7F
    sta.w title_record_head+4,x
    rep #$20
    jsr.w TitleTransferAsk
    ldx.w #$0006
    jsr.w TitleThreadWait
    bra .L2

; @routine E0:D5B1 TitleIntroSoundThreadTail
; WHAT IT DOES: Nothing: the end of TitleIntroSoundThread, which its endless loop never reaches.
; HOW: The original pulls the saved registers here and returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0D5B1, $E0D5B4)
TitleIntroSoundThreadTail:
    plb
    plp
    pld
    rtl

; @routine E0:D5B5 TitleIntroSoundThreadEnd
; WHAT IT DOES: What the sound's thread does when it is ended: nothing.
; HOW: Returns. The table of threads names it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0D5B5, $E0D5B8)
TitleIntroSoundThreadEnd:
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
    rtl
