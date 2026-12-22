; Loading the sound program into the sound processor after a reset.

; @routine C3:002C SoundStart
; WHAT IT DOES: Gets the sound program going when the game starts, or finds it still running after a reset
; that did not reach the sound processor.
; HOW: Looks up to 2048 times for the boot program's $AA and $BB in the ports. If it does not answer, and the
; notes in work RAM say that the program was loaded (the end of the fixed samples stands at both places it is
; kept) and the order in hand is $F0, the program is taken to be running. In every other case it is
; loaded. The caller's registers are saved for the end; the C gives zeros for them.
; WAITS: for the boot program, 2048 looks at most; then as the way it takes.
; Entry: the order at $1E00. Exit: nothing.
    %at($C3002C, $C3002C)
SoundStart:
    phb
    phd
    php
    rep #$20
    rep #$10
    pha
    phx
    phy
    sep #$20
    lda.b #$00
    pha
    plb
    ldx.w #$1E00
    phx
    pld
    ldx.w #$BBAA
    ldy.w #$0800
.L1:
    cpx.w APUIO0
    beq SoundUpload
    dey
    bne .L1
    ldy.b fixed_samples_end
    beq SoundUpload
    cpy.b sample_starts
    bne SoundUpload
    lda.b #$F0
    cmp.b sound_order
    bne SoundUpload

; @routine C3:005D SoundStopLeftOver
; WHAT IT DOES: Quiets a sound program that ran on through a reset, and forgets the songs and samples of
; before.
; HOW: Kind 8 in port 1 and 0 in port 0 break off a transfer it may be waiting in, without starting the song.
; The notes from $1E00 to $1EEF are cleared; those after them, on the echo and the fixed samples, still hold.
; The first sample slot begins after the fixed samples again. Then the order $F0, stop everything, is given.
; WAITS: as the order does.
; Entry: s1, s2, s3, the first caller's Y, X and A, saved. Exit: nothing.
    %at($C3005D, $C3005D)
SoundStopLeftOver:
    lda.b #$08
    sta.w APUIO1
    lda.b #$00
    sta.w APUIO0
    ldx.w #$00F0
.L1:
    sta.w before_sound_ram,x
    dex
    bne .L1
    ldy.b fixed_samples_end
    sty.b sample_starts
    dec a
    sta.b song_now
    lda.b #$F0
    sta.b sound_order
    jmp.w SoundTakeOrder

; @routine C3:007E SoundUpload
; WHAT IT DOES: Loads the sound program, the effects and the samples that are always there into the sound
; processor, starts the program, and sets up the notes the game keeps on it.
; HOW: The console's boot protocol: $CC opens the first block, then each byte goes to port 1 with a count
; from 0 in port 0, which the boot program answers. A count at least three further, never 0, opens the
; next of the six blocks, or, with 0 in port 1, starts the program at $0200. Then the 256 bytes at $1E00
; are cleared, no song is playing, the first free place for samples is the end of the fixed ones, and the
; echo has a delay of 2, so that its buffer begins 16 pages under $FA00. An empty loop of 2048 passes
; gives the program time to start.
; WAITS: for the boot program, at every step.
; Entry: ready, what ports 0 and 1 show when the boot program is ready; s1, s2, s3, the first caller's Y, X
; and A, saved. Exit: nothing.
    %at($C3007E, $C3007E)
SoundUpload:
    cpx.w APUIO0
    bne SoundUpload
    ldx.w #$0000
    lda.l sound_block_targets
    sta.w APUIO2
    lda.l sound_block_targets+1
    sta.w APUIO3
    lda.b #$CC
    sta.w APUIO1
    sta.w APUIO0
.L1:
    cmp.w APUIO0
    bne .L1
.L2:
    lda.b #$00
    xba
    lda.l sound_block_sources,x
    sta.b sound_data_from
    lda.l sound_block_sources+1,x
    sta.b sound_data_from+1
    lda.b #$C3
    sta.b sound_data_from+2
    ldy.w #$0000
    lda.b [sound_data_from],y
    clc
    adc.b #$02
    sta.b sound_send_count
    iny
    lda.b [sound_data_from],y
    adc.b #$00
    sta.b sound_send_count+1
    iny
.L3:
    lda.b [sound_data_from],y
    sta.w APUIO1
    xba
    sta.w APUIO0
.L4:
    cmp.w APUIO0
    bne .L4
    inc a
    xba
    iny
    cpy.b sound_send_count
    bne .L3
    xba
    inc a
    inc a
    inc a
    bne .L5
    inc a
.L5:
    inx
    inx
    cpx.w #$000C
    beq .L7
    xba
    lda.l sound_block_targets,x
    sta.w APUIO2
    lda.l sound_block_targets+1,x
    sta.w APUIO3
    xba
    sta.w APUIO1
    sta.w APUIO0
.L6:
    cmp.w APUIO0
    bne .L6
    bra .L2
.L7:
    ldy.w #$0200
    sty.w APUIO2
    xba
    lda.b #$00
    sta.w APUIO1
    xba
    sta.w APUIO0
.L8:
    cmp.w APUIO0
    bne .L8
    xba
    sta.w APUIO0
    ldx.w #$0100
.L9:
    sta.w before_sound_ram,x
    dex
    bne .L9
    lda.b #$FF
    sta.b song_now
    rep #$20
    lda.l fixed_samples_length
    clc
    adc.w #$4800
    sta.b fixed_samples_end
    sta.b sample_starts
    ldx.w #$0800
.L10:
    dex
    bne .L10
    sep #$20
    lda.b #$00
    sta.b sound_bytes_unread
    lda.b #$C3
    sta.b sound_bytes_unread+1
    lda.b #$02
    sta.b echo_delay_now
    bne .L11
    inc a
.L11:
    asl a
    asl a
    asl a
    eor.b #$FF
    inc a
    clc
    adc.b #$FA
    sta.b echo_buffer_start+1
    stz.b echo_buffer_start
    bra SoundOrderEnd
