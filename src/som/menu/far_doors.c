/* The table of doors at the head of the bank: other banks reach the text, menu, ring and status code here. */
#include "som.h"

/*
 * @routine C0:0000 TextDoorInit
 * WHAT IT DOES: Door for the boot program: clears the text engine and the windows.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: an offset into the text variables (0). Exit: nothing.
 */
void TextDoorInit(u16 offset)
{
    TextGateInit(offset);
}

/*
 * @routine C0:0003 TextDoorTalkFrame
 * WHAT IT DOES: Door for the event code: one frame of a talk.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y.
 */
u8 TextDoorTalkFrame(u8 y)
{
    return TextGateTalkFrame(y);
}

/*
 * @routine C0:0006 TextDoorScreenUpdate
 * WHAT IT DOES: Door for the vertical blank: sends the changed parts of the windows to the screen.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: nothing. Exit: nothing.
 */
void TextDoorScreenUpdate(void)
{
    TextGateScreenUpdate();
}

/*
 * @routine C0:0009 MenuDoorTitleChoice
 * WHAT IT DOES: Door for the boot program: the choice between a saved game and a new one, and the
 * start of either.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: nothing. Exit: does not come back.
 */
void MenuDoorTitleChoice(void)
{
    MenuGateTitleChoice();
}

/*
 * @routine C0:000C SaveDoorMenu
 * WHAT IT DOES: Door for the event code: the saving screen.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the map to go on from, X handed through. Exit: nothing.
 */
void SaveDoorMenu(u16 map, u8 x)
{
    SaveGateMenu(map, x);
}

/*
 * @routine C0:000F MenuDoorOpen
 * WHAT IT DOES: Door for the event code and the rings: opens a menu screen by its number.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the number of the menu, X handed through. Exit: nothing.
 */
void MenuDoorOpen(u8 menu, u16 x)
{
    MenuGateOpen(menu, x);
}

/*
 * @routine C0:0012 RingDoorInit
 * WHAT IT DOES: Door for the boot program: clears the state of the ring menus.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: nothing. Exit: nothing.
 */
void RingDoorInit(void)
{
    RingStartGameDoor();
}

/*
 * @routine C0:0015 RingDoorOpen
 * WHAT IT DOES: Door for the field code: opens the ring menu of a player.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the number of the player, and X and Y the ring code keeps. Exit: nothing.
 */
void RingDoorOpen(u16 who, u16 x, u16 y)
{
    RingOpenDoor(who, x, y);
}

/*
 * @routine C0:0018 StatusDoorRandom
 * WHAT IT DOES: Door to the random number generator of the fighting rules.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: the number in the low byte.
 */
u16 StatusDoorRandom(void)
{
    return StatusGateRandom();
}

/*
 * @routine C0:001B StatusDoorPairHit
 * WHAT IT DOES: Door to the first of the fighting rules that work on two actors at once.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: two actor records, and the direct page of the caller. Exit: A, X and Y as the rule leaves
 * them.
 */
struct r_a16_x8_y8 StatusDoorPairHit(u16 first, u16 second, u16 dp)
{
    return StatusGateSpellCast(first, second, dp);
}

/*
 * @routine C0:001E StatusDoorPairTouch
 * WHAT IT DOES: Door to the rule for one actor touching another.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: two actor records. Exit: A as the rule leaves it.
 */
u8 StatusDoorPairTouch(u16 first, u16 second)
{
    return StatusGateSpellLand(first, second);
}

/*
 * @routine C0:0021 StatusDoorPartyClear
 * WHAT IT DOES: Door to the routine that clears what fighting left in the three party records.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the record of an actor. Exit: Y as the routine leaves it.
 */
u16 StatusDoorPartyClear(u16 actor)
{
    return StatusGatePartyClear(actor);
}

/*
 * @routine C0:0024 StatusDoorPairRelease
 * WHAT IT DOES: Door to a rule of two actors that looks for the party member marked as taken.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: two actor records. Exit: nothing.
 */
void StatusDoorPairRelease(u16 first, u16 second)
{
    StatusGateChestSpring(first, second);
}

/*
 * @routine C0:0027 StatusDoorMessage
 * WHAT IT DOES: Door to the routine that puts a fighting message in the message buffer.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the number of the message. Exit: nothing.
 */
void StatusDoorMessage(u16 message)
{
    StatusGateMessage(message);
}

/*
 * @routine C0:002A StatusDoorEffectOnActor
 * WHAT IT DOES: Door to the routine that works one of sixteen effects on an actor.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the number of the effect, the actor record. Exit: A (its high byte) and Y as the routine
 * leaves them.
 */
struct r_a16_y8 StatusDoorEffectOnActor(u16 effect, u16 actor)
{
    return StatusGateItemUse(effect, actor);
}

/*
 * @routine C0:002D StatusDoorActorStruck
 * WHAT IT DOES: Door to the rule that an actor is struck in a way given by number.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the number ($FF is a case of its own), the actor record, Y. Exit: A, X and Y as the rule
 * leaves them.
 */
struct r_a16_x16_y16 StatusDoorActorStruck(u8 way, u16 actor, u16 y)
{
    return StatusGateActorTurn(way, actor, y);
}

/*
 * @routine C0:0030 StatusDoorNewGame
 * WHAT IT DOES: Door to the routine that fills in the party data of a new game.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: nothing. Exit: nothing.
 */
void StatusDoorNewGame(void)
{
    StatusGateNewGame();
}

/*
 * @routine C0:0033 StatusDoorNothing
 * WHAT IT DOES: Door to a routine that returns at once.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void StatusDoorNothing(void)
{
    StatusGateNothing();
}

/*
 * @routine C0:0036 StatusDoorActorUpdate
 * WHAT IT DOES: Door to the routine that works out the values of an actor again.
 * HOW: A jump, so that callers do not depend on where the routine lies. Entered with a 16-bit A it
 * is the same jump, and hands nothing back.
 * WAITS: as the routine behind it does.
 * Entry: the actor record, Y. Exit: A and Y as the routine leaves them.
 */
struct r_a16_y16 StatusDoorActorUpdate(u16 actor, u16 y)
{
    return StatusGateActorUpdate(actor, y);
}

void StatusDoorActorUpdate_a16(u16 actor)
{
    StatusGateActorUpdate_a16(actor);
}

/*
 * @routine C0:0039 StatusDoorActorBuild
 * WHAT IT DOES: Door to the routine that builds the values of a party member from the tables.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the record of an actor. Exit: nothing.
 */
void StatusDoorActorBuild(u16 actor)
{
    StatusGateActorBuild(actor);
}

/*
 * @routine C0:003C StatusDoorActorMarkUpdate
 * WHAT IT DOES: Door to the routine that marks an actor and works out its values again.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the record of an actor. Exit: nothing.
 */
void StatusDoorActorMarkUpdate(u16 actor)
{
    StatusGateActorMarkUpdate(actor);
}

/*
 * @routine C0:003F EnemyDoorLoadValues
 * WHAT IT DOES: Door to the routine that loads the values of an enemy from its table.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the number of the enemy, its actor record. Exit: nothing.
 */
void EnemyDoorLoadValues(u8 enemy, u16 actor)
{
    StatusGateEnemySetUp(enemy, actor);
}

/*
 * @routine C0:0045 StatusDoorMapStart
 * WHAT IT DOES: Door to the routine that clears the fighting variables when a map starts.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the map. Exit: nothing.
 */
void StatusDoorMapStart(u16 map)
{
    StatusGateRandomStart(map);
}

/*
 * @routine C0:0048 RingDoorEventFirst
 * WHAT IT DOES: Door for the event code: the ring menu in its first special use.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the number of the player, and X and Y the ring code keeps. Exit: nothing.
 */
void RingDoorEventFirst(u16 who, u16 x, u16 y)
{
    RingShopBuyDoor(who, x, y);
}

/*
 * @routine C0:004B RingDoorEventSecond
 * WHAT IT DOES: Door for the event code: the ring menu in its second special use.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the number of the player, and X and Y the ring code keeps. Exit: nothing.
 */
void RingDoorEventSecond(u16 who, u16 x, u16 y)
{
    RingShopSellDoor(who, x, y);
}

/*
 * @routine C0:004E RingDoorEventThird
 * WHAT IT DOES: Door for the event code: the ring menu in its third special use.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the number of the player, and X and Y the ring code keeps. Exit: nothing.
 */
void RingDoorEventThird(u16 who, u16 x, u16 y)
{
    RingForgeDoor(who, x, y);
}

/*
 * @routine C0:0051 RingDoorDirectAction
 * WHAT IT DOES: Door for the event code: does one action of the ring code by number, with no ring
 * shown.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the number of the action. Exit: Y as the routine leaves it.
 */
u16 RingDoorDirectAction(u8 action)
{
    return SaveBagAddDoor(action);
}

/*
 * @routine C0:0054 StatusDoorPairExtra
 * WHAT IT DOES: Door to the rule for the extra effect one actor has on another.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: two actor records. Exit: A and X as the rule leaves them.
 */
struct r_a8_x16 StatusDoorPairExtra(u16 first, u16 second)
{
    return StatusGateWeaponHit(first, second);
}

/*
 * @routine C0:0057 StatusDoorMoney
 * WHAT IT DOES: Door to the routine that gives the party money or takes it.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: the amount, and $37 to take it, anything else to give it. Exit: nothing.
 */
void StatusDoorMoney(u16 amount, u8 way)
{
    StatusGateMoney(amount, way);
}

/*
 * @routine C0:005A StatusDoorPartyWeapons
 * WHAT IT DOES: Door to the routine that goes through the weapons of the three party members.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: nothing. Exit: nothing.
 */
void StatusDoorPartyWeapons(void)
{
    StatusGatePartyWeapons();
}

/*
 * @routine C0:005D StatusDoorMessageFrame
 * WHAT IT DOES: Door for the event code: one frame of the fighting messages.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: Y, handed through. Exit: Y.
 */
u8 StatusDoorMessageFrame(u16 y)
{
    return StatusGateMessageFrame(y);
}

/*
 * @routine C0:0060 StatusDoorFightReset
 * WHAT IT DOES: Door to the routine that clears the fighting state of every actor and the message
 * buffer.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: nothing. Exit: nothing.
 */
void StatusDoorFightReset(void)
{
    StatusGateFightReset();
}

/*
 * @routine C0:0063 StatusDoorWeaponValue
 * WHAT IT DOES: Door to the routine that reads a value out of the weapon tables for a menu.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the number of the weapon, X (its high byte), and Y the party member. Exit: the value.
 */
u8 StatusDoorWeaponValue(u16 weapon, u16 x, u16 y)
{
    return StatusGateSkillPercent(weapon, x, y);
}

/*
 * @routine C0:0066 StatusDoorActorCopy
 * WHAT IT DOES: Door to the routine that sets one actor up after another.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the two actor records. Exit: nothing.
 */
void StatusDoorActorCopy(u16 actor, u16 model)
{
    StatusGateChestTouch(actor, model);
}

/*
 * @routine C0:006C StatusDoorActorSetKind
 * WHAT IT DOES: Door to the routine that gives an actor a new kind and works out its values again.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the kind, the actor record. Exit: nothing.
 */
void StatusDoorActorSetKind(u8 kind, u16 actor)
{
    StatusGateActorSetWeapon(kind, actor);
}

/*
 * @routine C0:006F StatusDoorActorEnd
 * WHAT IT DOES: Door to the routine that settles the fight when a big enemy is done with.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the record of an actor. Exit: nothing.
 */
void StatusDoorActorEnd(u16 actor)
{
    StatusGateActorEnd(actor);
}

/*
 * @routine C0:0072 StatusDoorPlayers
 * WHAT IT DOES: Door to the routine that looks at which party member each player holds.
 * HOW: A jump to the next table of jumps.
 * WAITS: as the routine behind it does.
 * Entry: nothing. Exit: nothing.
 */
void StatusDoorPlayers(void)
{
    StatusGatePlaceMark();
}

/*
 * @routine C0:0075 TitleDoorFromEvent
 * WHAT IT DOES: Door for the event code: leaves the game for the title program.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: nothing. Exit: does not come back.
 */
void TitleDoorFromEvent(void)
{
    TitleGateFromEvent();
}

/*
 * @routine C0:0080 TextGateInit
 * WHAT IT DOES: Second step of the door that clears the text engine.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: an offset into the text variables (0). Exit: nothing.
 */
void TextGateInit(u16 offset)
{
    TextInit(offset);
}

/*
 * @routine C0:0083 TextGateTalkFrame
 * WHAT IT DOES: Second step of the door to one frame of a talk.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y.
 */
u8 TextGateTalkFrame(u8 y)
{
    return TextTalkFrame(y);
}

/*
 * @routine C0:0086 TextGateScreenUpdate
 * WHAT IT DOES: Second step of the door that sends the windows to the screen.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: nothing. Exit: nothing.
 */
void TextGateScreenUpdate(void)
{
    TextSendAll();
}

/*
 * @routine C0:0089 MenuGateTitleChoice
 * WHAT IT DOES: Second step of the door to the choice of a game.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: nothing. Exit: does not come back.
 */
void MenuGateTitleChoice(void)
{
    MenuTitleChoice();
}

/*
 * @routine C0:008C SaveGateMenu
 * WHAT IT DOES: Second step of the door to the saving screen.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the map to go on from, X handed through. Exit: nothing.
 */
void SaveGateMenu(u16 map, u8 x)
{
    SaveMenuOpen(map, x);
}

/*
 * @routine C0:008F MenuGateOpen
 * WHAT IT DOES: Second step of the door that opens a menu screen.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: as the routine behind it does.
 * Entry: the number of the menu, X handed through. Exit: nothing.
 */
void MenuGateOpen(u8 menu, u16 x)
{
    MenuRun(menu, x);
}

/*
 * @routine C0:0092 TextDoorMessageFrame
 * WHAT IT DOES: Door for the fighting and ring code: one frame of the text in the message window.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: Y, handed through. Exit: A (its high byte) and Y as the text code leaves them.
 */
struct r_a16_y16 TextDoorMessageFrame(u8 y)
{
    return TextMessageFrame(y);
}

/*
 * @routine C0:0095 TextDoorReset
 * WHAT IT DOES: Door that takes the text code back to its first step.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: X, always $0122.
 */
u16 TextDoorReset(void)
{
    return TextResetSteps();
}

/*
 * @routine C0:0098 TextDoorClearAll
 * WHAT IT DOES: Door that closes every window at once and clears the text state.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextDoorClearAll(void)
{
    TextClearAll();
}

/*
 * @routine C0:009B TitleGateFromEvent
 * WHAT IT DOES: Second step of the door that leaves the game for the title program.
 * HOW: A long jump into the next bank.
 * WAITS: as the routine behind it does.
 * Entry: nothing. Exit: does not come back.
 */
void TitleGateFromEvent(void)
{
    SpriteDoorRestartSecond();
}

/*
 * @routine C0:009F FlightDoorTextActor
 * WHAT IT DOES: Door for the actor code: sets up the actor that holds the place of the text in
 * flight.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightDoorTextActor(void)
{
    FlightTextActorStart();
}

/*
 * @routine C0:00A2 FlightDoorTextActorFrame
 * WHAT IT DOES: Door for the actor code: the later frames of that actor, which do nothing.
 * HOW: A jump, so that callers do not depend on where the routine lies.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void FlightDoorTextActorFrame(void)
{
    FlightTextActorFrame();
}
