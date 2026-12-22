; The part of a scene that is on the screen, as the title program notes it down.

; @routine E0:87DF TitleScreenAreaSet
; WHAT IT DOES: Notes down two signed numbers and a width and height, 256 by 224 for both scenes that call
; it, and takes 32 bytes of memory to go with them.
; HOW: The numbers are made into words. Two bytes beside them become 0. Nothing in the program looks at any
; of it again.
; WAITS: no.
; Entry: the two numbers, one in each byte of A; the width; the height. Exit: nothing.
    %title_at($E087DF, $E087DF)
TitleScreenAreaSet:
    phd
    php
    rep #$30
    sep #$20
    phb
    pha
    lda.b #$7F
    pha
    plb
    pla
    sta.w title_area_number_2
    stz.w title_area_number_2+1
    and.b #$80
    beq .L1
    dec.w title_area_number_2+1
.L1:
    xba
    sta.w title_area_number_1
    stz.w title_area_number_1+1
    and.b #$80
    beq .L2
    dec.w title_area_number_1+1
.L2:
    stx.w title_area_width
    sty.w title_area_height
    stz.w title_area_byte_1
    stz.w title_area_byte_2
    ldx.w #$0020
    jsr.w TitleMemoryTake
    stx.w title_area_memory
    plb
    plp
    pld
    rts
