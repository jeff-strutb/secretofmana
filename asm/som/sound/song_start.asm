; Starting a song: its echo, its notes, and the samples it needs that are not there yet.

; @routine C3:0198 SoundPlaySong
; WHAT IT DOES: Order 1: starts a song. The old song can be faded out first; the song's notes, the samples
; it needs and its instruments are sent to the sound program. A song that already plays with the same echo
; is left alone.
; HOW: The upper half of the order's third byte is the fade's time and the lower half the echo setting. The
; program answers the command once port 1 shows that the fade is over. Echo, effects if the last song
; had run over them, and the song follow, each step with a new count in port 0.
; The song's list of up to sixteen samples is compared with the slots at $1E28. Missing ones go behind the
; last loaded; if they would reach the echo buffer, the samples this song does not need are dropped and the
; rest moved together by the sound program itself. Last come three tables for the instruments from 32 up.
; Oddities: a song of even length is sent with two bytes too many. Making room does not look at the
; sixteenth slot, which is dropped even if it is needed. Neither the list of samples nor the search for a
; sample's slot has an end but a 0 or the sample.
; WAITS: for the end of the fade, and for the sound program at every step.
; Entry: order, 1; its other bytes at $1E01; s1, s2, s3, the first caller's Y, X and A, saved. Exit: nothing.
    %at($C30198, $C30198)
SoundPlaySong:
    sep #$20
    xba
    lda.b sound_order+2
    and.b #$0F
    pha
    lda.b sound_order+1
    pha
    plx
    cpx.b song_now
    beq SoundOrderEnd
    lda.w APUIO2
    beq .L3
    lda.b sound_order+2
    and.b #$F0
    beq .L3
    sta.w APUIO1
    lda.b #$83
.L1:
    cmp.w APUIO0
    beq .L1
    sta.w APUIO0
.L2:
    cmp.w APUIO0
    bne .L2
    lda.b #$00
    sta.w APUIO0
.L3:
    lda.b song_now
    bmi .L4
    sta.b song_before
    ldx.b song_now_echo
    stx.b song_before_how
.L4:
    lda.b sound_order+1
    sta.w APUIO1
    sta.b song_now
    lda.b sound_order+2
    sta.w APUIO2
    and.b #$0F
    sta.b song_now_echo
    lda.b sound_order+3
    sta.w APUIO3
    sta.b song_now_start
.L5:
    lda.w APUIO1
    bne .L5
    xba
.L6:
    cmp.w APUIO0
    beq .L6
    sta.w APUIO0
.L7:
    cmp.w APUIO0
    bne .L7
    inc a
    xba
    jsr.w SoundSendEcho
    lda.b #$02
    sta.w APUIO1
    lda.b effects_overwritten
    beq .L8
    jsr.w SoundSendEffects
.L8:
    ldx.w #$1A00
    stx.w APUIO2
    xba
    sta.w APUIO0
.L9:
    cmp.w APUIO0
    bne .L9
    rep #$20
    lda.b song_now
    and.w #$00FF
    pha
    asl a
    sta.b sound_number_twice
    pla
    clc
    adc.b sound_number_twice
    tax
    sep #$20
    lda.l song_sources,x
    sta.b sound_data_from
    lda.l song_sources+1,x
    sta.b sound_data_from+1
    lda.l song_sources+2,x
    sta.b sound_data_from+2
    ldy.b sound_data_from
    stz.b sound_data_from
    stz.b sound_data_from+1
    lda.b [sound_data_from],y
    xba
    iny
    bne .L10
    inc.b sound_data_from+2
.L10:
    lda.b [sound_data_from],y
    pha
    iny
    bne .L11
    inc.b sound_data_from+2
.L11:
    xba
    pha
    plx
    stz.b effects_overwritten
    cpx.w #$1200
    bcc .L12
    inc.b effects_overwritten
.L12:
    lda.b #$80
    xba
.L13:
    lda.b [sound_data_from],y
    sta.w APUIO2
    iny
    bne .L14
    inc.b sound_data_from+2
.L14:
    lda.b [sound_data_from],y
    sta.w APUIO3
    iny
    bne .L15
    inc.b sound_data_from+2
.L15:
    xba
    sta.w APUIO0
.L16:
    cmp.w APUIO0
    bne .L16
    inc a
    bne .L17
    inc a
.L17:
    xba
    dex
    dex
    bpl .L13
    rep #$20
    ldx.w #$0000
.L18:
    stz.b sample_needed,x
    stz.b samples_to_load,x
    inx
    inx
    cpx.w #$0020
    bne .L18
    lda.b before_song_now
    and.w #$FF00
    lsr a
    lsr a
    lsr a
    tax
    clc
    adc.w #$0020
    sta.b song_list_end
    lda.w #$1EAA
    sta.b sound_data_from
    lda.w #$1ECA
    sta.b sound_data_from+2
.L19:
    lda.l song_sample_lists,x
    sta.b (sound_data_from)
    inc.b sound_data_from
    inc.b sound_data_from
    ldy.w #$0000
.L20:
    cmp.w sample_slots,y
    beq .L21
    iny
    iny
    cpy.w #$0020
    bne .L20
    sta.b (sound_data_from+2)
    inc.b sound_data_from+2
    inc.b sound_data_from+2
    bra .L22
.L21:
    sta.w sample_needed,y
.L22:
    inx
    inx
    cpx.b song_list_end
    bne .L19
    lda.b samples_to_load
    bne .L23
    jmp.w .L61
.L23:
    stz.b samples_new_bytes
    sep #$20
    ldx.w #$0000
.L24:
    lda.b samples_to_load,x
    beq .L26
    phx
    dec a
    rep #$20
    and.w #$00FF
    pha
    asl a
    sta.b sound_number_twice
    pla
    clc
    adc.b sound_number_twice
    tax
    sep #$20
    lda.l sample_sources,x
    sta.b sound_data_from
    lda.l sample_sources+1,x
    sta.b sound_data_from+1
    lda.l sample_sources+2,x
    sta.b sound_data_from+2
    ldy.b sound_data_from
    stz.b sound_data_from
    stz.b sound_data_from+1
    lda.b [sound_data_from],y
    clc
    adc.b samples_new_bytes
    sta.b samples_new_bytes
    iny
    bne .L25
    inc.b sound_data_from+2
.L25:
    lda.b [sound_data_from],y
    adc.b samples_new_bytes+1
    sta.b samples_new_bytes+1
    plx
    inx
    inx
    bra .L24
.L26:
    ldx.w #$0000
    rep #$20
.L27:
    lda.b sample_slots,x
    beq .L28
    inx
    inx
    bra .L27
.L28:
    lda.b sample_starts,x
    clc
    adc.b samples_new_bytes
    bcs .L29
    cmp.b echo_buffer_start
    bcs .L29
    jmp.w .L47
.L29:
    ldx.w #$001E
.L30:
    lda.b sample_lengths+30,x
    bne .L31
    dex
    dex
    bne .L30
.L31:
    stx.b sample_slot_end
    ldx.w #$0000
.L32:
    lda.b sample_needed,x
    beq .L33
    inx
    inx
    cpx.w #$0020
    bne .L32
.L33:
    cpx.b sample_slot_end
    bne .L35
.L34:
    stz.b sample_slots,x
    inx
    inx
    cpx.w #$0020
    bne .L34
    jmp.w .L47
.L35:
    sep #$20
    lda.b #$07
    sta.w APUIO1
    stz.b sound_send_count
    ldy.w #$0000
    rep #$20
.L36:
    lda.w sample_needed,y
    beq .L38
.L37:
    iny
    iny
    cpy.b sample_slot_end
    bne .L36
    bra .L45
.L38:
    tyx
    bra .L40
.L39:
    lda.b sample_needed,x
    bne .L41
.L40:
    inx
    inx
    cpx.b sample_slot_end
    bne .L39
    bra .L45
.L41:
    stz.b sample_slots,x
    stz.b sample_needed,x
    sta.w sample_slots,y
    lda.b sample_starts,x
    sta.w APUIO2
    sep #$20
    lda.b sound_send_count
    sta.w APUIO0
.L42:
    cmp.w APUIO0
    bne .L42
    inc.b sound_send_count
    rep #$20
    lda.w sample_starts,y
    sta.w APUIO2
    sep #$20
    lda.b sound_send_count
    sta.w APUIO0
.L43:
    cmp.w APUIO0
    bne .L43
    inc.b sound_send_count
    rep #$20
    lda.b sample_lengths,x
    sta.w APUIO2
    sta.w sample_lengths,y
    clc
    adc.w sample_starts,y
    sta.w sample_starts+2,y
    sep #$20
    lda.b sound_send_count
    sta.w APUIO0
.L44:
    cmp.w APUIO0
    bne .L44
    inc.b sound_send_count
    rep #$20
    bra .L37
.L45:
    tyx
.L46:
    stz.b sample_slots,x
    inx
    inx
    cpx.w #$0020
    bne .L46
.L47:
    sep #$20
    lda.b #$03
    sta.w APUIO1
    ldx.w #$0000
.L48:
    lda.b sample_slots,x
    beq .L49
    inx
    inx
    bra .L48
.L49:
    stx.b sample_slot_end
    lda.b sample_starts,x
    sta.w APUIO2
    lda.b sample_starts+1,x
    sta.w APUIO3
    lda.b #$00
    sta.w APUIO0
.L50:
    cmp.w APUIO0
    bne .L50
    inc a
    sta.b sound_send_count
    ldx.w #$0000
.L51:
    sep #$20
    lda.b samples_to_load,x
    bne .L52
    jmp.w .L61
.L52:
    ldy.b sample_slot_end
    sta.w sample_slots,y
    phx
    dec a
    rep #$20
    and.w #$00FF
    pha
    asl a
    sta.b sound_number_twice
    pla
    clc
    adc.b sound_number_twice
    tax
    sep #$20
    lda.l sample_sources,x
    sta.b sound_data_from
    lda.l sample_sources+1,x
    sta.b sound_data_from+1
    lda.l sample_sources+2,x
    sta.b sound_data_from+2
    ldy.b sound_data_from
    stz.b sound_data_from
    stz.b sound_data_from+1
    lda.b [sound_data_from],y
    xba
    iny
    bne .L53
    inc.b sound_data_from+2
.L53:
    lda.b [sound_data_from],y
    iny
    bne .L54
    inc.b sound_data_from+2
.L54:
    xba
    rep #$20
    pha
    ldx.b sample_slot_end
    sta.b sample_lengths,x
    clc
    adc.b sample_starts,x
    sta.b sample_starts+2,x
    inx
    inx
    stx.b sample_slot_end
    plx
    sep #$20
.L55:
    lda.b [sound_data_from],y
    sta.w APUIO1
    iny
    bne .L56
    inc.b sound_data_from+2
.L56:
    lda.b [sound_data_from],y
    sta.w APUIO2
    iny
    bne .L57
    inc.b sound_data_from+2
.L57:
    lda.b [sound_data_from],y
    sta.w APUIO3
    iny
    bne .L58
    inc.b sound_data_from+2
.L58:
    lda.b sound_send_count
    sta.w APUIO0
.L59:
    cmp.w APUIO0
    bne .L59
    inc.b sound_send_count
    bne .L60
    inc.b sound_send_count
.L60:
    dex
    dex
    dex
    bne .L55
    plx
    inx
    inx
    brl .L51
.L61:
    rep #$20
    lda.b song_samples
    bne .L62
    jmp.w .L76
.L62:
    lda.w #$1EAA
    sta.b sound_data_from
    lda.w #$1F00
    sta.b sound_data_from+2
    lda.w #$1F40
    sta.b samples_new_bytes+1
    lda.w #$1FC0
    sta.b sound_envelopes_to
.L63:
    lda.b (sound_data_from)
    beq .L66
    inc.b sound_data_from
    inc.b sound_data_from
    ldy.w #$0000
.L64:
    cmp.w sample_slots,y
    beq .L65
    iny
    iny
    bra .L64
.L65:
    dec a
    asl a
    tax
    lda.l sample_tunings,x
    sta.b (sound_data_from+2)
    inc.b sound_data_from+2
    inc.b sound_data_from+2
    lda.w sample_starts,y
    sta.b (samples_new_bytes+1)
    inc.b samples_new_bytes+1
    inc.b samples_new_bytes+1
    clc
    adc.l sample_loops,x
    sta.b (samples_new_bytes+1)
    inc.b samples_new_bytes+1
    inc.b samples_new_bytes+1
    lda.l sample_envelopes,x
    sta.b (sound_envelopes_to)
    inc.b sound_envelopes_to
    inc.b sound_envelopes_to
    bra .L63
.L66:
    sep #$20
    lda.b #$02
    sta.w APUIO1
    ldx.w #$1F00
    phx
    pld
    ldx.w #$1840
    stx.w APUIO2
    lda.b #$00
    ldx.w #$FFFE
    bra .L68
.L67:
    ldy.b song_tunings,x
    sty.w APUIO2
.L68:
    sta.w APUIO0
.L69:
    cmp.w APUIO0
    bne .L69
    inc a
    inx
    inx
    cpx.w #$0040
    bne .L67
    ldx.w #$1980
    stx.w APUIO2
    lda.b #$00
    ldx.w #$FFFE
    bra .L71
.L70:
    ldy.b song_directory,x
    sty.w APUIO2
.L71:
    sta.w APUIO0
.L72:
    cmp.w APUIO0
    bne .L72
    inc a
    inx
    inx
    cpx.w #$0080
    bne .L70
    ldx.w #$18C0
    stx.w APUIO2
    lda.b #$00
    ldx.w #$FFFE
    bra .L74
.L73:
    ldy.b song_envelopes,x
    sty.w APUIO2
.L74:
    sta.w APUIO0
.L75:
    cmp.w APUIO0
    bne .L75
    inc a
    inx
    inx
    cpx.w #$0040
    bne .L73
.L76:
    sep #$20
    lda.b #$00
    sta.w APUIO1
    sta.w APUIO0
    jmp.w SoundOrderEnd

; @routine C3:060A SoundSendEcho
; WHAT IT DOES: Sends the echo a song is played with: delay, volume, feedback and filter.
; HOW: The lower half of the order's third byte picks four bytes from a table, sent two at a time. A new
; delay moves the start of the echo buffer, eight pages for each step under $FA00, a delay of 0 counted as
; 1; samples that reach that page are noted as gone.
; WAITS: for the sound program to answer both steps.
; Entry: count, in the high byte the count for port 0. Exit: in the high byte the next count, in the low byte
; the last byte sent.
    %at($C3060A, $C3060A)
SoundSendEcho:
    php
    sep #$20
    lda.b #$00
    pha
    lda.b sound_order+2
    and.b #$0F
    asl a
    asl a
    pha
    plx
    lda.l echo_settings,x
    sta.w APUIO2
    cmp.b echo_delay_now
    beq .L5
    sta.b echo_delay_now
    lda.b echo_delay_now
    bne .L1
    inc a
.L1:
    asl a
    asl a
    asl a
    eor.b #$FF
    inc a
    clc
    adc.b #$FA
    sta.b echo_buffer_start+1
    txy
    ldx.w #$0000
.L2:
    lda.b sample_starts+3,x
    cmp.b echo_buffer_start+1
    bcs .L3
    inx
    inx
    cpx.w #$0020
    bne .L2
    bra .L4
.L3:
    stz.b sample_slots,x
    inx
    cpx.w #$0020
    bne .L3
.L4:
    tyx
.L5:
    lda.l echo_settings+1,x
    sta.w APUIO3
    xba
    sta.w APUIO0
.L6:
    cmp.w APUIO0
    bne .L6
    inc a
    xba
    lda.l echo_settings+2,x
    sta.w APUIO2
    lda.l echo_settings+3,x
    sta.w APUIO3
    xba
    sta.w APUIO0
.L7:
    cmp.w APUIO0
    bne .L7
    inc a
    xba
    plp
    rts

; @routine C3:067E SoundSendEffects
; WHAT IT DOES: Sends the effects again, after a long song has been written over them.
; HOW: A block of words to $2C00 in the sound processor's memory; its length stands before the data. The
; count leaves out 0 while the words go.
; WAITS: for the sound program, at every step.
; Entry: count, in the high byte the count that opens the block. Exit: in the high byte 0, which ends the
; block and opens the next; in the low byte the count that would have come next.
    %at($C3067E, $C3067E)
SoundSendEffects:
    php
    sep #$20
    ldx.w #$2C00
    stx.w APUIO2
    xba
    sta.w APUIO0
.L1:
    cmp.w APUIO0
    bne .L1
    inc a
    xba
    ldx.w #$0000
    lda.l effects_length
    sta.b sound_send_count
    lda.l effects_length+1
    sta.b sound_send_count+1
.L2:
    lda.l effects_data,x
    sta.w APUIO2
    lda.l effects_data+1,x
    sta.w APUIO3
    inx
    inx
    xba
    sta.w APUIO0
.L3:
    cmp.w APUIO0
    bne .L3
    inc a
    bne .L4
    inc a
.L4:
    xba
    cpx.b sound_send_count
    bne .L2
    lda.b #$00
    xba
    plp
    rts
