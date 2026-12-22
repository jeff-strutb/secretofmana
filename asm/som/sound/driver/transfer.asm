; transfer.asm: taking songs, samples and tables from the S-CPU while the
; driver runs.
;
; The S-CPU sends blocks. A block opens with a kind in port 1 and an address
; in ports 2 and 3, and each step after it brings one to three bytes. Port 0
; counts the steps, never 0, and the driver answers each with the same count.
; 0 in port 0 ends a block and opens the next; the kind 0 ends the transfer.

org !AT_ReceiveTransfer

; @routine SPC:11EA ReceiveTransfer
; WHAT IT DOES: Command $FE, and part of starting a song: takes blocks of data from the
; S-CPU into memory.
; HOW: The kind's low three bits, answered in port 1, pick from TransferModes: 1 to 3
; for that many bytes a step, 7 for moves within memory, the rest skip; 0 ends the
; transfer. The kind's routine is entered by RET once the S-CPU has moved on, and jumps
; back here for the next block. No address is refused, the driver's own neither. The
; whole kind stays in zParam, where PlaySong looks at bit 3.
; WAITS: for the S-CPU, at every step.
; Entry: X the count last seen in port 0. Exit: nothing kept.
ReceiveTransfer:
    mov.b a,!PORT1
    mov.b !zParam,a
    and a,#$07
    mov.b !PORT1,a
    bne .take_block
    mov.b !PORT0,x
    bra .done
.take_block:
    asl a
    push a
    movw ya,!PORT2
    movw !zPointer,ya
    pop y
    mov.w a,TransferModes+1+y
    push a
    mov.w a,TransferModes+y
    push a
    mov y,#$00
    mov.b x,!PORT0
    mov.b !PORT0,x
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
    mov.b x,!PORT0
    ; to the kind's routine or back
.done:
    ret

; @routine SPC:1214 ReceiveTriples
; WHAT IT DOES: Takes a block of three bytes a step: samples.
; HOW: Ports 1 to 3 go to zPointer on; the answer goes out after the first is safe,
; since the S-CPU writes port 1 first in its next step.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step, Y 0, zPointer the address. Exit: to
; ReceiveTransfer for the next block, X 0, the last count.
ReceiveTriples:
    mov.b a,!PORT1
    mov (!zPointer)+y,a
    mov.b !PORT0,x
    inc y
    mov.b a,!PORT2
    mov (!zPointer)+y,a
    inc y
    mov.b a,!PORT3
    mov (!zPointer)+y,a
    clrc
    adc !zPointer,#$03
    adc !zPointer+1,#$00
    mov y,#$00
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
    mov.b x,!PORT0
    bne ReceiveTriples
    bra ReceiveTransfer

; @routine SPC:1237 ReceiveWords
; WHAT IT DOES: Takes a block of two bytes a step: the song and its tables.
; HOW: Ports 2 and 3 go to zPointer on; the answer goes out after the first is safe.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step, Y 0, zPointer the address. Exit: to
; ReceiveTransfer for the next block, X 0, the last count.
ReceiveWords:
    mov.b a,!PORT2
    mov (!zPointer)+y,a
    mov.b !PORT0,x
    inc y
    mov.b a,!PORT3
    mov (!zPointer)+y,a
    incw !zPointer
    incw !zPointer
    dec y
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
    mov.b x,!PORT0
    bne ReceiveWords
    bra ReceiveTransfer

; @routine SPC:1251 ReceiveBytes
; WHAT IT DOES: Takes a block of one byte a step.
; HOW: Port 3 goes to zPointer; the answer goes out before the port is read.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step, Y 0, zPointer the address. Exit: to
; ReceiveTransfer for the next block, X 0, the last count.
ReceiveBytes:
    mov.b !PORT0,x
    mov.b a,!PORT3
    mov (!zPointer)+y,a
    incw !zPointer
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
    mov.b x,!PORT0
    bne ReceiveBytes
    bra ReceiveTransfer

; @routine SPC:1263 SkipTransfer
; WHAT IT DOES: Lets a block of an unknown kind go by.
; HOW: Answers every count and keeps nothing.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step. Exit: to ReceiveTransfer for the next block, X
; 0, the last count.
SkipTransfer:
    mov.b !PORT0,x
.wait_change:
    cmp.b x,!PORT0
    beq .wait_change
    mov.b x,!PORT0
    bne SkipTransfer
    jmp ReceiveTransfer

; @routine SPC:1270 MoveBlocks
; WHAT IT DOES: Moves data within the sound processor's memory: the S-CPU closes the
; gaps between samples this way before it sends new ones.
; HOW: The block's address is the source of the first move. Each move takes a target and
; a length, a step each, and the step after it brings the next source, or 0 in port 0
; to end. Bytes go from the lowest up. A length of 0 is 65536.
; WAITS: for the S-CPU, at every step.
; Entry: X the count of the first step, zPointer the source. Exit: to ReceiveTransfer
; for the next block, X 0, the last count.
MoveBlocks:
    movw ya,!PORT2
    movw !zPointer2,ya
    mov.b !PORT0,x
.wait_length:
    cmp.b x,!PORT0
    beq .wait_length
    mov.b x,!PORT0
    movw ya,!PORT2
    movw !zTemp,ya
    mov.b !PORT0,x
    mov y,#$00
.next_byte:
    mov a,(!zPointer)+y
    mov (!zPointer2)+y,a
    inc y
    bne .same_page
    inc.b !zPointer+1
    inc.b !zPointer2+1
.same_page:
    decw !zTemp
    bne .next_byte
.wait_more:
    cmp.b x,!PORT0
    beq .wait_more
    mov.b x,!PORT0
    beq .end_of_block
    movw ya,!PORT2
    movw !zPointer,ya
    mov.b !PORT0,x
.wait_source:
    cmp.b x,!PORT0
    beq .wait_source
    mov.b x,!PORT0
    bra MoveBlocks
.end_of_block:
    jmp ReceiveTransfer
