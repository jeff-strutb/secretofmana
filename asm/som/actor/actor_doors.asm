; The doors at the head of the bank, through which the rest of the game reaches the big enemies' code.

; @routine C2:0000 ActorDoorBigSetup
; WHAT IT DOES: Door to the setting up of a map's big enemies.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: x, a leftover handed on to the setup script. Exit: the registers as the setup leaves them.
    %at($C20000, $C20000)
ActorDoorBigSetup:
    jmp.w ActorSetupBigEnemies

; @routine C2:0003 ActorDoorRunAll
; WHAT IT DOES: Door to one frame's work of all actors of this bank.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the actors' routines do.
; Entry: y, a leftover. Exit: the registers as they are left; of the first only the high byte counts.
    %at($C20003, $C20003)
ActorDoorRunAll:
    jmp.w ActorRunFrame

; @routine C2:0006 ActorDoorShowOne
; WHAT IT DOES: Door to the drawing of one actor.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: record, the actor's record counted from $E000. Exit: what the drawing hands back.
    %at($C20006, $C20006)
ActorDoorShowOne:
    jmp.w ActorShowOneFar

; @routine C2:0009 ActorDoorBlank
; WHAT IT DOES: Door to what the actors have to send to the screen in the vertical blank.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no; it must be called in the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C20009, $C20009)
ActorDoorBlank:
    jmp.w ActorBlankTransfers

; @routine C2:000C ActorDoorStepBetween
; WHAT IT DOES: Door to the moving and drawing of the actors that take turns, each every second time.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: a leftover of the drawing.
    %at($C2000C, $C2000C)
ActorDoorStepBetween:
    jmp.w ActorStepBetweenFar

; @routine C2:000F ActorDoorReset
; WHAT IT DOES: Door to the first setting up of this bank's variables.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: seed, what the random numbers start from. Exit: nothing.
    %at($C2000F, $C2000F)
ActorDoorReset:
    jmp.w ActorResetAll

; @routine C2:0012 ActorDoorBigReload
; WHAT IT DOES: Door to the bringing back of a big enemy's pictures and colours.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the setup script does.
; Entry: nothing. Exit: nothing.
    %at($C20012, $C20012)
ActorDoorBigReload:
    jmp.w ActorReloadBigEnemy

; @routine C2:0015 ActorDoorBarHeroes
; WHAT IT DOES: Door to the routine that keeps the characters from walking into the first three actors.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20015, $C20015)
ActorDoorBarHeroes:
    jmp.w ActorBarHeroes

; @routine C2:0018 ActorDoorMarkGone
; WHAT IT DOES: Door to the marking of big enemies whose record says $40.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: leftovers; of the first only the high byte counts.
    %at($C20018, $C20018)
ActorDoorMarkGone:
    jmp.w ActorMarkGone
