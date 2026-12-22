; Waiting in the intro: every wait takes in what the other threads and the buttons have to say.

; @routine E0:CFE2 TitleIntroSceneryMessage
; WHAT IT DOES: Takes in a message of the scenery's thread.
; HOW: Kinds 1, 2 and 4 are news for the one who waits (the thread sends 2 when all is loaded and 4 at its
; end). Any other is answered with an empty message, marked to go on if its value was 4.
; WAITS: no.
; Entry: the message. Exit: the kind in the low byte if it is news, else 0.
    %title_at($E0CFE2, $E0CFE2)
TitleIntroSceneryMessage:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    lda.w title_record_head+3,x
    sta.b fp+1
    lda.w title_record_head+4,x
    sta.b fp+2
    jsr.w TitleMessageGive
    lda.b fp+1
    cmp.b #$01
    beq .L2
    cmp.b #$02
    beq .L2
    cmp.b #$04
    beq .L2
    jsr.w TitleMessageTake
    lda.b fp+2
    cmp.b #$04
    bne .L1
    lda.b #$01
    sta.w title_record_head+3,x
.L1:
    lda.w title_intro_scenery
    jsr.w TitleMessageSend
    lda.b #$00
.L2:
    sta.b 2,s
    pla
    pla
    plp
    pld
    rts

; @routine E0:D023 TitleIntroSpriteMessage
; WHAT IT DOES: Takes a thread that has said it is done off the list of threads with sprites.
; HOW: Gives the message back and clears the sender's number where it first stands in the list.
; WAITS: no.
; Entry: the message. Exit: nothing.
    %title_at($E0D023, $E0D023)
TitleIntroSpriteMessage:
    phd
    php
    rep #$30
    phx
    tsc
    tcd
    sep #$20
    lda.w title_record_head+2,x
    sta.b fp+2
    jsr.w TitleMessageGive
    ldx.w #$0318
    lda.b #$14
    sta.b fp+1
    lda.b fp+2
.L1:
    cmp.w title_record_head,x
    beq .L2
    inx
    dec.b fp+1
    bne .L1
    bra .L3
.L2:
    stz.w title_record_head,x
.L3:
    pla
    pla
    plp
    pld
    rts

; @routine E0:D051 TitleIntroStartSprites
; WHAT IT DOES: Starts ten threads that each move a sprite across the screen.
; HOW: Each one's number goes into the next free place of the list. The search is not kept inside the list's
; 20 places.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %title_at($E0D051, $E0D051)
TitleIntroStartSprites:
    phd
    php
    rep #$30
    phb
    tsc
    tcd
    sep #$20
    lda.b #$0A
    sta.b fp+1
    ldx.w #$0318
.L1:
    phx
    lda.b #$7E
    ldx.w #ver($5F1C,$5F2D)
    jsr.w TitleThreadStart
    plx
    xba
.L2:
    lda.w title_record_head,x
    beq .L3
    inx
    bra .L2
.L3:
    xba
    sta.w title_record_head,x
    inx
    dec.b fp+1
    bne .L1
    pla
    plp
    pld
    rts

; @routine E0:D081 TitleIntroTextMessage
; WHAT IT DOES: Takes in a message of the thread that writes the prologue or the names of the makers.
; HOW: Kind 1 asks for the text layer: the answer carries its buffer's address. Any other kind says that the
; thread is done, and its number is forgotten.
; WAITS: no.
; Entry: the message. Exit: nothing.
    %title_at($E0D081, $E0D081)
TitleIntroTextMessage:
    phd
    php
    rep #$30
    sep #$20
    lda.w title_record_head+3,x
    pha
    jsr.w TitleMessageGive
    pla
    cmp.b #$01
    beq .L1
    stz.w title_intro_text
    bra .L2
.L1:
    jsr.w TitleMessageTake
    rep #$20
    lda.w title_intro_buffer
    sta.w title_record_head+4,x
    sep #$20
    lda.w title_intro_text
    jsr.w TitleMessageSend
.L2:
    plp
    pld
    rts

; @routine E0:D0AE TitleIntroSoundMessage
; WHAT IT DOES: Takes in the message that the sound program is loaded; from now on buttons count.
; HOW: Gives the message back, takes all five pads for this thread and sets which of their buttons are heard,
; then raises the flag the intro waits for.
; WAITS: no.
; Entry: A, whose high byte goes on; the message. Exit: nothing.
    %title_at($E0D0AE, $E0D0AE)
TitleIntroSoundMessage:
    phd
    php
    rep #$30
    sep #$20
    jsr.w TitleMessageGive
    lda.b #$05
    jsr.w TitlePadTake
    lda.b #$05
    ldx.w #$F0F0
    jsr.w TitlePadWantPressed
    lda.b #$01
    sta.w title_intro_sound_ready
    plp
    pld
    rts

; @routine E0:D14C TitleIntroSkip
; WHAT IT DOES: Breaks the intro off after a button: starts the thread that brings the logo up and fades out.
; HOW: Only once; if that thread is there already nothing is done. If the sound program is loaded it first
; gets order $80 with $20. The pads are given back, so that no further button is heard.
; WAITS: no.
; Entry: A, whose high byte goes on; X. Exit: A, of which only the high byte means anything, and X, as the
; last routine called leaves them.
    %title_at($E0D14C, $E0D14C)
TitleIntroSkip:
    phd
    php
    rep #$30
    sep #$20
    lda.w title_intro_skip
    bne .L2
    lda.w title_intro_sound_ready
    beq .L1
    lda.b #$80
    sta.l bank0(sound_order)
    lda.b #$20
    sta.l bank0(sound_order)+1
    jsl SoundOrderDoor
.L1:
    lda.b #$7E
    ldx.w #ver($6492,$64A3)
    jsr.w TitleThreadStart
    sta.w title_intro_skip
    lda.b #$05
    jsr.w TitlePadGive
.L2:
    plp
    pld
    rts

; @routine E0:D17F TitleIntroWait
; WHAT IT DOES: Waits a number of frames, taking in all messages that come, and says how the wait ended.
; HOW: The first wait has the time limit, those after a message only see what else is there. The sender
; decides who takes a message: the text's thread, the skipping thread, the sound's, the scenery's, or else a
; sprite's. A button starts the skipping thread, and the end of that thread ends the wait with 0; its message
; is not given back.
; WAITS: for the frames to pass, a message or a button.
; Entry: the frames, 0 for only what is there now. Exit: A's low byte 0 if the intro is broken off, 1 when
; the time is up, or the kind of the scenery's news; X 0, or the message of the skipping thread, or as
; TitleIntroSkip leaves it.
    %title_at($E0D17F, $E0D17F)
TitleIntroWait:
    phd
    php
    rep #$30
    sep #$20
    bra .L2
.L1:
    ldx.w #$0000
.L2:
    jsr.w TitleWaitOrButton
    cpx.w #$0000
    beq .L7
    lda.w title_record_head+2,x
    cmp.w title_intro_text
    beq .L4
    cmp.w title_intro_skip
    beq .L5
    cmp.w title_intro_sound
    beq .L6
    cmp.w title_intro_scenery
    beq .L3
    jsr.w TitleIntroSpriteMessage
    bra .L1
.L3:
    jsr.w TitleIntroSceneryMessage
    cmp.b #$00
    beq .L1
    ldx.w #$0000
    bra .L8
.L4:
    jsr.w TitleIntroTextMessage
    bra .L1
.L5:
    stz.w title_intro_skip
    lda.b #$00
    bra .L8
.L6:
    jsr.w TitleIntroSoundMessage
    bra .L1
.L7:
    cmp.b #$00
    bne .L8
    jsr.w TitleIntroSkip
    lda.w title_intro_skip
    bne .L1
.L8:
    plp
    pld
    rts
