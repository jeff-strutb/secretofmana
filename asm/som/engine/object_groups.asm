; Animating the objects behind the heroes, a third of them in each frame.

; @routine C0:FC8C ObjectAnimateFirstThird
; WHAT IT DOES: Animates the first enemy, or on a map without fights the first three
; objects behind the heroes.
; HOW: Bit 7 of $ED tells the two apart. Work RAM is the data bank for the calls.
; WAITS: no.
; Entry: y only handed on. Exit: the low byte of x as the last call leaves it.
    %at($C0FC8C, $C0FC8C)
ObjectAnimateFirstThird:
    rep #$10
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    bit.b map_has_fights
    bpl .L1
    ldx.w #$0600
    jsr.w ObjectAnimateEnemy
    plb
    rts
.L1:
    ldx.w #$0600
    jsr.w ObjectAnimatePeaceful
    ldx.w #$0800
    jsr.w ObjectAnimatePeaceful
    ldx.w #$0A00
    jsr.w ObjectAnimatePeaceful
    plb
    rts

; @routine C0:FCB5 ObjectAnimateSecondThird
; WHAT IT DOES: Animates the second enemy, or on a map without fights the next three
; objects.
; HOW: As for the first third.
; WAITS: no.
; Entry: y only handed on. Exit: nothing.
    %at($C0FCB5, $C0FCB5)
ObjectAnimateSecondThird:
    rep #$10
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    bit.b map_has_fights
    bpl .L1
    ldx.w #$0800
    jsr.w ObjectAnimateEnemy
    plb
    rts
.L1:
    ldx.w #$0C00
    jsr.w ObjectAnimatePeaceful
    ldx.w #$0E00
    jsr.w ObjectAnimatePeaceful
    ldx.w #$1000
    jsr.w ObjectAnimatePeaceful
    plb
    rts

; @routine C0:FCDE ObjectAnimateLastThird
; WHAT IT DOES: Animates the third enemy, or on a map without fights the last three
; objects.
; HOW: As for the first third.
; WAITS: no.
; Entry: a (high byte) and y only handed on. Exit: a (its high byte is wanted) and y as
; the last call leaves them.
    %at($C0FCDE, $C0FCDE)
ObjectAnimateLastThird:
    rep #$10
    sep #$20
    phb
    lda.b #$7E
    pha
    plb
    bit.b map_has_fights
    bpl .L1
    ldx.w #$0A00
    jsr.w ObjectAnimateEnemy
    plb
    rts
.L1:
    ldx.w #$1200
    jsr.w ObjectAnimatePeaceful
    ldx.w #$1400
    jsr.w ObjectAnimatePeaceful
    ldx.w #$1600
    jsr.w ObjectAnimatePeaceful
    plb
    rts

; @routine C0:FD07 ObjectAnimateEnemy
; WHAT IT DOES: Animates one enemy and makes the picture it holds.
; HOW: Beside a boss (bit 7 of $5C) it is the boss's own code that runs, for the whole
; fight; only an object that casts or is under a spell (bit 7 of its effect) has its
; second picture made instead.
; WAITS: as the boss's code does.
; Entry: a (high byte) and y only handed on, x the record's offset. Exit: a (its high byte
; is wanted), x and y as the last call leaves them.
    %at($C0FD07, $C0FD07)
ObjectAnimateEnemy:
    bit.b boss_flags
    bpl .L1
    lda.w object_effect,x
    bmi .L2
    rep #$20
    jsl ActorDoorRunAll
    rts
.L1:
    jsr.w ObjectAnimate
    ldx.b object_now
.L2:
    jmp.w ObjectMakeHeldFrame

; @routine C0:FD1F ObjectAnimatePeaceful
; WHAT IT DOES: Animates one object of a map without fights, which holds nothing.
; HOW: A jump to the animation of the body.
; WAITS: no.
; Entry: a (high byte) and y only handed on, x the record's offset. Exit: as the
; animation leaves them.
    %at($C0FD1F, $C0FD1F)
ObjectAnimatePeaceful:
    jmp.w ObjectAnimate
