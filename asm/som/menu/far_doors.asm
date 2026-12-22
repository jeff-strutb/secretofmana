; The table of doors at the head of the bank: other banks reach the text, menu, ring and status code here.

; @routine C0:0000 TextDoorInit
; WHAT IT DOES: Door for the boot program: clears the text engine and the windows.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: an offset into the text variables (0). Exit: nothing.
    %at($C00000, $C00000)
TextDoorInit:
    jmp.w TextGateInit

; @routine C0:0003 TextDoorTalkFrame
; WHAT IT DOES: Door for the event code: one frame of a talk.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: Y, handed through. Exit: Y.
    %at($C00003, $C00003)
TextDoorTalkFrame:
    jmp.w TextGateTalkFrame

; @routine C0:0006 TextDoorScreenUpdate
; WHAT IT DOES: Door for the vertical blank: sends the changed parts of the windows to the screen.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: nothing. Exit: nothing.
    %at($C00006, $C00006)
TextDoorScreenUpdate:
    jmp.w TextGateScreenUpdate

; @routine C0:0009 MenuDoorTitleChoice
; WHAT IT DOES: Door for the boot program: the choice between a saved game and a new one, and the
; start of either.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: nothing. Exit: does not come back.
    %at($C00009, $C00009)
MenuDoorTitleChoice:
    jmp.w MenuGateTitleChoice

; @routine C0:000C SaveDoorMenu
; WHAT IT DOES: Door for the event code: the saving screen.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the map to go on from, X handed through. Exit: nothing.
    %at($C0000C, $C0000C)
SaveDoorMenu:
    jmp.w SaveGateMenu

; @routine C0:000F MenuDoorOpen
; WHAT IT DOES: Door for the event code and the rings: opens a menu screen by its number.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the number of the menu, X handed through. Exit: nothing.
    %at($C0000F, $C0000F)
MenuDoorOpen:
    jmp.w MenuGateOpen

; @routine C0:0012 RingDoorInit
; WHAT IT DOES: Door for the boot program: clears the state of the ring menus.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: nothing. Exit: nothing.
    %at($C00012, $C00012)
RingDoorInit:
    jmp.w RingStartGameDoor

; @routine C0:0015 RingDoorOpen
; WHAT IT DOES: Door for the field code: opens the ring menu of a player.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the number of the player, and X and Y the ring code keeps. Exit: nothing.
    %at($C00015, $C00015)
RingDoorOpen:
    jmp.w RingOpenDoor

; @routine C0:0018 StatusDoorRandom
; WHAT IT DOES: Door to the random number generator of the fighting rules.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: the number in the low byte.
    %at($C00018, $C00018)
StatusDoorRandom:
    jmp.w StatusGateRandom

; @routine C0:001B StatusDoorPairHit
; WHAT IT DOES: Door to the first of the fighting rules that work on two actors at once.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: two actor records, and the direct page of the caller. Exit: A, X and Y as the rule leaves
; them.
    %at($C0001B, $C0001B)
StatusDoorPairHit:
    jmp.w StatusGateSpellCast

; @routine C0:001E StatusDoorPairTouch
; WHAT IT DOES: Door to the rule for one actor touching another.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: two actor records. Exit: A as the rule leaves it.
    %at($C0001E, $C0001E)
StatusDoorPairTouch:
    jmp.w StatusGateSpellLand

; @routine C0:0021 StatusDoorPartyClear
; WHAT IT DOES: Door to the routine that clears what fighting left in the three party records.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the record of an actor. Exit: Y as the routine leaves it.
    %at($C00021, $C00021)
StatusDoorPartyClear:
    jmp.w StatusGatePartyClear

; @routine C0:0024 StatusDoorPairRelease
; WHAT IT DOES: Door to a rule of two actors that looks for the party member marked as taken.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: two actor records. Exit: nothing.
    %at($C00024, $C00024)
StatusDoorPairRelease:
    jmp.w StatusGateChestSpring

; @routine C0:0027 StatusDoorMessage
; WHAT IT DOES: Door to the routine that puts a fighting message in the message buffer.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the number of the message. Exit: nothing.
    %at($C00027, $C00027)
StatusDoorMessage:
    jmp.w StatusGateMessage

; @routine C0:002A StatusDoorEffectOnActor
; WHAT IT DOES: Door to the routine that works one of sixteen effects on an actor.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the number of the effect, the actor record. Exit: A (its high byte) and Y as the routine
; leaves them.
    %at($C0002A, $C0002A)
StatusDoorEffectOnActor:
    jmp.w StatusGateItemUse

; @routine C0:002D StatusDoorActorStruck
; WHAT IT DOES: Door to the rule that an actor is struck in a way given by number.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the number ($FF is a case of its own), the actor record, Y. Exit: A, X and Y as the rule
; leaves them.
    %at($C0002D, $C0002D)
StatusDoorActorStruck:
    jmp.w StatusGateActorTurn

; @routine C0:0030 StatusDoorNewGame
; WHAT IT DOES: Door to the routine that fills in the party data of a new game.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: nothing. Exit: nothing.
    %at($C00030, $C00030)
StatusDoorNewGame:
    jmp.w StatusGateNewGame

; @routine C0:0033 StatusDoorNothing
; WHAT IT DOES: Door to a routine that returns at once.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00033, $C00033)
StatusDoorNothing:
    jmp.w StatusGateNothing

; @routine C0:0036 StatusDoorActorUpdate
; WHAT IT DOES: Door to the routine that works out the values of an actor again.
; HOW: A jump, so that callers do not depend on where the routine lies. Entered with a 16-bit A it
; is the same jump, and hands nothing back.
; WAITS: as the routine behind it does.
; Entry: the actor record, Y. Exit: A and Y as the routine leaves them.
    %at($C00036, $C00036)
StatusDoorActorUpdate:
    jmp.w StatusGateActorUpdate

; @routine C0:0039 StatusDoorActorBuild
; WHAT IT DOES: Door to the routine that builds the values of a party member from the tables.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the record of an actor. Exit: nothing.
    %at($C00039, $C00039)
StatusDoorActorBuild:
    jmp.w StatusGateActorBuild

; @routine C0:003C StatusDoorActorMarkUpdate
; WHAT IT DOES: Door to the routine that marks an actor and works out its values again.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the record of an actor. Exit: nothing.
    %at($C0003C, $C0003C)
StatusDoorActorMarkUpdate:
    jmp.w StatusGateActorMarkUpdate

; @routine C0:003F EnemyDoorLoadValues
; WHAT IT DOES: Door to the routine that loads the values of an enemy from its table.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the number of the enemy, its actor record. Exit: nothing.
    %at($C0003F, $C0003F)
EnemyDoorLoadValues:
    jmp.w StatusGateEnemySetUp

; @routine C0:0045 StatusDoorMapStart
; WHAT IT DOES: Door to the routine that clears the fighting variables when a map starts.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the map. Exit: nothing.
    %at($C00045, $C00045)
StatusDoorMapStart:
    jmp.w StatusGateRandomStart

; @routine C0:0048 RingDoorEventFirst
; WHAT IT DOES: Door for the event code: the ring menu in its first special use.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the number of the player, and X and Y the ring code keeps. Exit: nothing.
    %at($C00048, $C00048)
RingDoorEventFirst:
    jmp.w RingShopBuyDoor

; @routine C0:004B RingDoorEventSecond
; WHAT IT DOES: Door for the event code: the ring menu in its second special use.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the number of the player, and X and Y the ring code keeps. Exit: nothing.
    %at($C0004B, $C0004B)
RingDoorEventSecond:
    jmp.w RingShopSellDoor

; @routine C0:004E RingDoorEventThird
; WHAT IT DOES: Door for the event code: the ring menu in its third special use.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the number of the player, and X and Y the ring code keeps. Exit: nothing.
    %at($C0004E, $C0004E)
RingDoorEventThird:
    jmp.w RingForgeDoor

; @routine C0:0051 RingDoorDirectAction
; WHAT IT DOES: Door for the event code: does one action of the ring code by number, with no ring
; shown.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the number of the action. Exit: Y as the routine leaves it.
    %at($C00051, $C00051)
RingDoorDirectAction:
    jmp.w SaveBagAddDoor

; @routine C0:0054 StatusDoorPairExtra
; WHAT IT DOES: Door to the rule for the extra effect one actor has on another.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: two actor records. Exit: A and X as the rule leaves them.
    %at($C00054, $C00054)
StatusDoorPairExtra:
    jmp.w StatusGateWeaponHit

; @routine C0:0057 StatusDoorMoney
; WHAT IT DOES: Door to the routine that gives the party money or takes it.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: the amount, and $37 to take it, anything else to give it. Exit: nothing.
    %at($C00057, $C00057)
StatusDoorMoney:
    jmp.w StatusGateMoney

; @routine C0:005A StatusDoorPartyWeapons
; WHAT IT DOES: Door to the routine that goes through the weapons of the three party members.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: nothing. Exit: nothing.
    %at($C0005A, $C0005A)
StatusDoorPartyWeapons:
    jmp.w StatusGatePartyWeapons

; @routine C0:005D StatusDoorMessageFrame
; WHAT IT DOES: Door for the event code: one frame of the fighting messages.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: Y, handed through. Exit: Y.
    %at($C0005D, $C0005D)
StatusDoorMessageFrame:
    jmp.w StatusGateMessageFrame

; @routine C0:0060 StatusDoorFightReset
; WHAT IT DOES: Door to the routine that clears the fighting state of every actor and the message
; buffer.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: nothing. Exit: nothing.
    %at($C00060, $C00060)
StatusDoorFightReset:
    jmp.w StatusGateFightReset

; @routine C0:0063 StatusDoorWeaponValue
; WHAT IT DOES: Door to the routine that reads a value out of the weapon tables for a menu.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the number of the weapon, X (its high byte), and Y the party member. Exit: the value.
    %at($C00063, $C00063)
StatusDoorWeaponValue:
    jmp.w StatusGateSkillPercent

; @routine C0:0066 StatusDoorActorCopy
; WHAT IT DOES: Door to the routine that sets one actor up after another.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the two actor records. Exit: nothing.
    %at($C00066, $C00066)
StatusDoorActorCopy:
    jmp.w StatusGateChestTouch

; @routine C0:006C StatusDoorActorSetKind
; WHAT IT DOES: Door to the routine that gives an actor a new kind and works out its values again.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the kind, the actor record. Exit: nothing.
    %at($C0006C, $C0006C)
StatusDoorActorSetKind:
    jmp.w StatusGateActorSetWeapon

; @routine C0:006F StatusDoorActorEnd
; WHAT IT DOES: Door to the routine that settles the fight when a big enemy is done with.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the record of an actor. Exit: nothing.
    %at($C0006F, $C0006F)
StatusDoorActorEnd:
    jmp.w StatusGateActorEnd

; @routine C0:0072 StatusDoorPlayers
; WHAT IT DOES: Door to the routine that looks at which party member each player holds.
; HOW: A jump to the next table of jumps.
; WAITS: as the routine behind it does.
; Entry: nothing. Exit: nothing.
    %at($C00072, $C00072)
StatusDoorPlayers:
    jmp.w StatusGatePlaceMark

; @routine C0:0075 TitleDoorFromEvent
; WHAT IT DOES: Door for the event code: leaves the game for the title program.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: nothing. Exit: does not come back.
    %at($C00075, $C00075)
TitleDoorFromEvent:
    jmp.w TitleGateFromEvent

; @routine C0:0080 TextGateInit
; WHAT IT DOES: Second step of the door that clears the text engine.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: an offset into the text variables (0). Exit: nothing.
    %at($C00080, $C00080)
TextGateInit:
    jmp.w TextInit

; @routine C0:0083 TextGateTalkFrame
; WHAT IT DOES: Second step of the door to one frame of a talk.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: Y, handed through. Exit: Y.
    %at($C00083, $C00083)
TextGateTalkFrame:
    jmp.w TextTalkFrame

; @routine C0:0086 TextGateScreenUpdate
; WHAT IT DOES: Second step of the door that sends the windows to the screen.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: nothing. Exit: nothing.
    %at($C00086, $C00086)
TextGateScreenUpdate:
    jmp.w TextSendAll

; @routine C0:0089 MenuGateTitleChoice
; WHAT IT DOES: Second step of the door to the choice of a game.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: nothing. Exit: does not come back.
    %at($C00089, $C00089)
MenuGateTitleChoice:
    jmp.w MenuTitleChoice

; @routine C0:008C SaveGateMenu
; WHAT IT DOES: Second step of the door to the saving screen.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the map to go on from, X handed through. Exit: nothing.
    %at($C0008C, $C0008C)
SaveGateMenu:
    jmp.w SaveMenuOpen

; @routine C0:008F MenuGateOpen
; WHAT IT DOES: Second step of the door that opens a menu screen.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: as the routine behind it does.
; Entry: the number of the menu, X handed through. Exit: nothing.
    %at($C0008F, $C0008F)
MenuGateOpen:
    jmp.w MenuRun

; @routine C0:0092 TextDoorMessageFrame
; WHAT IT DOES: Door for the fighting and ring code: one frame of the text in the message window.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: Y, handed through. Exit: A (its high byte) and Y as the text code leaves them.
    %at($C00092, $C00092)
TextDoorMessageFrame:
    jmp.w TextMessageFrame

; @routine C0:0095 TextDoorReset
; WHAT IT DOES: Door that takes the text code back to its first step.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: X, always $0122.
    %at($C00095, $C00095)
TextDoorReset:
    jmp.w TextResetSteps

; @routine C0:0098 TextDoorClearAll
; WHAT IT DOES: Door that closes every window at once and clears the text state.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00098, $C00098)
TextDoorClearAll:
    jmp.w TextClearAll

; @routine C0:009B TitleGateFromEvent
; WHAT IT DOES: Second step of the door that leaves the game for the title program.
; HOW: A long jump into the next bank.
; WAITS: as the routine behind it does.
; Entry: nothing. Exit: does not come back.
    %at($C0009B, $C0009B)
TitleGateFromEvent:
    jml SpriteDoorRestartSecond

; @routine C0:009F FlightDoorTextActor
; WHAT IT DOES: Door for the actor code: sets up the actor that holds the place of the text in
; flight.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0009F, $C0009F)
FlightDoorTextActor:
    jmp.w FlightTextActorStart

; @routine C0:00A2 FlightDoorTextActorFrame
; WHAT IT DOES: Door for the actor code: the later frames of that actor, which do nothing.
; HOW: A jump, so that callers do not depend on where the routine lies.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C000A2, $C000A2)
FlightDoorTextActorFrame:
    jmp.w FlightTextActorFrame
