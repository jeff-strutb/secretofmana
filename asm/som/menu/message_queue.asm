; The queue of one-line messages shown over the field: twelve places of 30 bytes
; at $7E:FE00, and the small writers that fill them.
; Of a place, byte 0 is how long the line stays (0: empty), text starts at byte
; 1; an ailment's line keeps the actor's record at 16 and its status word at 18.

; @routine C0:57C9 TextQueueShowNext
; WHAT IT DOES: Shows the next message of the queue when the last one has had
; its time, and takes the message window away when the queue is empty.
; HOW: Leaves at once while the text program is busy or the wait counter runs.
; Then the place to be read next is looked at. A message waiting while no
; window is open first opens one. Else the line is copied behind the queue, to
; $7E:FF69, from where the text program reads it. A line about an ailment (top
; bit of its time) that is not the first since the window opened is dropped,
; by an end mark at its start, if the actor no longer has the ailment. The more
; messages wait, the shorter the time of each.
; WAITS: no.
; Entry: a register that is handed on. Exit: the place's offset or the text's
; address, low byte.
    %at($C057C9, $C05970)
TextQueueShowNext:
    sep #$20
    lda.b #$01
    sta.w text_caller
    jsl TextDoorMessageFrame
    phd
    phb
    php
    rep #$30
    lda.w #$0300
    tcd
    sep #$20
    lda.b #$7E
    pha
    plb
    jsr.w StatusRandom
    lda.b rules_flags
    bmi .L2
    lda.w text_status
    bit.b #$01
    beq .L1
    jmp.w .L5
.L1:
    lda.b message_wait
    beq .L3
    dec.b message_wait
.L2:
    plp
    plb
    pld
    rtl
.L3:
    lda.b message_first
    sta.l WRMPYA
    lda.b #$1E
    sta.l WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.l RDMPYL
    tay
    sep #$20
    lda.w message_queue,y
    bne .L4
    jmp.w .L10
.L4:
    lda.w text_send_wanted
    bit.b #$20
    bne .L6
    jsr.w TextQueueOpenWindow
.L5:
    plp
    plb
    pld
    rtl
.L6:
    inc.b message_first
    lda.b message_first
    cmp.b #$0C
    bne .L7
    stz.b message_first
.L7:
    lda.w message_queue,y
    bpl .L8
if !JP == 0
    lda.b #$60
else
    lda.b #$40
endif
    sta.w message_queue,y
    lda.b message_shown
    beq .L8
    rep #$20
    lda.w message_queue+16,y
    tax
    lda.w message_queue+18,y
    bit.w actor_condition_now,x
    sep #$20
    bne .L8
    lda.b #$00
    sta.w message_queue+1,y
.L8:
    inc.b message_shown
    sep #$20
    lda.b #$7E
    sta.w text_bank
    ldx.w #$FF69
    stx.w text_pointer
    phy
    lda.b #$1E
    sta.b rules_scratch
.L9:
    lda.w message_queue+1,y
    sta.w at_pointer,x
    iny
    inx
    dec.b rules_scratch
    bne .L9
    ply
    dec.b message_count
    lda.b message_count
    asl a
    asl a
    asl a
    eor.b #$FF
    sta.l WRMPYA
    lda.w message_queue,y
    sta.l WRMPYB
    nop
    nop
    nop
    nop
    lda.l RDMPYH
    sta.b message_wait
    lda.b #$00
    sta.w message_queue,y
    plp
    plb
    pld
    rtl
.L10:
    lda.w text_send_wanted
    bit.b #$20
    beq .L11
    jsr.w TextQueueCloseWindow
.L11:
    plp
    plb
    pld
    rtl

; @routine C0:5A7F TextQueueStayShort
; WHAT IT DOES: Gives the message just begun half the usual time.
; HOW: Writes the byte before the text.
; WAITS: no.
; Entry: where the text starts. Exit: the same.
    %at($C05A7F, $C05C26)
TextQueueStayShort:
    dey
    lda.b #$30
    sta.w message_queue,y
    iny
    rts

; @routine C0:5BEA TextQueueOpenWindow
; WHAT IT DOES: Has the text program open the message window.
; HOW: Points it at a small script in ROM and starts the count of lines shown
; in this window.
; WAITS: no.
; Entry: nothing. Exit: the script's address, low byte.
    %at($C05BEA, $C05D9E)
TextQueueOpenWindow:
    ldy.w #ver($637D,$63FA)
    sty.w text_pointer
    lda.b #$C0
    sta.w text_bank
    stz.b message_shown
    rts

; @routine C0:5BF8 TextQueueCloseWindow
; WHAT IT DOES: Has the text program close the message window.
; HOW: Points it at a small script in ROM and sets the number of waiting
; messages to none.
; WAITS: no.
; Entry: nothing. Exit: the script's address, low byte.
    %at($C05BF8, $C05DAC)
TextQueueCloseWindow:
    ldy.w #ver($637F,$63FC)
    sty.w text_pointer
    lda.b #$C0
    sta.w text_bank
    stz.b message_count
    rts

; @routine C0:5C06 TextPutActorName
; WHAT IT DOES: Puts an actor's name into a message.
; HOW: As a code and a number, which the text program turns into the name: $54
; and the number, or $57 and the number less $80 for those marked by the top
; bit of $E1FB.
; WAITS: no.
; Entry: the record's offset and where to write. Exit: where the text goes on.
    %at($C05C06, $C05DBA)
TextPutActorName:
    lda.w actor_marks,x
    bmi .L1
    lda.b #$54
    sta.w message_queue,y
    iny
    lda.w actor_name,x
    sta.w message_queue,y
    iny
    rts
.L1:
    lda.b #$57
    sta.w message_queue,y
    iny
    lda.w actor_name,x
    sec
    sbc.b #$80
    sta.w message_queue,y
    iny
    rts

; @routine C0:5C2A TextPutFixed
; WHAT IT DOES: Copies a piece of fixed text from ROM into a message.
; HOW: Byte by byte up to a zero, which is not copied.
; WAITS: no.
; Entry: the text's address in bank C0 and where to write. Exit: the zero's
; address, low byte, and where the text goes on.
    %at($C05C2A, $C05DDE)
TextPutFixed:
    lda.l rules_data_bank,x
    beq .L1
    sta.w message_queue,y
    iny
    inx
    bra TextPutFixed
.L1:
    rts

; @routine C0:5C38 TextPutTwoDigits
; WHAT IT DOES: Writes a number of up to two digits into a message.
; HOW: Counts tens and ones by subtracting; a leading zero is left out. The
; Japanese text has a page byte before each digit.
; WAITS: no.
; Entry: the number and where to write. Exit: where the text goes on.
    %at($C05C38, $C05DEC)
TextPutTwoDigits:
    sta.b rules_new_conditions
    stz.b rules_scratch
    stz.b rules_scratch_second
.L1:
    sec
    sbc.b #$0A
    bmi .L2
    inc.b rules_scratch
    bra .L1
.L2:
    clc
    adc.b #$0A
.L3:
    dec a
    bmi .L4
    inc.b rules_scratch_second
    bra .L3
.L4:
    lda.b rules_scratch
    clc
if !JP == 0
    adc.b #$B5
    cmp.b #$B5
else
    adc.b #$80
    cmp.b #$80
endif
if !JP == 0
    beq .L5
else
    beq .J1
endif
    sta.b rules_scratch
if !JP
    lda.b #$60
    sta.w message_queue,y
    iny
endif
    lda.b rules_scratch
if !JP
    sta.w message_queue,y
    iny
.J1:
    lda.b #$60
endif
    sta.w message_queue,y
    iny
.L5:
    lda.b rules_scratch_second
    clc
if !JP == 0
    adc.b #$B5
else
    adc.b #$80
endif
    sta.w message_queue,y
    iny
    rts

; @routine C0:5C6C TextPutNumber
; WHAT IT DOES: Writes a number of up to five digits into a message.
; HOW: Takes away 10000, 1000, 100, 10 and 1, from a table in ROM, as often as
; the result stays positive, and counts in digit codes; then writes them from
; the first that is not zero on, the last one always. The Japanese text has a
; page byte before each digit. Made for numbers below 32768.
; WAITS: no.
; Entry: where to write; the number at $03D0. Exit: only the high byte of the
; word means anything, that of what was left over; where the text goes on.
    %at($C05C6C, $C05E2C)
TextPutNumber:
    phx
    phy
    lda.b #$C0
    sta.b rules_table_bank
    ldy.w #ver($5CC5,$5E8B)
    rep #$20
    stz.b rules_seed
    ldx.w #$0000
    lda.w #$0005
    sta.b rules_count_or_limit
.L1:
    lda.b [rules_seed],y
    sta.b rules_new_conditions
    lda.w #ver($00B5,$0080)
    sta.b rules_scratch,x
    lda.b rules_sum
.L2:
    sec
    sbc.b rules_new_conditions
    bmi .L3
    inc.b rules_scratch,x
    bra .L2
.L3:
    clc
    adc.b rules_new_conditions
    sta.b rules_sum
    iny
    iny
    inx
    dec.b rules_count_or_limit
    bne .L1
    sep #$20
    lda.b #$04
    sta.b rules_count
    ldx.w #$0000
.L4:
    lda.b rules_scratch,x
if !JP == 0
    cmp.b #$B5
else
    cmp.b #$80
endif
    bne .L5
    inx
    dec.b rules_count
    bne .L4
.L5:
    inc.b rules_count
    ply
if !JP
.J1:
    lda.b #$60
    sta.w message_queue,y
    iny
endif
.L6:
    lda.b rules_scratch,x
    sta.w message_queue,y
    iny
    inx
    dec.b rules_count
if !JP == 0
    bne .L6
else
    bne .J1
endif
    plx
    rts

; @routine C0:5CCF TextQueueAddLast
; WHAT IT DOES: Begins a message at the end of the queue.
; HOW: Clears the next free place, gives it the usual time and counts it. With
; twelve messages already waiting the original loads the last place's offset
; but then goes on as always, so the oldest message is written over.
; WAITS: no.
; Entry: nothing. Exit: only the high byte of the word means anything; where
; the text starts.
    %at($C05CCF, $C05E95)
TextQueueAddLast:
    lda.b message_count
    cmp.b #$0C
    bne .L1
    ldy.w #$0186
.L1:
    lda.b message_last
    sta.l WRMPYA
    lda.b #$1E
    sta.l WRMPYB
    rep #$20
    nop
    nop
    nop
    lda.l RDMPYL
    tay
    jsr.w TextQueueClearPlace
    sep #$20
if !JP == 0
    lda.b #$60
else
    lda.b #$40
endif
    sta.w message_queue,y
    iny
    inc.b message_count
    inc.b message_last
    lda.b message_last
    cmp.b #$0C
    bne .L2
    lda.b #$00
    sta.b message_last
.L2:
    rts

; @routine C0:5D08 TextQueueAddFirst
; WHAT IT DOES: Begins a message that is shown before all those waiting.
; HOW: Takes the place before the one to be read next, clears it, gives it the
; usual time and counts it.
; WAITS: no.
; Entry: nothing. Exit: only the high byte of the word means anything; where
; the text starts.
    %at($C05D08, $C05ECE)
TextQueueAddFirst:
    lda.b message_first
    dec a
    bpl .L1
    lda.b #$0B
.L1:
    sta.b message_first
    sta.l WRMPYA
    lda.b #$1E
    sta.l WRMPYB
    rep #$20
    nop
    nop
    nop
    lda.l RDMPYL
    tay
    jsr.w TextQueueClearPlace
    sep #$20
if !JP == 0
    lda.b #$60
else
    lda.b #$40
endif
    sta.w message_queue,y
    iny
    inc.b message_count
    rts

; @routine C0:5D33 TextQueueClearPlace
; WHAT IT DOES: Fills one place of the queue with zeros.
; HOW: 15 words.
; WAITS: no.
; Entry: the place's offset. Exit: 0.
    %at($C05D33, $C05EF9)
TextQueueClearPlace:
    phx
    phy
    ldx.w #$000F
    lda.w #$0000
.L1:
    sta.w message_queue,y
    iny
    iny
    dex
    bne .L1
    ply
    plx
    rts

; @routine C0:5D46 TextQueueReset
; WHAT IT DOES: Empties the message queue and settles the three characters'
; records, as after a fight or on a change of place.
; HOW: Zeros 512 bytes from $7E:FE00. For each character, last first: forgets
; damage and healing still to come, clears status bits 0, 1, 4 and 11, and has
; the sprite set up anew if the character is not in play or has one of the
; ailments in $4160. Then the queue's counters and the text program are reset.
; WAITS: no.
; Entry: nothing. Exit: a register the last call left, or 0.
    %at($C05D46, $C05F0C)
TextQueueReset:
    phd
    phb
    php
    rep #$30
    lda.w #$0300
    tcd
    sep #$20
    lda.b #$7E
    pha
    plb
    rep #$20
    ldx.w #$FE00
    lda.w #$0000
    ldy.w #$0100
.L1:
    sta.w at_pointer,x
    inx
    inx
    dey
    bne .L1
    lda.w #$0400
    sta.b rules_seed
.L2:
    ldx.b rules_seed
    rep #$20
    stz.w actor_damage,x
    stz.w actor_healing,x
    stz.w actor_magic_loss,x
    lda.w actor_condition_now,x
    and.w #$F7EC
    sta.w actor_condition_now,x
    sep #$20
    stz.w menu_actor_hit_by,x
    lda.w object_player,x
    beq .L3
    rep #$20
    lda.w actor_condition_now,x
    bit.w #$4160
    sep #$20
    bne .L3
    bra .L4
.L3:
    lda.b #$01
    jsl ActorDoorScriptInterrupt
.L4:
    dec.b rules_seed+1
    dec.b rules_seed+1
    bpl .L2
    lda.b #$00
    sta.b message_wait
    sta.b message_count
    sta.b message_first
    sta.b message_last
    sta.b message_shown
    jsl TextDoorClearAll
    plp
    plb
    pld
    rtl
