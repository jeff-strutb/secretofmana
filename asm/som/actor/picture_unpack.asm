; Unpacking the actors' pictures.
; The packing suits tiles of two planes a row: a control byte stands before every eight bytes, highest
; bit first. A bit 1 takes the next byte of the packed data, a bit 0 repeats the byte two places back,
; the same plane one line up.
; 
; Working places: $0279 where the packed data is, $027C where work RAM is written, $0268 the size,
; $026A the last byte and $026C the one before it, $026E the control bits left.

; @routine C2:2476 EffectUnpackPieces
; WHAT IT DOES: Unpacks the pieces of picture an effect needs into work RAM.
; HOW: The table at D0:BAC0 says which list of four the effect uses; $0246 is the place in the lists.
; WAITS: no.
; Entry: effect, its number. Exit: nothing.
    %at($C22476, $C22453)
EffectUnpackPieces:
    tax
    lda.l effect_piece_lists,x
    and.w #$00FF
    asl a
    asl a
    sta.b multiply_a

; @routine C2:2482 EffectUnpackNextPiece
; WHAT IT DOES: Finds the next piece in the list and unpacks it; an $FF ends the list.
; HOW: The list holds numbers of pieces; the table at D0:BB0C gives their addresses in bank DB. Goes on
; in EffectUnpackPiece, which comes back here for the next one. A list of four full pieces runs on into
; the next list.
; WAITS: no.
; Entry: nothing in registers; the place in the lists in $0246. Exit: nothing.
    %at($C22482, $C2245F)
EffectUnpackNextPiece:
    ldx.b multiply_a
    lda.l picture_piece_lists,x
    and.w #$00FF
    cmp.w #$00FF
    beq EffectUnpackEnd
    asl a
    tax
    lda.l picture_pieces,x
    sta.b actor_source
    lda.w #$0400
    sta.b picture_scratch_1

; @routine C2:249D EffectUnpackPiece
; WHAT IT DOES: Unpacks one piece of an effect's picture, then goes on with the list.
; HOW: The first piece of a list goes to 7F:7000, each further one $400 behind the one before.
; WAITS: no.
; Entry: nothing in registers; address and size in $0279 and $0268. Exit: nothing.
    %at($C2249D, $C2247A)
EffectUnpackPiece:
    lda.b multiply_a
    and.w #$0003
    xba
    asl a
    asl a
    clc
    adc.w #$7000
    sta.b actor_target
    sep #$20
    lda.b #$DB
    sta.b actor_source+2
    lda.b #$7F
    sta.b actor_target+2
    rep #$20
    stz.b picture_scratch_2
    stz.b picture_scratch_3
    jsr.w ActorUnpackBytes
    inc.b multiply_a
    bra EffectUnpackNextPiece

; @routine C2:24C2 EffectUnpackEnd
; WHAT IT DOES: Nothing; the end of a list of pieces.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C224C2, $C2249F)
EffectUnpackEnd:
    rts

; @routine C2:24C3 ActorUnpackToRam
; WHAT IT DOES: Unpacks a picture into work RAM.
; HOW: Its entry of eight bytes at D0:BC52: bank of the packed data, bank to write to, address of the
; packed data, address to write to, size.
; WAITS: no.
; Entry: picture, its number. Exit: 0, the count that ran out.
    %at($C224C3, $C224A0)
ActorUnpackToRam:
    asl a
    asl a
    asl a
    tax
    sep #$20
    lda.l packed_picture_bank,x
    sta.b actor_source+2
    lda.l packed_picture_to_bank,x
    sta.b actor_target+2
    rep #$20
    lda.l packed_picture_from,x
    sta.b actor_source
    lda.l packed_picture_to,x
    sta.b actor_target
    lda.l packed_picture_size,x
    sta.b picture_scratch_1
    stz.b picture_scratch_2
    stz.b picture_scratch_3
    jsr.w ActorUnpackBytes
    rts

; @routine C2:24F1 ActorUnpackBytes
; WHAT IT DOES: Unpacks to work RAM.
; HOW: Eight bytes for each control byte. Each store is two bytes wide, so one byte behind the end is
; written too. When a block ends exactly at $4000, the next goes to $6000: the picture steps over
; whatever lies between.
; WAITS: no.
; Entry: nothing in registers; the working places set. Exit: 0, the count that ran out.
    %at($C224F1, $C224CE)
ActorUnpackBytes:
    sep #$10
    clc
    lda.b picture_scratch_1
    adc.w #$0007
    lsr a
    lsr a
    lsr a
    sta.b picture_scratch_1
.L1:
    lda.b [actor_source]
    xba
    sta.b picture_scratch_4
    inc.b actor_source
    ldx.b #$08
.L2:
    asl.b picture_scratch_4
    bcc .L3
    lda.b [actor_source]
    inc.b actor_source
    bra .L4
.L3:
    lda.b picture_scratch_3
.L4:
    ldy.b picture_scratch_2
    sty.b picture_scratch_3
    sta.b picture_scratch_2
    sta.b [actor_target]
    inc.b actor_target
    dex
    bne .L2
    lda.b actor_target
    cmp.w #$4000
    bne .L5
    clc
    adc.w #$2000
    sta.b actor_target
.L5:
    dec.b picture_scratch_1
    bne .L1
    rep #$10
    rts

; @routine C2:2534 ActorUnpackToVram
; WHAT IT DOES: Unpacks a picture straight into video RAM.
; HOW: The same entries as ActorUnpackToRam; the address to write to is one of video RAM.
; WAITS: no; the screen must be off.
; Entry: picture, its number. Exit: 0, the count that ran out.
    %at($C22534, $C22511)
ActorUnpackToVram:
    asl a
    asl a
    asl a
    tax
    sep #$20
    lda.l packed_picture_bank,x
    sta.b actor_source+2
    rep #$20
    lda.l packed_picture_from,x
    sta.b actor_source
    lda.l packed_picture_to,x
    sta.l VMADDL
    lda.l packed_picture_size,x
    sta.b picture_scratch_1
    stz.b picture_scratch_2
    stz.b picture_scratch_3
    jsr.w ActorUnpackVramBytes
    rts

; @routine C2:255E ActorUnpackVramBytes
; WHAT IT DOES: Unpacks to video RAM, at the address already set there.
; HOW: Bytes go in turn to the low and the high half of a word; $0270 changes between 0 and 1.
; WAITS: no; the screen must be off.
; Entry: nothing in registers; the working places set. Exit: 0, the count that ran out.
    %at($C2255E, $C2253B)
ActorUnpackVramBytes:
    sep #$10
    phb
    ldx.b #$00
    phx
    plb
    stz.b picture_scratch_5
    clc
    lda.b picture_scratch_1
    adc.w #$0007
    lsr a
    lsr a
    lsr a
    sta.b picture_scratch_1
.L1:
    lda.b [actor_source]
    xba
    sta.b picture_scratch_4
    inc.b actor_source
    ldx.b #$08
.L2:
    asl.b picture_scratch_4
    bcc .L3
    lda.b [actor_source]
    inc.b actor_source
    bra .L4
.L3:
    lda.b picture_scratch_3
.L4:
    ldy.b picture_scratch_2
    sty.b picture_scratch_3
    sta.b picture_scratch_2
    lda.b picture_scratch_5
    eor.w #$0001
    sta.b picture_scratch_5
    beq .L5
    ldy.b picture_scratch_2
    sty.w VMDATAL
    bra .L6
.L5:
    ldy.b picture_scratch_2
    sty.w VMDATAH
.L6:
    dex
    bne .L2
    dec.b picture_scratch_1
    bne .L1
    plb
    rep #$10
    rts

; @routine C2:25AD ActorUnpackTurnPicture
; WHAT IT DOES: Unpacks a mode 7 picture into the high bytes of video RAM.
; HOW: The same entries as ActorUnpackToRam; the address to write to is one of video RAM.
; WAITS: no; the screen must be off.
; Entry: picture, its number. Exit: 0, the count that ran out.
    %at($C225AD, $C2258A)
ActorUnpackTurnPicture:
    asl a
    asl a
    asl a
    tax
    lda.l packed_picture_to,x
    sta.l VMADDL
    lda.l packed_picture_from,x
    sta.b actor_source
    lda.l packed_picture_size,x
    sta.b picture_scratch_1
    stz.b picture_scratch_2
    stz.b picture_scratch_3
    sep #$20
    lda.l packed_picture_bank,x
    sta.b actor_source+2
    rep #$20
    jsr.w ActorUnpackTurnBytes
    rts

; @routine C2:25D7 ActorUnpackTurnBytes
; WHAT IT DOES: Unpacks to the high bytes of video RAM, where mode 7 has its dots.
; HOW: Every byte goes to the high half of the data port.
; WAITS: no; the screen must be off.
; Entry: nothing in registers; the working places set. Exit: 0, the count that ran out.
    %at($C225D7, $C225B4)
ActorUnpackTurnBytes:
    sep #$10
    phb
    ldx.b #$00
    phx
    plb
    clc
    lda.b picture_scratch_1
    adc.w #$0007
    lsr a
    lsr a
    lsr a
    sta.b picture_scratch_1
.L1:
    lda.b [actor_source]
    xba
    sta.b picture_scratch_4
    inc.b actor_source
    ldx.b #$08
.L2:
    asl.b picture_scratch_4
    bcc .L3
    lda.b [actor_source]
    inc.b actor_source
    bra .L4
.L3:
    lda.b picture_scratch_3
.L4:
    ldy.b picture_scratch_2
    sty.b picture_scratch_3
    sta.b picture_scratch_2
    ldy.b picture_scratch_2
    sty.w VMDATAH
    dex
    bne .L2
    dec.b picture_scratch_1
    bne .L1
    plb
    rep #$10
    rts

; @routine C2:2614 ActorUnpackTwiceToVram
; WHAT IT DOES: Unpacks a picture that is packed twice into video RAM.
; HOW: The general unpacker writes to 7F:6000; from there the plane unpacker goes to video RAM.
; WAITS: no; the screen must be off.
; Entry: picture, its number. Exit: 0, the count that ran out.
    %at($C22614, $C225F1)
ActorUnpackTwiceToVram:
    asl a
    asl a
    asl a
    tax
    lda.l packed_picture_bank,x
    sta.b actor_scratch_1
    sta.b actor_scratch_5
    lda.l packed_picture_from,x
    sta.b actor_scratch_2
    lda.l packed_picture_to,x
    sta.b actor_scratch_3
    lda.l packed_picture_size,x
    sta.b actor_scratch_4
    ldy.w #$6000
    ldx.b actor_scratch_2
    lda.w #$007F
    sta.b actor_scratch_5+1
    lda.b actor_scratch_5
    jsl SpriteDoorBlockCopy
    sep #$20
    lda.b #$7F
    sta.b actor_source+2
    rep #$20
    lda.w #$6000
    sta.b actor_source
    lda.b actor_scratch_3
    sta.l VMADDL
    lda.b actor_scratch_4
    sta.b picture_scratch_1
    stz.b picture_scratch_2
    stz.b picture_scratch_3
    jmp.w ActorUnpackVramBytes

; @routine C2:2660 ActorUnpackTwiceTurnPicture
; WHAT IT DOES: Unpacks a mode 7 picture that is packed twice into the high bytes of video RAM.
; HOW: As ActorUnpackTwiceToVram, with every byte to the high half of the data port.
; WAITS: no; the screen must be off.
; Entry: picture, its number. Exit: 0, the count that ran out.
    %at($C22660, $C2263D)
ActorUnpackTwiceTurnPicture:
    asl a
    asl a
    asl a
    tax
    lda.l packed_picture_bank,x
    sta.b actor_scratch_1
    sta.b actor_scratch_5
    lda.l packed_picture_from,x
    sta.b actor_scratch_2
    lda.l packed_picture_to,x
    sta.b actor_scratch_3
    lda.l packed_picture_size,x
    sta.b actor_scratch_4
    ldy.w #$6000
    ldx.b actor_scratch_2
    lda.w #$007F
    sta.b actor_scratch_5+1
    lda.b actor_scratch_5
    jsl SpriteDoorBlockCopy
    sep #$20
    lda.b #$7F
    sta.b actor_source+2
    rep #$20
    lda.w #$6000
    sta.b actor_source
    lda.b actor_scratch_3
    sta.l VMADDL
    lda.b actor_scratch_4
    sta.b picture_scratch_1
    stz.b picture_scratch_2
    stz.b picture_scratch_3
    jmp.w ActorUnpackTurnBytes
