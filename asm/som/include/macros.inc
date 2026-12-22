; macros.inc: placement and shared helpers for both versions.
;
; !JP is 1 when Seiken Densetsu 2 (Japan) is built, 0 for Secret of Mana
; (USA). Operand sizes are always written out (.b .w .l), so a name
; stands for its whole 24-bit address and the operand takes the part it needs.

includeonce

; %at(us, jp): the code that follows lies at this CPU address.
macro at(us, jp)
    base off
    if !JP
        org <jp>
    else
        org <us>
    endif
endmacro

; %title_at(us, jp): the same for the title program. It is assembled in a bank
; of its own past the cartridge's last (the build packs it into C7:7C00) and
; its labels are the work RAM addresses it runs at.
macro title_at(us, jp)
    if !JP
        org <jp>
        base <jp>-$620000
    else
        org <us>
        base <us>-$620000
    endif
endmacro

; ver(us, jp): a number that differs between the versions.
function ver(us, jp) = select(!JP, jp, us)
; bank0(name): a work RAM place through its mirror in bank 0.
function bank0(name) = name&$FFFF
; lo16(name): the 16-bit part of an address, as the game stores pointers.
function lo16(name) = name&$FFFF
; mirror(name, bank): a work RAM place through its mirror in another low bank.
function mirror(name, bank) = (bank<<16)|(name&$FFFF)
; low(name): code in the upper half of banks $C0 to $C2 is called through its
; mirror in banks $00 to $02.
function low(name) = name&$3FFFFF

; A routine's place in the stack, or the direct page it is given: the operand
; is counted from there.
fp = 0
dp = 0
