; The fighting rules' table of ways in, behind the doors at the head of the bank.

; @routine C0:3800 StatusGateRandom
; WHAT IT DOES: Way to the random number generator of the fighting rules.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: the number in the low byte.
    %at($C03800, $C03800)
StatusGateRandom:
    jmp.w StatusRandomFar

; @routine C0:3803 StatusGateSpellCast
; WHAT IT DOES: Way to the rule for casting a spell.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: two actor records, and the direct page of the caller. Exit: A, X and Y as the rule leaves them.
    %at($C03803, $C03803)
StatusGateSpellCast:
    jmp.w StatusFarSpellCast

; @routine C0:3806 StatusGateSpellLand
; WHAT IT DOES: Way to the rule for a spell that reaches its target.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: two actor records. Exit: A as the rule leaves it.
    %at($C03806, $C03806)
StatusGateSpellLand:
    jmp.w StatusFarSpellLand

; @routine C0:3809 StatusGatePartyClear
; WHAT IT DOES: Way to the routine that clears what fighting left in the party's records.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: an actor record. Exit: Y as the routine leaves it.
    %at($C03809, $C03809)
StatusGatePartyClear:
    jmp.w StatusPartyClear

; @routine C0:380C StatusGateChestSpring
; WHAT IT DOES: Way to the rule for the trap or the orb of an opened chest.
; HOW: A jump; the American version goes on by a far one, for its rule stands in another bank.
; WAITS: no.
; Entry: the records of the character and of the chest. Exit: nothing.
    %at($C0380C, $C0380C)
StatusGateChestSpring:
if !JP == 0
    jmp.w StatusFarChestSpring
else
    jmp.w EnemyChestSpring
endif

; @routine C0:380F StatusGateMessage
; WHAT IT DOES: Way to the routine that queues the name of an enemy's attack as a message.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: the message's number. Exit: nothing.
    %at($C0380F, $C0380F)
StatusGateMessage:
    jmp.w TextSayEnemyAttack

; @routine C0:3812 StatusGateItemUse
; WHAT IT DOES: Way to the rule for an item used on an actor.
; HOW: A jump; the two versions have a rule each.
; WAITS: no.
; Entry: the item and the actor record. Exit: A and Y as the rule leaves them.
    %at($C03812, $C03812)
StatusGateItemUse:
if !JP == 0
    jmp.w StatusItemUseOrChestOpen
else
    jmp.w StatusItemUse
endif

; @routine C0:3815 StatusGateActorTurn
; WHAT IT DOES: Way to the routine that settles what has happened to an actor.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: the mode, $FF for a mere refresh, the actor record, and Y, handed through. Exit: the answer in
; A with its details in A's high byte, X and Y.
    %at($C03815, $C03815)
StatusGateActorTurn:
    jmp.w StatusActorTurn

; @routine C0:3818 StatusGateNewGame
; WHAT IT DOES: Way to the routine that fills the bags for a new game.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03818, $C03818)
StatusGateNewGame:
    jmp.w SaveNewGameBags

; @routine C0:381B StatusGateNothing
; WHAT IT DOES: Way to a routine that does nothing.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0381B, $C0381B)
StatusGateNothing:
    jmp.w StatusNothing

; @routine C0:381E StatusGateActorUpdate
; WHAT IT DOES: Way to the routine that works an actor's values out.
; HOW: A jump; the caller's direct page is 0. One caller comes in with a 16-bit A, and the routine then runs
; at that width.
; WAITS: no.
; Entry: an actor record, and Y, handed through. Exit: A and Y as the routine leaves them.
    %at($C0381E, $C0381E)
StatusGateActorUpdate:
    jmp.w StatusActorUpdate

; @routine C0:3821 StatusGateActorBuild
; WHAT IT DOES: Way to the routine that builds a character's record.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: an actor record. Exit: nothing.
    %at($C03821, $C03821)
StatusGateActorBuild:
    jmp.w StatusHeroBuild

; @routine C0:3824 StatusGateActorMarkUpdate
; WHAT IT DOES: Way to the routine that marks an actor and works its values out.
; HOW: A jump. The caller's direct page, which the routine puts back, is 0.
; WAITS: no.
; Entry: an actor record. Exit: nothing.
    %at($C03824, $C03824)
StatusGateActorMarkUpdate:
    jmp.w StatusEnemyUpdate

; @routine C0:3827 StatusGateEnemySetUp
; WHAT IT DOES: Way to the routine that loads an enemy's values.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: the enemy's number and the actor record. Exit: nothing.
    %at($C03827, $C03827)
StatusGateEnemySetUp:
    jmp.w EnemySetUpRecord

; @routine C0:382D StatusGateRandomStart
; WHAT IT DOES: Way to the routine that clears the fighting variables and starts the random numbers.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: a number to start from, 0 for a fixed one. Exit: nothing.
    %at($C0382D, $C0382D)
StatusGateRandomStart:
    jmp.w StatusVariablesClear

; @routine C0:383C StatusGateWeaponHit
; WHAT IT DOES: Way to the rule for one actor striking another.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: two actor records. Exit: A and X as the rule leaves them.
    %at($C0383C, $C0383C)
StatusGateWeaponHit:
    jmp.w StatusFarWeaponHit

; @routine C0:383F StatusGateMoney
; WHAT IT DOES: Way to the routine that adds to the money or pays from it.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: the amount, and $37 to pay. Exit: nothing.
    %at($C0383F, $C0383F)
StatusGateMoney:
    jmp.w StatusMoneyChange

; @routine C0:3842 StatusGatePartyWeapons
; WHAT IT DOES: Way to the routine that looks through the party's weapons.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03842, $C03842)
StatusGatePartyWeapons:
    jmp.w StatusPartyWeapons

; @routine C0:3845 StatusGateMessageFrame
; WHAT IT DOES: Way to the routine that shows the next queued message.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: Y, handed through. Exit: Y as the routine leaves it.
    %at($C03845, $C03845)
StatusGateMessageFrame:
    jmp.w TextQueueShowNext

; @routine C0:3848 StatusGateFightReset
; WHAT IT DOES: Way to the routine that clears the message queue and what a fight left.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C03848, $C03848)
StatusGateFightReset:
    jmp.w TextQueueReset

; @routine C0:384B StatusGateSkillPercent
; WHAT IT DOES: Way to the routine that turns weapon skill points into a percentage.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: the points, the character's record in X's high byte, and the weapon. Exit: the percentage.
    %at($C0384B, $C0384B)
StatusGateSkillPercent:
    jmp.w StatusSkillPercent

; @routine C0:384E StatusGateChestTouch
; WHAT IT DOES: Way to the rule for a character laying hands on a chest.
; HOW: A jump; the American version goes on by a far one, for its rule stands in another bank.
; WAITS: no.
; Entry: the records of the character and of the chest. Exit: nothing.
    %at($C0384E, $C0384E)
StatusGateChestTouch:
if !JP == 0
    jmp.w StatusFarChestTouch
else
    jmp.w StatusItemUseOrChestOpen
endif

; @routine C0:3854 StatusGateActorSetWeapon
; WHAT IT DOES: Way to the routine that gives an actor a weapon and works its values out.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: the weapon and the actor record. Exit: nothing.
    %at($C03854, $C03854)
StatusGateActorSetWeapon:
    jmp.w StatusActorSetWeapon

; @routine C0:3857 StatusGateActorEnd
; WHAT IT DOES: Way to the routine that gives out the reward for a beaten enemy.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: an actor record. Exit: nothing.
    %at($C03857, $C03857)
StatusGateActorEnd:
    jmp.w StatusEnemyBeaten

; @routine C0:385A StatusGatePlaceMark
; WHAT IT DOES: Way to the routine that marks the place where a player's character stands.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0385A, $C0385A)
StatusGatePlaceMark:
    jmp.w StatusPlaceMark

; @routine C0:385D StatusNothing
; WHAT IT DOES: Nothing; the end of a way that has no routine.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0385D, $C0385D)
StatusNothing:
    rtl

; @routine C0:385E StatusFarSpellLand
; WHAT IT DOES: Goes on to the rule for a spell that reaches its target.
; HOW: A far jump; the two versions keep the rule in different banks.
; WAITS: no.
; Entry: two actor records. Exit: A as the rule leaves it.
    %at($C0385E, $C0385E)
StatusFarSpellLand:
if !JP == 0
    jml StatusSpellLand
else
    jml StatusSpellStrikes
endif

; @routine C0:3862 StatusFarSpellCast
; WHAT IT DOES: Goes on to the rule for casting a spell.
; HOW: A far jump.
; WAITS: no.
; Entry: two actor records, and the direct page of the caller. Exit: A, X and Y as the rule leaves them.
    %at($C03862, $C03862)
StatusFarSpellCast:
    jml MagicSpellCast

; @routine C0:3866 StatusFarWeaponHit
; WHAT IT DOES: Goes on to the rule for one actor striking another.
; HOW: A far jump.
; WAITS: no.
; Entry: two actor records. Exit: A and X as the rule leaves them.
    %at($C03866, $C03866)
StatusFarWeaponHit:
    jml MagicSpellReach

if !JP == 0
; @routine C0:386A StatusFarChestTouch
; WHAT IT DOES: Goes on to the rule for a character laying hands on a chest.
; HOW: A far jump; only the American version has moved the rule away.
; WAITS: no.
; Entry: the records of the character and of the chest. Exit: nothing.
    %at($C0386A, $C0386A)
StatusFarChestTouch:
    jml StatusChestOpen
endif

if !JP == 0
; @routine C0:386E StatusFarChestSpring
; WHAT IT DOES: Goes on to the rule for the trap or the orb of an opened chest.
; HOW: A far jump; only the American version has moved the rule away.
; WAITS: no.
; Entry: the records of the character and of the chest. Exit: nothing.
    %at($C0386E, $C0386E)
StatusFarChestSpring:
    jml StatusChestSpring
endif
