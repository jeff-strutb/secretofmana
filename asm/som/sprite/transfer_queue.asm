; Spell effects: the list of transfers to the picture hardware, and the vertical blank that
; sends them.
; 
; Whoever wants something sent takes a record of 16 bytes, fills it in and puts it on the
; list. While a spell effect runs, the effect's own vertical blank handler works the list off.
; 
; +0 DMA mode   +1 register   +2 source, 24 bits   +5 length   +9 step of video memory
; +10 destination, up to 24 bits   +13 counter to count down, 1 to 32, or 0
; +15 kind, plus 8 to give the source's memory back, plus $80 once it is on the list

; @routine C1:280F EffectQueueOpen
; WHAT IT DOES: Takes the memory for the list of transfers and empties it.
; HOW: $200 bytes for 32 records, $60 bytes for the list of their addresses with the 32
; counters behind it, both cleared, and $C0 bytes more.
; WAITS: no.
; Entry: A, of which nothing is used. Exit: nothing.
    %at($C1280F, $C1280F)
EffectQueueOpen:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    ldx.w #$0200
    lda.b #$00
    jsr.w EffectMemoryTakeFilled
    stx.w transfer_records
    lda.b #$00
    ldx.w #$0060
    jsr.w EffectMemoryTakeFilled
    stx.w transfer_list
    rep #$20
    clc
    txa
    adc.w #$0040
    tax
    stx.w transfer_counters
    ldx.w #$00C0
    jsr.w EffectMemoryTake
    stx.w transfer_spare_memory
    stz.w transfer_count
    plb
    plp
    pld
    rts

; @routine C1:284B EffectQueueClose
; WHAT IT DOES: Gives the list's memory back; nothing calls it.
; HOW: The three blocks one after the other.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1284B, $C1284B)
EffectQueueClose:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    ldx.w transfer_records
    jsr.w EffectMemoryGive
    ldx.w transfer_list
    jsr.w EffectMemoryGive
    ldx.w transfer_spare_memory
    jsr.w EffectMemoryGive
    plb
    plp
    pld
    rts

; @routine C1:286C EffectQueueTakeCounter
; WHAT IT DOES: Was to take a free counter of the 32; nothing calls it.
; HOW: Looks for one that is 0 and counts it up. Original bug: the search never moves on, so
; it reads the first counter up to 32 times.
; WAITS: no.
; Entry: nothing. Exit: nothing that anybody reads.
    %at($C1286C, $C1286C)
EffectQueueTakeCounter:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    ldx.w transfer_counters
    ldy.w #$0020
.L1:
    lda.w record_head,x
    beq .L2
    dey
    bne .L1
.L2:
    tya
    beq .L3
    inc.w record_head,x
.L3:
    sec
    sbc.b #$20
    eor.b #$FF
    inc a
    inc a
    plb
    plp
    pld
    rts

; @routine C1:2896 EffectQueueTakeRecord
; WHAT IT DOES: Takes a free transfer record of the kind asked for and fills in what the kind
; decides: mode, register and step of video memory.
; HOW: A record is free while its kind is 0. If a counter is named, one more transfer is
; noted in it. The kinds: 1 video memory, 2 colours, 3 work RAM, 4 sprites, 5 a transfer on
; every line.
; WAITS: with all 32 taken, until the vertical blank has sent some.
; Entry: the kind in the low byte, the number of a counter or 0 in the high one. Exit: the
; record.
    %at($C12896, $C12896)
EffectQueueTakeRecord:
    phd
    php
    rep #$30
    pha
    tsc
    tcd
    pla
    phx
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    pha
    sep #$20
.L1:
    ldx.w transfer_records
    ldy.w #$0020
.L2:
    lda.w record_head+15,x
    beq .L3
    clc
    rep #$20
    txa
    adc.w #$0010
    tax
    sep #$20
    dey
    bne .L2
    jsr.w EffectQueueFlush
    jsr.w EffectWaitBlank
    bra .L1
.L3:
    rep #$20
    pla
    sep #$20
    sta.w record_head+15,x
    xba
    sta.w record_head+13,x
    phx
    cmp.b #$00
    beq .L5
    cmp.b #$20
    beq .L4
    bcs .L5
.L4:
    dec a
    rep #$20
    and.w #$00FF
    clc
    adc.w transfer_counters
    tax
    sep #$20
    inc.w record_head,x
.L5:
    plx
    lda.b #$00
    xba
    lda.w record_head+15,x
    and.b #$07
    dec a
    txy
    tax
    lda.l transfer_modes,x
    sta.w record_head,y
    lda.l transfer_steps,x
    sta.w record_head+9,y
    lda.l transfer_registers,x
    sta.w record_head+1,y
    tyx
    lda.w record_head+15,x
    cmp.b #$05
    bne .L6
.L6:
    plb
    pla
    pla
    plp
    pld
    rts

; @routine C1:2923 EffectQueueDropRecord
; WHAT IT DOES: Frees a transfer record.
; HOW: Counts the counter it names down; from 1 or 2 it goes to 0 at once. A record for every
; line also takes its bit out of the channels in use and forgets the channel.
; WAITS: no.
; Entry: the record, or 0 for none. Exit: nothing.
    %at($C12923, $C12923)
EffectQueueDropRecord:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    cpx.w #$0000
    beq .L6
    lda.w record_head+13,x
    beq .L4
    cmp.b #$20
    beq .L1
    bcs .L4
.L1:
    dec a
    rep #$20
    and.w #$00FF
    clc
    adc.w transfer_counters
    tay
    sep #$20
    lda.w record_head,y
    dec a
    cmp.b #$01
    beq .L2
    bcs .L3
.L2:
    lda.b #$00
.L3:
    sta.w record_head,y
.L4:
    lda.w record_head+15,x
    cmp.b #$05
    bne .L5
    lda.w record_head+9,x
    eor.b #$FF
    and.w line_channels
    sta.w line_channels
    lda.w record_head+9,x
    phx
    rep #$20
    and.w #$00FF
    tax
    jsr.w EffectHighestBit
    and.w #$0007
    tax
    sep #$20
    stz.w line_channel_state,x
    plx
    lda.w record_head+9,x
    cmp.b #$80
    bne .L5
    stz.w line_main_record
    stz.w line_main_record+1
.L5:
    stz.w record_head+15,x
.L6:
    plb
    plp
    pld
    rts

; @routine C1:2997 EffectQueueAdd
; WHAT IT DOES: Puts a filled in transfer record on the list for the next vertical blank.
; HOW: Marks its kind with $80 and writes its address behind the last one. A record for every
; line is set up on its own channel at once: mode, register, table and bank are copied to the
; channel and its bit joins the channels in use. Original bug: the channel's registers are
; reached from channel 7 up instead of from channel 0, so only bit 0 finds a channel.
; WAITS: no.
; Entry: the record, or 0 for none. Exit: only A's high byte: that of the record, or of the
; table's address for a record for every line.
    %at($C12997, $C12997)
EffectQueueAdd:
    phd
    php
    rep #$20
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    cpx.w #$0000
    bne .L1
    jmp.w .L3
.L1:
    stx.b fp+1
    lda.w record_head+15,x
    cmp.b #$05
    beq .L2
    ora.b #$80
    sta.w record_head+15,x
    rep #$20
    lda.w transfer_count
    asl a
    clc
    adc.w transfer_list
    tax
    lda.b fp+1
    sta.w record_head,x
    sep #$20
    inc.w transfer_count
    bra .L3
.L2:
    lda.w record_head+9,x
    rep #$20
    and.w #$00FF
    tax
    jsr.w EffectHighestBit
    asl a
    asl a
    asl a
    asl a
    tax
    ldy.b fp+1
    lda.w record_head,y
    sta.l DMAP7,x
    lda.w record_head+1,y
    sta.l BBAD7,x
    lda.w record_head+4,y
    sta.l A1B7,x
    rep #$20
    lda.w record_head+2,y
    sta.l A1T7L,x
    sep #$20
    lda.w record_head+9,y
    ora.w line_channels
    sta.w line_channels
    lda.w record_head+9,y
    cmp.b #$80
    bne .L3
    sty.w line_main_record
.L3:
    plb
    pla
    pla
    plp
    pld
    rts

; @routine C1:2A1E EffectQueueFlush
; WHAT IT DOES: Gets the transfers that are on the list ready to be sent, or sends them at
; once if that is allowed.
; HOW: With the flag for sending at once clear it only tells how many there are. Interrupts
; are held off meanwhile. At the end the count of vertical blanks goes up and down again.
; WAITS: no.
; Entry: nothing. Exit: the last record dealt with, or the first of all.
    %at($C12A1E, $C12A1E)
EffectQueueFlush:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    php
    sei
    ldx.w transfer_records
    beq .L2
    lda.w transfer_count
    beq .L2
    lda.w transfer_at_once
    bne .L1
    jsr.w EffectQueueReady
    bra .L2
.L1:
    jsr.w EffectQueueSendNow
.L2:
    inc.w effect_blanks
    plp
    dec.w effect_blanks
    plb
    plp
    pld
    rts

; @routine C1:2A4D EffectQueueReady
; WHAT IT DOES: Lets the vertical blank send every transfer on the list.
; HOW: Copies their number.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C12A4D, $C12A4D)
EffectQueueReady:
    phd
    php
    rep #$20
    sep #$20
    lda.w transfer_count
    sta.w transfer_ready
    plp
    pld
    rts

; @routine C1:2A5C EffectQueueSendNow
; WHAT IT DOES: Sends every transfer on the list and frees their records.
; HOW: Sets the number to send, sends, clears up.
; WAITS: no.
; Entry: X, handed back if there is nothing to do. Exit: the last record dealt with.
    %at($C12A5C, $C12A5C)
EffectQueueSendNow:
    phd
    php
    rep #$20
    tsc
    sec
    sbc.w #$0006
    tcd
    tcs
    sep #$20
    lda.w transfer_count
    sta.w transfer_ready
    jsr.w EffectQueueSend
    jsr.w EffectQueueClear
    rep #$20
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts

; @routine C1:2A80 EffectQueueSend
; WHAT IT DOES: Sends the transfers that are ready, as many as the vertical blank has room
; for, and leaves in their count how many were sent.
; HOW: After each one it looks whether the line is still below the picture, the blank still
; runs and the channel has sent everything. If not, that one does not count as sent and comes
; again next time. After the last one, with the blank over and sending at once not allowed,
; the last one is taken off the count too.
; WAITS: no.
; Entry: X, handed back if there is nothing to send. Exit: the last record sent.
    %at($C12A80, $C12A80)
EffectQueueSend:
    phd
    php
    rep #$20
    phb
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w transfer_ready
    bne .L1
    jmp.w .L9
.L1:
    phd
    lda.w #$4300
    tcd
    lda.w transfer_ready
    ldy.w transfer_list
.L2:
    pha
    phy
    ldx.w record_head,y
    phx
    sep #$20
    lda.b #$00
    sta.l MDMAEN
    lda.w record_head,x
    sta.b DMAP7
    rep #$20
    lda.w record_head+1,x
    sta.b BBAD7
    lda.w record_head+3,x
    sta.b A1T7H
    lda.w record_head+5,x
    sta.b DAS7L
    plx
    lda.w #$2100
    tcd
    sep #$20
    lda.w record_head+9,x
    sta.b VMAIN
    lda.w record_head+15,x
    and.b #$07
    dec a
    beq .L5
    dec a
    beq .L4
    dec a
    beq .L3
    rep #$20
    lda.w record_head+10,x
    sta.b OAMADDL
    sep #$20
    bra .L6
.L3:
    lda.w record_head+10,x
    sta.b WMADDL
    lda.w record_head+11,x
    sta.b WMADDM
    lda.w record_head+12,x
    sta.b WMADDH
    bra .L6
.L4:
    lda.w record_head+10,x
    sta.b CGADD
    bra .L6
.L5:
    rep #$20
    lda.w record_head+10,x
    sta.b VMADDL
    sep #$20
.L6:
    lda.b #$80
    sta.l MDMAEN
    nop
    nop
    nop
    nop
    rep #$20
    ply
    iny
    iny
    lda.w #$4300
    tcd
    sep #$20
    lda.l SLHV
    lda.l OPVCT
    xba
    lda.l OPVCT
    rep #$20
    cmp.w #$E000
    bcc .L8
    lda.l HVBJOY
    bit.w #$0080
    beq .L8
    lda.b DAS7L
    bne .L8
    pla
    dec a
    beq .L7
    jmp.w .L2
.L7:
    pld
    sep #$20
    lda.l HVBJOY
    bit.b #$80
    bne .L9
    lda.w transfer_at_once
    bne .L9
    dec.w transfer_ready
    lda.b #$00
    sta.l MDMAEN
    bra .L9
.L8:
    stz.b DAS7L
    pla
    sec
    sbc.w transfer_ready
    eor.w #$FFFF
    inc a
    sta.w transfer_ready
    pld
.L9:
    rep #$20
    plb
    sep #$20
    pla
    pla
    pla
    plp
    pld
    rts

; @routine C1:2B80 EffectQueueClear
; WHAT IT DOES: Takes the transfers that were sent off the list and frees their records.
; HOW: Gives back the source's memory where the record asks for it. What was not sent moves up
; to the front of the list.
; WAITS: no.
; Entry: X, handed back if nothing was sent. Exit: X as the move of the list leaves it.
    %at($C12B80, $C12B80)
EffectQueueClear:
    phd
    php
    rep #$20
    phb
    phx
    tsc
    tcd
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w transfer_ready
    beq .L3
    sta.b fp+1
    ldy.w transfer_list
.L1:
    phy
    ldx.w record_head,y
    lda.w record_head+15,x
    and.w #$0008
    beq .L2
    ldy.w record_head+2,x
    tyx
    jsr.w EffectMemoryGive
    ply
    phy
    ldx.w record_head,y
.L2:
    jsr.w EffectQueueDropRecord
    ply
    iny
    iny
    dec.b fp+1
    bne .L1
    lda.w transfer_ready
    asl a
    rep #$20
    and.w #$00FF
    clc
    adc.w transfer_list
    tax
    lda.w transfer_count
    sec
    sbc.w transfer_ready
    sta.w transfer_count
    asl a
    ldy.w transfer_list
    jsr.w EffectMemoryCopy
    stz.w transfer_ready
.L3:
    plb
    sep #$20
    pla
    pla
    pla
    plp
    pld
    rts

; @routine C1:2EEC EffectBlankTake
; WHAT IT DOES: Puts the effects' own handler in place of the game's at the vertical blank.
; HOW: Keeps the four bytes at $0100, where the interrupt goes, and writes a far jump to
; C1:2F5E there. The line of the timer is set to $C0. Counts how often it was done.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C12EEC, $C12EEC)
EffectBlankTake:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    lda.w #$00C0
    sta.l VTIMEL
    lda.l bank0(vertical_blank_jump)
    sta.w game_blank_jump
    lda.l bank0(vertical_blank_jump)+2
    sta.w game_blank_jump+2
    sep #$20
    lda.b #$5C
    sta.l bank0(vertical_blank_jump)
    lda.b #$5E
    sta.l bank0(vertical_blank_jump)+1
    lda.b #$2F
    sta.l bank0(vertical_blank_jump)+2
    lda.b #$C1
    sta.l bank0(vertical_blank_jump)+3
    inc.w effect_blank_taken
    lda.l RDNMI
    plb
    plp
    pld
    rts

; @routine C1:2F33 EffectBlankGive
; WHAT IT DOES: Puts the game's own handler back at the vertical blank.
; HOW: Only when the count of takings has come down to 0; writes the four bytes at $0100 back.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C12F33, $C12F33)
EffectBlankGive:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    lda.w effect_blank_taken
    beq .L1
    dec.w effect_blank_taken
    bne .L2
.L1:
    rep #$20
    lda.w game_blank_jump
    sta.l bank0(vertical_blank_jump)
    lda.w game_blank_jump+2
    sta.l bank0(vertical_blank_jump)+2
    sep #$20
.L2:
    plb
    plp
    pld
    rts

; @routine C1:2F5E EffectBlankHandler
; WHAT IT DOES: The vertical blank while a spell effect runs: sets the layers and the mode,
; sends the waiting transfers and register values, and puts the sprites and the colours on the
; list for next time.
; HOW: If the effect has not yet seen the last blank, only the count of blanks goes up. Else
; the screen is dark while it sends, and the count goes up as 16 bits: the byte behind it is
; written too, as it was. The interrupt comes here through the jump at $0100; the
; registers it saves do not show in the C.
; WAITS: no.
; Entry: nothing. Exit: nothing; ends the interrupt.
    %at($C12F5E, $C12F5E)
EffectBlankHandler:
    phd
    php
    rep #$30
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    pha
    phx
    phy
    sep #$20
    lda.l bank0(actor_x)+1
    sta.l TM
    lda.l bank0(actor_y)
    sta.l TS
    lda.l bank0(effect_caster)+1
    sta.l BGMODE
    lda.w effect_blank_taken
    beq .L2
    lda.w effect_blanks
    bne .L1
    lda.l RDNMI
    lda.b #$00
    sta.l bank0(blank_wanted)
    lda.b #$80
    sta.l INIDISP
    jsr.w EffectQueueFlush
    jsr.w EffectQueueSend
    jsr.w EffectRegistersSend
    lda.b #$0F
    sta.l INIDISP
    jsr.w EffectQueueClear
    jsr.w EffectRegistersNote
    jsr.w EffectSpriteQueueTable
    lda.b #$02
    jsr.w EffectQueueTakeRecord
    stz.w record_head+4,x
    stz.w record_head+10,x
    rep #$20
    lda.w #$0600
    sta.w record_head+2,x
    lda.w #$0018
    sta.w record_head+5,x
    jsr.w EffectQueueAdd
.L1:
    inc.w effect_blanks
.L2:
    rep #$20
    ply
    plx
    pla
    plb
    plp
    pld
    rti

; @routine C1:2FE4 EffectWaitBlank
; WHAT IT DOES: Waits for the next vertical blank.
; HOW: The handler counts blanks up; this takes one off. A second count tells that somebody
; waits. The timer's flag is read each time round and nothing is done with it.
; WAITS: until the vertical blank handler has counted one.
; Entry: nothing. Exit: the count as it was found; only its high byte is ever handed on.
    %at($C12FE4, $C12FE4)
EffectWaitBlank:
    phd
    php
    rep #$20
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    rep #$20
    inc.w effect_blank_waiting
.L1:
    lda.l TIMEUP
    lda.w effect_blanks
    beq .L1
    dec.w effect_blanks
    dec.w effect_blank_waiting
    plb
    plp
    pld
    rts

; @routine C1:3007 EffectUnpackPictures
; WHAT IT DOES: Has the pictures of a spell effect unpacked into work RAM.
; HOW: Calls the unpacker at C1:8009 with the data bank at $D4, where the packed pictures lie,
; and the place in work RAM $2000 lower, as the unpacker counts it.
; WAITS: no.
; Entry: A and Y for the unpacker, the place in work RAM. Exit: nothing.
    %at($C13007, $C13007)
EffectUnpackPictures:
    phd
    php
    rep #$30
    sep #$20
    phb
    pha
    lda.b #$D4
    pha
    plb
    pla
    rep #$20
    pha
    lda.w #$0000
    tcd
    sec
    txa
    sbc.w #$2000
    tax
    pla
    sep #$20
    jsl low(EffectDoorUnpackTiles)
    plb
    plp
    pld
    rts

; @routine C1:302E EffectSendPictures
; WHAT IT DOES: Puts a row of tile blocks on the list of transfers, from work RAM to video
; memory.
; HOW: Three bytes a block from the tables at DC:F800: the tile it goes to, counted from
; $7000; the tile it comes from, or $FF to fill with zeros; and how many tiles. Bit 7 of the
; last takes the source from register $2139 instead: video memory is saved to work RAM.
; WAITS: with every transfer record taken, until the vertical blank has sent some.
; Entry: how many blocks, the pictures in work RAM, the table's address. Exit: nothing.
    %at($C1302E, $C1302E)
EffectSendPictures:
    phd
    php
    rep #$30
    pha
    tsc
    sec
    sbc.w #$0004
    tcd
    tcs
    lda.b 5,s
    sep #$20
    phb
    pha
    lda.b #$7E
    pha
    plb
    pla
    rep #$20
    stx.b fp+3
    and.w #$00FF
    sta.b fp+1
    tya
    sec
    sbc.w #$F800
    tax
.L1:
    stx.b fp+5
    lda.w #$0001
    jsr.w EffectQueueTakeRecord
    txy
    ldx.b fp+5
    lda.l effect_look_tiles,x
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    clc
    adc.w #$7000
    sta.w record_head+10,y
    lda.l effect_look_packed,x
    and.w #$00FF
    cmp.w #$00FF
    beq .L3
    asl a
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b fp+3
    sta.w record_head+2,y
    sep #$20
    lda.l effect_look_packed+1,x
    and.b #$80
    beq .L2
    lda.b #$81
    sta.w record_head,y
    lda.b #$39
    sta.w record_head+1,y
.L2:
    lda.b #$7E
    sta.w record_head+4,y
    rep #$20
    bra .L4
.L3:
    lda.w #$302C
    sta.w record_head+2,y
    sep #$20
    lda.b #$C1
    sta.w record_head+4,y
    lda.b #$09
    sta.w record_head,y
    rep #$20
.L4:
    lda.l effect_look_packed+1,x
    and.w #$007F
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.w record_head+5,y
    tyx
    jsr.w EffectQueueAdd
    ldx.b fp+5
    inx
    inx
    inx
    dec.b fp+1
    beq .L5
    jmp.w .L1
.L5:
    plb
    tsc
    clc
    adc.w #$0006
    tcs
    plp
    pld
    rts
