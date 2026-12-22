/* routines.h: every routine's prototype.
   Written by tools/som/gen.py; do not edit. */
#ifndef SOM_ROUTINES_H
#define SOM_ROUTINES_H
#include "machine.h"

/* What a routine hands back when it is more than one thing. */
struct r_a16_c { u16 a; bool c; };
struct r_a16_c_v { u16 a; bool c; bool v; };
struct r_a16_drop { u16 a; bool drop; };
struct r_a16_v { u16 a; bool v; };
struct r_a16_x16 { u16 a; u16 x; };
struct r_a16_x16_c { u16 a; u16 x; bool c; };
struct r_a16_x16_drop { u16 a; u16 x; bool drop; };
struct r_a16_x16_v { u16 a; u16 x; bool v; };
struct r_a16_x16_y16 { u16 a; u16 x; u16 y; };
struct r_a16_x16_y16_c_v { u16 a; u16 x; u16 y; bool c; bool v; };
struct r_a16_x16_y16_c_v_drop { u16 a; u16 x; u16 y; bool c; bool v; bool drop; };
struct r_a16_x16_y16_drop { u16 a; u16 x; u16 y; bool drop; };
struct r_a16_x16_y16_v { u16 a; u16 x; u16 y; bool v; };
struct r_a16_x16_y16_z { u16 a; u16 x; u16 y; bool z; };
struct r_a16_x16_y8 { u16 a; u16 x; u8 y; };
struct r_a16_x16_z_drop { u16 a; u16 x; bool z; bool drop; };
struct r_a16_x8 { u16 a; u8 x; };
struct r_a16_x8_y16 { u16 a; u8 x; u16 y; };
struct r_a16_x8_y16_v { u16 a; u8 x; u16 y; bool v; };
struct r_a16_x8_y16_z { u16 a; u8 x; u16 y; bool z; };
struct r_a16_x8_y8 { u16 a; u8 x; u8 y; };
struct r_a16_y16 { u16 a; u16 y; };
struct r_a16_y16_c { u16 a; u16 y; bool c; };
struct r_a16_y16_c_v { u16 a; u16 y; bool c; bool v; };
struct r_a16_y16_v { u16 a; u16 y; bool v; };
struct r_a16_y16_z { u16 a; u16 y; bool z; };
struct r_a16_y8 { u16 a; u8 y; };
struct r_a16_y8_c { u16 a; u8 y; bool c; };
struct r_a16_y8_drop { u16 a; u8 y; bool drop; };
struct r_a16_y8_v { u16 a; u8 y; bool v; };
struct r_a16_y8_z { u16 a; u8 y; bool z; };
struct r_a16_z { u16 a; bool z; };
struct r_a8_c { u8 a; bool c; };
struct r_a8_c_v { u8 a; bool c; bool v; };
struct r_a8_drop { u8 a; bool drop; };
struct r_a8_v { u8 a; bool v; };
struct r_a8_x16 { u8 a; u16 x; };
struct r_a8_x16_c { u8 a; u16 x; bool c; };
struct r_a8_x16_y16 { u8 a; u16 x; u16 y; };
struct r_a8_x16_y16_c { u8 a; u16 x; u16 y; bool c; };
struct r_a8_x16_y16_v { u8 a; u16 x; u16 y; bool v; };
struct r_a8_x8 { u8 a; u8 x; };
struct r_a8_x8_y8 { u8 a; u8 x; u8 y; };
struct r_a8_y16 { u8 a; u16 y; };
struct r_a8_y16_c { u8 a; u16 y; bool c; };
struct r_a8_y16_v { u8 a; u16 y; bool v; };
struct r_a8_y8 { u8 a; u8 y; };
struct r_a8_y8_z { u8 a; u8 y; bool z; };
struct r_c_v { bool c; bool v; };
struct r_stack20_stack21_stack22_stack23_stack4 { u8 stack20; u8 stack21; u8 stack22; u8 stack23; u8 stack4; };
struct r_stack3_stack4_stack5_stack6_stack7 { u8 stack3; u8 stack4; u8 stack5; u8 stack6; u16 stack7; };
struct r_x16_c { u16 x; bool c; };
struct r_x16_c_drop { u16 x; bool c; bool drop; };
struct r_x16_c_v { u16 x; bool c; bool v; };
struct r_x16_drop { u16 x; bool drop; };
struct r_x16_v { u16 x; bool v; };
struct r_x16_y16 { u16 x; u16 y; };
struct r_x16_y16_c { u16 x; u16 y; bool c; };
struct r_x16_y16_v { u16 x; u16 y; bool v; };
struct r_x16_y8 { u16 x; u8 y; };
struct r_x16_y8_v { u16 x; u8 y; bool v; };
struct r_x16_z { u16 x; bool z; };
struct r_x8_y16 { u8 x; u16 y; };
struct r_x8_y16_z { u8 x; u16 y; bool z; };
struct r_x8_y8 { u8 x; u8 y; };
struct r_y16_c { u16 y; bool c; };
struct r_y16_c_v { u16 y; bool c; bool v; };
struct r_y16_drop { u16 y; bool drop; };
struct r_y16_v { u16 y; bool v; };
struct r_y16_z { u16 y; bool z; };
struct r_y8_c { u8 y; bool c; };
struct r_y8_c_drop { u8 y; bool c; bool drop; };
struct r_y8_drop { u8 y; bool drop; };
struct r_y8_stack10_stack11_stack12_stack13_stack14_stack15_stack16_stack17_stack18_stack19_stack4_stack5_stack7_stack9 { u8 y; u8 stack10; u8 stack11; u8 stack12; u8 stack13; u8 stack14; u8 stack15; u8 stack16; u8 stack17; u8 stack18; u8 stack19; u8 stack4; u16 stack5; u16 stack7; u8 stack9; };

/* Where a routine lies in its bank, for the pointers the game keeps. */
#define at_EnemyDefeatBegin 0x0AFDu
#define at_EnemyDefeatVanish 0x0B50u
#define at_EnemyDefeatSparks VER(0x0B8Bu, 0x0B8Cu)
#define at_EffectFadeUpdate VER(0x274Cu, 0x2729u)
#define at_ActorShadowUpdate VER(0x311Du, 0x30FAu)
#define at_ActorShadowMove VER(0x3182u, 0x315Fu)
#define at_ActorFlashUpdate VER(0x3197u, 0x3174u)
#define at_ActorCarriedUpdate VER(0x31D4u, 0x31B1u)
#define at_EnemyMayGoOn VER(0x34B9u, 0x3496u)
#define at_EnemyUpdate VER(0x34D8u, 0x34B5u)
#define at_EnemyStepUntilStrike VER(0x36B8u, 0x3695u)
#define at_ActorMoveWhole VER(0x36BCu, 0x3699u)
#define at_EnemyStepUntilLanded VER(0x3766u, 0x3743u)
#define at_EnemyBurstUpdate VER(0x3ADBu, 0x3AB8u)
#define at_EnemyBurstWipeUpdate VER(0x3C78u, 0x3C55u)
#define at_ActorMarkHitOnHero VER(0x3CABu, 0x3C88u)
#define at_ActorHelperFarUpdate VER(0x3D34u, 0x3D11u)
#if !JP
#define at_EnemyThrowerStartFirstLook 0x3D48u
#endif
#define at_EnemyThrowerStart VER(0x3D4Bu, 0x3D25u)
#define at_EnemyThrowerChooseMove VER(0x3D5Au, 0x3D34u)
#define at_EnemyThrowerChooseAttack VER(0x3D8Cu, 0x3D66u)
#define at_EnemyThrowerStandbyUpdate VER(0x3E27u, 0x3E01u)
#define at_EnemyThrowerThrow VER(0x3E7Fu, 0x3E59u)
#define at_EnemyThrownUpdate VER(0x3ED6u, 0x3EB0u)
#define at_ActorMoveFree VER(0x3F4Cu, 0x3F26u)
#if !JP
#define at_EnemyTwoPartStartFirstLook 0x3F78u
#endif
#define at_EnemyTwoPartStart VER(0x3F7Bu, 0x3F52u)
#define at_EnemyTwoPartChooseMove VER(0x3F93u, 0x3F6Au)
#define at_EnemyTwoPartChooseAttack VER(0x3FD9u, 0x3FB0u)
#define at_EnemyTwoPartLookUpStruck VER(0x4083u, 0x405Au)
#define at_EnemyTwoPartNothing VER(0x4090u, 0x4067u)
#define at_EnemySecondPartUpdate VER(0x4091u, 0x4068u)
#define at_EnemyRiderPartFollow VER(0x4143u, 0x4117u)
#define at_EnemyShineUpdate VER(0x415Du, 0x4131u)
#define at_EnemyPulseUpdate VER(0x41A0u, 0x4174u)
#if JP
#define at_EnemyPulseSecondUpdate 0x41CCu
#endif
#if !JP
#define at_EnemyRiderStartMarked 0x41F8u
#endif
#define at_EnemyRiderStart VER(0x41FBu, 0x4224u)
#define at_EnemyRiderChooseMove VER(0x4213u, 0x423Cu)
#define at_EnemyRiderChooseAttack VER(0x4235u, 0x425Eu)
#define at_EnemyRiderHitScript VER(0x42D3u, 0x42FCu)
#define at_EnemyRiderNothing VER(0x42E0u, 0x4309u)
#if !JP
#define at_EnemyRecolourStartMarked 0x42E1u
#endif
#define at_EnemyRecolourStart VER(0x42E4u, 0x430Au)
#define at_EnemyRecolourChooseMove VER(0x42E8u, 0x430Eu)
#define at_EnemyRecolourChooseAttack VER(0x4341u, 0x4367u)
#define at_EnemyRecolourNothing VER(0x4412u, 0x4438u)
#define at_EnemyRecolourNearEnough VER(0x4413u, 0x4439u)
#define at_EnemyRecolourChange VER(0x4437u, 0x445Du)
#define at_EnemyRecolourChangeDone VER(0x4467u, 0x448Du)
#define at_EnemyRecolourChangeBack VER(0x4477u, 0x449Du)
#define at_EnemyRecolourGlide VER(0x44A2u, 0x44C8u)
#define at_EnemyRootedUpdate VER(0x44A8u, 0x44CEu)
#define at_EnemyArmUpdate VER(0x4AFBu, 0x4B1Fu)
#define at_EnemyBallUpdate VER(0x4F7Du, 0x4FA1u)
#define at_EnemyBallBounce VER(0x507Du, 0x50A1u)
#define at_EnemyRootedGlowUpdate VER(0x50BAu, 0x50DEu)
#if !JP
#define at_EnemyPouncerStartMarked 0x5150u
#endif
#define at_EnemyPouncerStart VER(0x5153u, 0x5174u)
#define at_EnemyPouncerChooseMove VER(0x5193u, 0x51B4u)
#define at_EnemyPouncerChooseAttack VER(0x51CDu, 0x51EEu)
#define at_EnemyPouncerHitScript VER(0x526Au, 0x528Bu)
#define at_EnemyPouncerNothing VER(0x5277u, 0x5298u)
#define at_EnemyPouncerLeap VER(0x5278u, 0x5299u)
#define at_EnemyPouncerOutOfSight VER(0x52B0u, 0x52D1u)
#define at_EnemyPouncerPin VER(0x52B7u, 0x52D8u)
#define at_EnemyPouncerMarkBothHit VER(0x52F0u, 0x5311u)
#define at_EnemySideBossLetGo VER(0x5329u, 0x534Au)
#define at_EnemySidePartUpdate VER(0x5354u, 0x5375u)
#define at_EnemySidePartMove VER(0x539Fu, 0x53BDu)
#if !JP
#define at_EnemyFallerStartMarked 0x53F1u
#endif
#define at_EnemyFallerStart VER(0x53F4u, 0x540Fu)
#define at_EnemyFallerChooseMove VER(0x540Cu, 0x5427u)
#define at_EnemyFallerChooseAttack VER(0x542Eu, 0x5449u)
#define at_EnemyFallerHurtScript VER(0x556Du, 0x5588u)
#define at_EnemyFallerNothing VER(0x5571u, 0x558Cu)
#define at_EnemyFallerDie VER(0x5572u, 0x558Du)
#define at_EnemyFallerDeathFlash VER(0x5576u, 0x5591u)
#define at_EnemyFallerWake VER(0x5586u, 0x55A1u)
#define at_EnemyFallerCatch VER(0x55A2u, 0x55BDu)
#define at_EnemyFallerThrow VER(0x55E3u, 0x55FEu)
#define at_EnemyFallerAim VER(0x560Bu, 0x5626u)
#define at_EnemyFallerBounce VER(0x5612u, 0x562Du)
#define at_EnemyFallerChase VER(0x5663u, 0x567Eu)
#define at_EnemyFallerLanded VER(0x56C3u, 0x56DEu)
#if !JP
#define at_EnemyChainArmsStartMarked 0x56DBu
#endif
#define at_EnemyChainArmsStart VER(0x56DEu, 0x56F6u)
#define at_EnemyChainArmsBodyUpdate VER(0x5775u, 0x578Du)
#define at_EnemyChainArmsEndUpdate VER(0x59DDu, 0x59F5u)
#define at_EnemyChainArmGrow VER(0x59F7u, 0x5A0Fu)
#define at_EnemyChainArmFold VER(0x5A41u, 0x5A59u)
#define at_EnemyChainArmFoldStep VER(0x5A66u, 0x5A7Eu)
#define at_EnemyChainArmAway VER(0x5ACFu, 0x5AE7u)
#define at_EnemyChainArmWave VER(0x5AFCu, 0x5B14u)
#define at_EnemyChainArmWaveWait VER(0x5B0Eu, 0x5B26u)
#define at_EnemyChainArmWaveMove VER(0x5B10u, 0x5B28u)
#define at_EnemyChainArmEnd VER(0x5B74u, 0x5B8Cu)
#define at_EnemyChainArmStrike VER(0x5B86u, 0x5B9Eu)
#define at_EnemyChainArmStrikeUpdate VER(0x5C06u, 0x5C1Eu)
#define at_EnemyChainArmStrikeMove VER(0x5C0Bu, 0x5C23u)
#define at_EnemyChainArmReturn VER(0x5C61u, 0x5C79u)
#define at_EnemyChainArmReturnWait VER(0x5C70u, 0x5C88u)
#define at_EnemyChainArmReturnMove VER(0x5C80u, 0x5C98u)
#define at_EnemyChainArmHang VER(0x5CC8u, 0x5CE0u)
#define at_EnemyChainArmHangWait VER(0x5CD7u, 0x5CEFu)
#define at_EnemyChainArmHangMove VER(0x5CD9u, 0x5CF1u)
#define at_EnemyCatcherDeathStart VER(0x5FE0u, 0x5FF8u)
#define at_EnemyCatcherDeathEvent VER(0x5FF1u, 0x6009u)
#define at_EnemyCatcherDeathVanish VER(0x600Fu, 0x6028u)
#define at_EnemyCatcherDeathEnd VER(0x602Du, 0x6046u)
#if !JP
#define at_EnemyCatcherStartMarked 0x603Bu
#endif
#define at_EnemyCatcherStart VER(0x603Eu, 0x6054u)
#define at_EnemyCatcherChooseMove VER(0x604Bu, 0x6061u)
#define at_EnemyCatcherChooseAttack VER(0x60BBu, 0x60D1u)
#define at_EnemyCatcherHurtScript VER(0x6175u, 0x618Bu)
#define at_EnemyCatcherCleanUp VER(0x617Fu, 0x6195u)
#define at_EnemyCatcherSetWeapon VER(0x6183u, 0x6199u)
#define at_EnemyCatcherReady VER(0x619Au, 0x61B0u)
#define at_EnemyCatcherRandomWay VER(0x61B1u, 0x61C7u)
#define at_EnemyCatcherCatch VER(0x61D0u, 0x61E6u)
#define at_EnemyCatcherHideHeld VER(0x620Du, 0x6223u)
#define at_EnemyCatcherSpit VER(0x6242u, 0x6258u)
#define at_EnemyCatcherFree VER(0x6273u, 0x6289u)
#define at_EnemyCatcherLoadValues VER(0x6292u, 0x62A8u)
#define at_EnemyCatcherColours VER(0x629Cu, 0x62B2u)
#define at_EnemyOrbitStart VER(0x62B8u, 0x62CEu)
#define at_EnemyOrbitChooseMove VER(0x62C2u, 0x62D8u)
#define at_EnemyOrbitChooseAttack VER(0x630Fu, 0x6325u)
#define at_EnemyOrbitNothing VER(0x63ABu, 0x63C1u)
#define at_EnemyOrbitChase VER(0x63ACu, 0x63C2u)
#define at_EnemyOrbitMakeParts VER(0x63D4u, 0x63EAu)
#define at_EnemyOrbitPartUpdate VER(0x641Du, 0x6433u)
#define at_EnemySkimmerStart VER(0x6501u, 0x6517u)
#define at_EnemySkimmerChooseMove VER(0x6520u, 0x6536u)
#define at_EnemySkimmerChooseAttack VER(0x654Bu, 0x6561u)
#define at_EnemySkimmerNothing VER(0x65DCu, 0x65F2u)
#define at_EnemySkimmerPlainColours VER(0x65DDu, 0x65F3u)
#define at_EnemySkimmerFly VER(0x65E7u, 0x65FDu)
#define at_EnemySkimmerModeColours VER(0x65EDu, 0x6603u)
#define at_EnemySkimmerGroundUpdate VER(0x6610u, 0x6626u)
#if !JP
#define at_EnemyLeaperStartMarked 0x66A0u
#endif
#define at_EnemyLeaperStart VER(0x66A3u, 0x66B6u)
#define at_EnemyLeaperChooseMove VER(0x66D9u, 0x66ECu)
#define at_EnemyLeaperChooseAttack VER(0x675Au, 0x676Du)
#define at_EnemyLeaperNothing VER(0x67ADu, 0x67C0u)
#define at_EnemyLeaperTurnColours VER(0x67AEu, 0x67C1u)
#define at_EnemyLeaperLeap VER(0x67D1u, 0x67E4u)
#define at_EnemyLeaperStand VER(0x68FBu, 0x690Eu)
#define at_EnemyLeaperFly VER(0x69B9u, 0x69CCu)
#define at_EnemyLeaperLanded VER(0x69F7u, 0x6A0Au)
#define at_EnemyLeaperSideUpdate VER(0x6A11u, 0x6A24u)
#define at_EnemyLeaperSideMove VER(0x6A98u, 0x6AA8u)
#define at_EnemyGrabberStart VER(0x6B1Bu, 0x6B2Bu)
#define at_EnemyGrabberChooseMove VER(0x6B33u, 0x6B43u)
#define at_EnemyGrabberChooseAttack VER(0x6B63u, 0x6B73u)
#define at_EnemyGrabberNothing VER(0x6BADu, 0x6BBDu)
#define at_EnemyGrabberShoot VER(0x6BAEu, 0x6BBEu)
#define at_EnemyGrabberMakePuff VER(0x6BFFu, 0x6C0Fu)
#define at_EnemyGrabberLift VER(0x6C35u, 0x6C45u)
#define at_EnemyGrabberDrop VER(0x6C77u, 0x6C87u)
#define at_EnemyGrabberPuffUpdate VER(0x6C9Fu, 0x6CAFu)
#define at_EnemyGrabberRise VER(0x6CCBu, 0x6CDBu)
#define at_EnemyGrabberIsHigh VER(0x6CD9u, 0x6CE9u)
#define at_EnemyGrabberChase VER(0x6CE0u, 0x6CF0u)
#define at_EnemyGrabberFlyByHero VER(0x6D2Fu, 0x6D3Fu)
#define at_EnemyGrabberShotUpdate VER(0x6D6Fu, 0x6D7Fu)
#define at_EnemyPhantomStart VER(0x6DE7u, 0x6DF7u)
#define at_EnemyPhantomChooseMove VER(0x6DFBu, 0x6E0Bu)
#define at_EnemyPhantomChooseAttack VER(0x6E82u, 0x6E92u)
#define at_EnemyPhantomThirdScript VER(0x6EBAu, 0x6ECAu)
#define at_EnemyPhantomNothing VER(0x6ECAu, 0x6EDAu)
#define at_EnemyPhantomBlendOn VER(0x6ECBu, 0x6EDBu)
#define at_EnemyPhantomBlendOff VER(0x6EEBu, 0x6EFBu)
#define at_EnemyPhantomColoursAway VER(0x6F05u, 0x6F15u)
#define at_EnemyPhantomColoursOther VER(0x6F2Eu, 0x6F3Eu)
#define at_EnemyPhantomColoursFirst VER(0x6F68u, 0x6F78u)
#define at_EnemyPhantomPartUpdate VER(0x6F9Cu, 0x6FACu)
#define at_EnemyMarksmanStart VER(0x70B3u, 0x70C3u)
#define at_EnemyMarksmanChooseMove VER(0x70C5u, 0x70D5u)
#define at_EnemyMarksmanChooseAttack VER(0x7110u, 0x7120u)
#define at_EnemyMarksmanNothing VER(0x7272u, 0x7282u)
#define at_EnemyMarksmanShotColours VER(0x7273u, 0x7283u)
#define at_EnemyMarksmanEndStart VER(0x727Du, 0x728Du)
#define at_EnemyMarksmanEndBursts VER(0x72C1u, 0x72D1u)
#define at_EnemyMarksmanEndLast VER(0x72FFu, 0x7310u)
#define at_EnemyMarksmanGoToRow VER(0x734Bu, 0x735Cu)
#define at_EnemyMarksmanIsNear VER(0x7388u, 0x7399u)
#define at_EnemyMarksmanFly VER(0x73A7u, 0x73B8u)
#define at_EnemyMarksmanWaveStart VER(0x73ADu, 0x73BEu)
#define at_EnemyMarksmanWaveFly VER(0x73B7u, 0x73C8u)
#define at_EnemyMarksmanShoot VER(0x73E6u, 0x73F7u)
#define at_EnemyMarksmanShotUpdate VER(0x7456u, 0x7467u)
#if !JP
#define at_EnemyHolderStartMarked 0x74F9u
#endif
#define at_EnemyHolderStart VER(0x74FCu, 0x750Au)
#define at_EnemyHolderChooseStep VER(0x7605u, 0x7613u)
#define at_EnemyHolderChooseMove VER(0x7661u, 0x766Fu)
#define at_EnemyHolderLookUpTurn VER(0x76D1u, 0x76DFu)
#define at_EnemyHolderCatch VER(0x76E3u, 0x76F1u)
#define at_EnemyHolderSwayDown VER(0x7716u, 0x7724u)
#define at_EnemyHolderSwayUp VER(0x772Au, 0x7738u)
#define at_EnemyTrailUpdate VER(0x77A7u, 0x77B5u)
#define at_EnemyTrailTurningUpdate VER(0x77BFu, 0x77CDu)
#define at_EnemyTrailMove VER(0x7938u, 0x7940u)
#define at_EnemyHolderLetGo VER(0x7A29u, 0x7A31u)
#define at_EnemyHolderDeathStart VER(0x7A56u, 0x7A5Eu)
#define at_EnemyHolderDeathFlash VER(0x7A6Bu, 0x7A73u)
#define at_EnemyHolderDeathBurst VER(0x7A82u, 0x7A8Au)
#define at_EnemyHolderDeathVanish VER(0x7AAAu, 0x7AB2u)
#define at_EnemyHolderDeathReward VER(0x7ABDu, 0x7AC5u)
#define at_EnemyHolderDeathMessage VER(0x7AD0u, 0x7AD8u)
#define at_EnemyWallUpdate VER(0x7AF4u, 0x7AFDu)
#define at_EnemyWallLeftEyeUpdate VER(0x7EC3u, 0x7ECAu)
#define at_EnemyWallRightEyeUpdate VER(0x8009u, 0x800Du)
#define at_EnemyWallLeftPupilUpdate VER(0x8138u, 0x8139u)
#define at_EnemyWallRightPupilUpdate VER(0x821Bu, 0x8219u)
#define at_EnemyWallLeftLidUpdate VER(0x8374u, 0x836Fu)
#define at_EnemyWallRightLidUpdate VER(0x83D8u, 0x83D0u)
#define at_EnemyZoomBossUpdate VER(0x8455u, 0x844Au)
#define at_EnemyZoomFollowerUpdate VER(0x8883u, 0x8879u)
#define at_EnemyMissileUpdate VER(0x89D1u, 0x89C7u)
#define at_EffectGlowUpdate VER(0x8A91u, 0x8A87u)
#define at_HoverStart VER(0x8AFCu, 0x8AF2u)
#define at_HoverChooseMove VER(0x8B31u, 0x8B27u)
#define at_HoverChooseAttack VER(0x8C20u, 0x8C16u)
#define at_HoverNothing VER(0x8CFAu, 0x8CF0u)
#define at_HoverBob VER(0x8CFBu, 0x8CF1u)
#define at_HoverChase VER(0x8D29u, 0x8D1Fu)
#define at_HoverAimAcross VER(0x8D42u, 0x8D38u)
#define at_HoverAimDown VER(0x8D62u, 0x8D58u)
#define at_HoverDrift VER(0x8D82u, 0x8D78u)
#define at_HoverFarAcross VER(0x8D89u, 0x8D7Fu)
#define at_HoverFarDown VER(0x8DA5u, 0x8D9Bu)
#define at_HoverFarEither VER(0x8DC1u, 0x8DB7u)
#define at_HoverBodyUpdate VER(0x8DCAu, 0x8DC0u)
#define at_HoverBodyMove VER(0x8E1Au, 0x8E10u)
#define at_HoverShadowUpdate VER(0x8E38u, 0x8E2Eu)
#define at_HoverShadowMove VER(0x8E92u, 0x8E88u)
#define at_ActorSetupFightPicture VER(0x8F20u, 0x8F16u)
#define at_FlyerUpdate VER(0x8F33u, 0x8F29u)
#define at_FlyerMoveCurve VER(0x8FEDu, 0x8FE0u)
#define at_FlyerMoveClimb VER(0x9158u, 0x914Bu)
#define at_FlyerMoveStraight VER(0x9224u, 0x9217u)
#define at_EffectColourRunUpdate VER(0x986Du, 0x9862u)
#define at_MagicMoveOnTarget VER(0x993Du, 0x9932u)
#define at_MagicStrikeUpdate VER(0x994Du, 0x9942u)
#define at_MagicBoltUpdate VER(0x995Du, 0x9952u)
#define at_MagicShimmerUpdate VER(0x996Du, 0x9962u)
#define at_MagicPlainUpdate VER(0x997Du, 0x9972u)
#define at_MagicColourUpdate VER(0x998Du, 0x9982u)
#define at_MagicPullUpdate VER(0x999Du, 0x9992u)
#define at_MagicHoldUpdate VER(0x99ADu, 0x99A2u)
#define at_MagicDropUpdate VER(0x99BDu, 0x99B2u)
#define at_MagicBoltMove VER(0x9C20u, 0x9C15u)
#define at_MagicShimmerColours VER(0x9C93u, 0x9C88u)
#if !JP
#define at_EnemyPulseOtherUpdate 0xD3F9u
#endif

/* Jump tables and jumps through a pointer: the index (or pointer) picks the routine. */
void EffectPartCloseJump(u16 ptr, u16 x, u16 y);
u16 EffectPartStepJump(u16 ptr, u16 x);
u16 EnemyDefeatOwnRoutineJump(u16 ptr, u16 x);
bool ActorStateRoutineJump(u16 ptr, u16 x, u16 y);
void ActorMovementJump(u16 ptr, u16 x);
void ActorSetupRoutineJump(u16 ptr);
bool EnemyDeathOwnStateJump(u16 ptr, bool c);
void EnemyKindStartJump(u16 ptr, u16 x);
u16 EnemyKindMoveJump(u16 ptr, u16 x);
struct r_a16_c EnemyKindAttackJump(u16 ptr, u16 x);
void EnemyKindStruckJump(u16 ptr, u16 x);
struct r_a16_c EnemyStepRoutineJump(u16 ptr, u16 x);
void EnemyCommandCallJump(u16 ptr, u16 x);
struct r_a16_y8 TextPageTurnFlightStepTable(u16 index, u16 a, u8 y);
struct r_a16_y8 WindowCloseFlightStepTable(u16 index, u16 a, u8 y);
u8 WindowOpenFlightStepTable(u16 index, u8 y);
struct r_a16_y8 TextPageTurnStepTable(u16 index, u16 a, u16 y);
struct r_a16_y8 WindowOpenStepTable(u16 index, u8 y);
struct r_a16_y8 WindowCloseStepTable(u16 index, u16 a, u16 y);
struct r_a16_y8 TextOrderTable(u16 index, u16 a, u16 y);
u16 WindowFlightTileFlipTable(u16 index, u16 a, u16 y);
struct r_a16_y8 TextPrintStepTable(u16 index, u16 a, u16 y, bool c);
u16 TextCodeTable(u16 index, u16 y, u8 db);
struct r_a16_y8 ChoiceStepTable(u16 index, u16 a, u8 y);
#if JP
u16 TextTakeKanaTable(u16 index, u16 y);
#endif
#if JP
struct r_a16_x16_y16 TextJoinKanaTable(u16 index, u16 y);
#endif
u16 WindowPieceTable(u16 index, u16 y);
u16 MenuOpenScreenTable(u16 index);
u16 MenuButtonTable(u16 index, u16 y);
u16 MenuNoButtonTable(u16 index, u16 y);
u16 StatusItemEffectTable(u16 index, u16 a, u16 y);
#if JP
void EnemyChestTrapTable(u16 index, u16 y);
#endif
struct r_a16_x8_y16 RingMotionTable(u16 index, u16 a, u8 x, u16 y);
struct r_a16_y8_drop RingPressTable(u16 index, u16 a, u8 y);
struct r_a16_y8 ExchangePicksTable(u16 index, u16 a, u8 y);
struct r_a16_y8 ShopTradeTable(u16 index);
struct r_a16_y16 ActorScriptCommandTable(u16 index, u16 a, u16 x, u16 y, bool v);
void EffectColoursChangeTable(u16 index, u16 x, u16 y);
void EffectBlendChangeTable(u16 index, u16 x, u16 y);
void EffectDoorOpenTable(u16 index, u16 y);
void ScreenSendTilesFightTable(u16 index);
void ScreenSendTilesBossTable(u16 index);
void ScreenSendTilesPeaceTable(u16 index);
void EventWaitTable(u16 index, u8 a, u8 y);
void EventOrderTable(u16 index, u16 a, u8 x, u8 y);
struct r_x16_y16 AnimationCommandTable(u16 index, u16 x, u16 y);
u8 ActorSetupCommandTable(u16 index, u8 x);
bool EffectFadeSetStateTable(u16 index);
bool EffectFadeColorStateTable(u16 index);
bool ActorShadowStateTable(u16 index);
bool ActorFlashStateTable(u16 index);
bool ActorCarriedStateTable(u16 index);
bool EnemyStateTable(u16 index);
struct r_x16_y16 EnemyCommandTable(u16 index, u16 x, u16 y);
bool EnemyBurstStateTable(u16 index);
bool EnemyBurstWipeStateTable(u16 index);
struct r_a16_c EnemyThrowerAttackTable(u16 index);
bool EnemyThrowerStandbyStateTable(u16 index);
bool EnemyThrownStateTable(u16 index);
bool EnemySecondPartStateTable(u16 index);
bool EnemyShineStateTable(u16 index);
bool EnemyPulseStateTable(u16 index);
#if JP
bool EnemyPulseSecondStateTable(u16 index);
#endif
bool EnemyRootedStateTable(u16 index, u16 y);
bool EnemyArmStateTable(u16 index, u16 y);
bool EnemyBallStateTable(u16 index);
bool EnemyRootedGlowStateTable(u16 index);
u16 EnemyPouncerMoveTable(u16 index);
struct r_a16_c EnemyPouncerAttackTable(u16 index, bool c);
bool EnemySidePartStateTable(u16 index);
struct r_a16_c EnemyFallerAttackTable(u16 index);
bool EnemyChainArmsEndStateTable(u16 index, u16 x);
u16 EnemyCatcherMoveTable(u16 index);
struct r_a16_c EnemyCatcherAttackTable(u16 index);
bool EnemyOrbitPartStateTable(u16 index);
struct r_a16_c EnemySkimmerAttackTable(u16 index);
bool EnemySkimmerGroundStateTable(u16 index);
u16 EnemyLeaperMoveTable(u16 index);
struct r_a16_c EnemyLeaperAttackTable(u16 index);
void EnemyLeaperAimTable(u16 index);
void EnemyLeaperStandTable(u16 index);
bool EnemyLeaperSideStateTable(u16 index);
bool EnemyGrabberPuffStateTable(u16 index);
bool EnemyGrabberShotStateTable(u16 index);
bool EnemyPhantomPartStateTable(u16 index);
void EnemyPhantomColourStepTable(u16 index);
struct r_a16_c EnemyMarksmanAttackTable(u16 index, u16 y);
bool EnemyMarksmanShotStateTable(u16 index);
bool EnemyTrailStateTable(u16 index);
bool EnemyTrailTurningStateTable(u16 index);
bool EnemyWallStateTable(u16 index);
u16 EnemyWallTurnTable(u16 index, u8 y);
u16 EnemyWallTurnFormTable(u16 index, u8 y);
bool EnemyWallLeftEyeStateTable(u16 index);
bool EnemyWallRightEyeStateTable(u16 index);
bool EnemyWallLeftPupilStateTable(u16 index, u16 y);
bool EnemyWallRightPupilStateTable(u16 index, u16 y);
bool EnemyWallLeftLidStateTable(u16 index);
bool EnemyWallRightLidStateTable(u16 index);
bool EnemyZoomBossStateTable(u16 index);
void EnemyZoomBossSizeTable(u16 index);
bool EnemyZoomFollowerStateTable(u16 index);
void EnemyZoomDirectionTable(u16 index);
bool EnemyMissileStateTable(u16 index);
bool EffectGlowStateTable(u16 index);
u16 HoverMoveTable(u16 index);
struct r_a16_c HoverAttackTable(u16 index);
bool HoverBodyStateTable(u16 index);
bool HoverShadowStateTable(u16 index);
bool FlyerStateTable(u16 index);
void FlyerSpellTable(u16 index, u16 y);
bool EffectColourRunStateTable(u16 index);
bool MagicStrikeStateTable(u16 index);
bool MagicBoltStateTable(u16 index);
bool MagicShimmerStateTable(u16 index);
bool MagicPlainStateTable(u16 index);
bool MagicColourStateTable(u16 index);
bool MagicPullStateTable(u16 index);
bool MagicHoldStateTable(u16 index, bool c);
bool MagicDropStateTable(u16 index);
#if !JP
bool EnemyPulseOtherStateTable(u16 index);
#endif
void EnemyWallRightEyeOrderTable(u16 index, u16 y);
void EnemyWallLeftEyeOrderTable(u16 index, u8 x, u16 y);
u16 MenuShowNamingTable(u16 index);
u16 SaveSideTextTable(u16 index, u16 x);
u16 StatusFigureTable(u16 index);
#if !JP
void StatusChestTrapTable(u16 index, u16 y);
#endif
u16 MagicSpellEffectTable(u16 index, u16 a, u16 y);
u16 MagicLunarEffectTable(u16 index, u16 a);
struct r_a16_y8 TextRollStepTable(u16 index, u16 a, u8 y);
struct r_a16_y16_c TextRollOrderTable(u16 index, u16 a, u16 y);
u16 RingListTable(u16 index, u16 y);
void RingCaptionNumbersTable(u16 index);
u16 EffectSparkStepTable(u16 index, u16 x, u16 y);
void RingRefuseTable(u16 index, u16 x);
u16 TitlePadPort1Table(u16 index);
u16 TitlePadPort2Table(u16 index);

/* Routines. */
void TextDoorInit(u16 x);
u8 TextDoorTalkFrame(u8 y);
void TextDoorScreenUpdate(void);
void MenuDoorTitleChoice(void);
void SaveDoorMenu(u16 a, u8 x);
void MenuDoorOpen(u8 a, u16 x);
void RingDoorInit(void);
void RingDoorOpen(u16 a, u16 x, u16 y);
u16 StatusDoorRandom(void);
struct r_a16_x8_y8 StatusDoorPairHit(u16 x, u16 y, u16 dp);
u8 StatusDoorPairTouch(u16 x, u16 y);
u16 StatusDoorPartyClear(u16 x);
void StatusDoorPairRelease(u16 x, u16 y);
void StatusDoorMessage(u16 a);
struct r_a16_y8 StatusDoorEffectOnActor(u16 a, u16 x);
struct r_a16_x16_y16 StatusDoorActorStruck(u8 a, u16 x, u16 y);
void StatusDoorNewGame(void);
void StatusDoorNothing(void);
struct r_a16_y16 StatusDoorActorUpdate(u16 x, u16 y);
void StatusDoorActorUpdate_a16(u16 x);
void StatusDoorActorBuild(u16 x);
void StatusDoorActorMarkUpdate(u16 x);
void EnemyDoorLoadValues(u8 a, u16 x);
void StatusDoorMapStart(u16 a);
void RingDoorEventFirst(u16 a, u16 x, u16 y);
void RingDoorEventSecond(u16 a, u16 x, u16 y);
void RingDoorEventThird(u16 a, u16 x, u16 y);
u16 RingDoorDirectAction(u8 a);
struct r_a8_x16 StatusDoorPairExtra(u16 x, u16 y);
void StatusDoorMoney(u16 a, u8 x);
void StatusDoorPartyWeapons(void);
u8 StatusDoorMessageFrame(u16 y);
void StatusDoorFightReset(void);
u8 StatusDoorWeaponValue(u16 a, u16 x, u16 y);
void StatusDoorActorCopy(u16 a, u16 x);
void StatusDoorActorSetKind(u8 a, u16 x);
void StatusDoorActorEnd(u16 x);
void StatusDoorPlayers(void);
void TitleDoorFromEvent(void);
void TextGateInit(u16 x);
u8 TextGateTalkFrame(u8 y);
void TextGateScreenUpdate(void);
void MenuGateTitleChoice(void);
void SaveGateMenu(u16 a, u8 x);
void MenuGateOpen(u8 a, u16 x);
struct r_a16_y16 TextDoorMessageFrame(u8 y);
u16 TextDoorReset(void);
void TextDoorClearAll(void);
void TitleGateFromEvent(void);
void FlightDoorTextActor(void);
void FlightDoorTextActorFrame(void);
void FlightTextActorStart(void);
void FlightTextActorFrame(void);
void SaveMenuOpen(u16 a, u8 x);
void MenuTitleChoice(void);
struct r_a16_y16 TextMessageFrame(u8 y);
u8 TextTalkFrame(u8 y);
struct r_a16_y16 TextScriptFrame(u8 y);
struct r_a16_y8 TextOrderOpenWindow(u16 y);
struct r_a16_y8 WindowFlightStart(void);
u8 WindowFlightFrameRow(void);
struct r_a16_y8 WindowFlightInside(void);
void WindowFlightPause(void);
u16 WindowFlightSideTile(u16 y);
u16 WindowFlightEmptyTile(u16 x);
u16 WindowFlightBackground(u16 y);
u16 WindowFlightFrameTiles(u16 y);
u16 WindowFlightTile(u16 x, u16 y);
u16 WindowFlightTilePlain(u16 a, u16 y);
u16 WindowFlightTileUpsideDown(u16 a, u16 y);
u16 WindowFlightTileMirrored(u16 a, u16 y);
u16 WindowFlightTileTurned(u16 a, u16 y);
u8 WindowFlightLoadColours(void);
struct r_a16_y8 TextOrderCloseWindow(u16 y);
struct r_a16_y8 WindowClearUpperHalf(u16 y);
struct r_a16_y8 WindowClearLowerHalf(u16 y);
struct r_a16_y8 WindowClearRows(u16 y);
u16 WindowClearEnd(u16 a);
u16 WindowCloseFlight(void);
struct r_a16_y8 WindowCloseShrinkRows(u16 y);
u16 WindowCloseFlatten(void);
u16 WindowCloseShrinkSides(void);
u16 WindowCloseSquare(void);
struct r_a16_y8 WindowCloseEnd(u16 a, u8 y);
struct r_a16_y8 WindowOpenStart(void);
struct r_a16_y8 WindowLoadColours(void);
u8 WindowLoadTiles(void);
struct r_a16_y8 WindowOpenSquare(void);
u16 WindowOpenGrowSides(void);
u16 WindowPullRightColumn(void);
u16 WindowPullLeftColumn(void);
struct r_a16_y8 WindowOpenFrameRows(void);
u16 WindowOpenGrowRows(void);
struct r_a16_y8 WindowOpenEnd(u8 y);
void WindowSetStripLength(void);
struct r_a16_y16 WindowLoadPlace(void);
u8 WindowLoadPalette(u16 x, u16 y);
u16 WindowMirrorByte(u16 a);
void TextInit(u16 x);
void WindowLoadSkinColours(void);
u16 TextResetSteps(void);
u16 TextKeepPlace(u16 a);
struct r_a16_y8 TextGoBackToPlace(u16 a, u8 y);
u16 TextOrderCloseMoney(u16 a);
u16 TextOrderOpenMoney(u16 a);
u16 TextTurnToMoney(u16 a);
void TextTurnReturn(void);
struct r_a16_y8 TextOrderPrintMoney(void);
u16 MenuClearForTitle(void);
void SoundLeaveTitleMenu(void);
void TextRestartAsTalk(void);
u16 TextAskScreenUpdate(u8 a);
void FlightTextActorSetUp(void);
void TextClearAll(void);
struct r_a16_y8 TextOrderLetters(u16 a, u16 y);
struct r_a16_y8 TextStepReadLine(u16 a);
struct r_a16_y8 TextStepLoadLetters(u8 y);
struct r_a16_y8 TextStepLoadMarks(u16 a, u8 y);
struct r_a16_y8 TextStepFourth(void);
struct r_a16_y8 TextStepFifth(bool c);
struct r_a16_y8 TextStepShow(void);
void TextStepShowMore(void);
struct r_a16_y8 TextShowWholeLine(void);
void TextAskWindowSend(void);
struct r_a16_y8 TextSpritesNextBlock(void);
void TextStepDone(void);
u8 TextSpritesCutBlock(void);
struct r_x16_y8 TextSpritesCopyTiles(u16 x, u16 y);
void TextSpritesReadOn(void);
void TextNextStep(void);
struct r_a16_y8 TextPageDone(u16 a, u8 y);
struct r_a16_y8 TextPageTurn(u16 y);
struct r_a16_y8 TextSpritesReport(u8 y);
struct r_a16_y8 TextSpritesPlace(u8 y);
#if JP
struct r_a16_y16 TextShowNextKana(u16 y);
#endif
struct r_a16_y16 TextShowNextChar(u16 y);
struct r_a16_y16 TextCountChar(u16 a, u16 y);
u16 TextNextLine(void);
void TextCountDone(void);
struct r_a16_y16 TextPutTiles(u16 a, u16 y);
#if JP
u16 TextTakeKana(u16 y);
#endif
#if JP
u16 TextTakeKanaFirst(void);
#endif
#if JP
u16 TextTakeKanaSecond(void);
#endif
#if JP
u16 TextTakeKanaThird(void);
#endif
#if JP
void TextTakeKanaFourth(void);
#endif
#if JP
u16 TextPutTwoColumns(void);
#endif
#if JP
u16 TextPutTileColumn(void);
#endif
#if JP
void TextReadOnTwoPairs(void);
#endif
#if JP
void TextCutColumn(u16 x);
#endif
#if JP
u16 TextFillUpperTile(u16 y);
#endif
#if JP
u16 TextFillLowerTile(u16 y);
#endif
u16 TextPrepareChar(void);
#if JP
u16 TextCopyKana(void);
#endif
#if !JP
void TextSizeChar(void);
#endif
#if !JP
u16 TextCopyChar(void);
#endif
u16 TextPrepareLine(void);
u16 TextCopyTiles(u16 x, u16 y);
u16 TextClearTile(u16 x);
struct r_a16_y8 TextFillBackground(void);
void TextFillUpperTiles(void);
struct r_a16_y8 TextFillLowerTiles(void);
struct r_a16_y8 TextFillTiles(u8 a, u16 y);
u16 TextFillTilePair(u16 y);
void WindowFindPattern(void);
#if JP
struct r_a16_y8 TextJoinKanaFirst(void);
#endif
#if JP
struct r_a16_y8 TextJoinKana(void);
#endif
#if JP
struct r_a16_x16_y16 TextJoinKanaPlain(u16 y);
#endif
#if JP
struct r_a16_x16_y16 TextJoinKanaBy2(u16 y);
#endif
#if JP
struct r_a16_x16_y16 TextJoinKanaBy4(u16 y);
#endif
#if JP
struct r_a16_x16_y16 TextJoinKanaBy6(u16 y);
#endif
#if JP
struct r_a16_x16_y16 TextJoinKanaShifted(u16 y);
#endif
#if JP
u16 TextShiftDots(u16 a);
#endif
struct r_a16_y8 TextBorderUpDown(void);
struct r_a16_y8 TextBorderSides(bool c);
#if JP
struct r_a16_y8 TextUnpackRows(void);
#endif
void TextUnpackNothing(void);
struct r_a16_y8 TextDrawLine(u8 y);
#if JP
struct r_a16_y8 TextReadLineKana(void);
#endif
#if !JP
struct r_a16_y8 TextReadLine(u16 a);
#endif
struct r_a16_x16 TextLineFull(u16 y, u16 s1, u16 s2);
u16 TextMarkEnd(u16 y);
u16 TextKeepPointer(u16 y);
#if JP
struct r_a16_x16_y16_drop TextPutRun(u16 a, u16 x, u16 y, u8 db);
#endif
#if JP
struct r_a16_x16_y16_drop TextPutSingle(u16 a, u16 x, u16 y);
#endif
struct r_a16_x16_y16_drop TextPutChar(u16 a, u16 x, u16 y);
#if !JP
u16 TextCodeEnemyName(u16 y, u8 db);
#endif
u16 TextInsertEnemyName(u16 y, u8 db);
#if !JP
u16 TextCodeThingName(u16 y, u8 db);
#endif
u16 TextInsertThingName(u16 y, u8 db);
#if !JP
u16 TextCodeSpellName(u16 y, u8 db);
#endif
u16 TextInsertSpellName(u16 y, u8 db);
#if !JP
u16 TextCodePersonName(u16 y, u8 db);
#endif
u16 TextInsertPersonName(u16 y, u8 db);
void TextCodeNothing(void);
void TextCodeChoicesClear(void);
u16 TextCodeColumnWide(u16 y, u8 db);
u16 TextCodeColumn(u16 y, u8 db);
u16 TextCodeChoice(u16 y, u8 db);
void TextCodeChoicesEnd(u16 y);
void TextSetColumn(u8 a);
#if !JP
u16 TextInsertNameWide(u16 y, u8 db);
#endif
u16 TextInsertName(u16 y, u8 db);
void TextSetSendSize(u16 a);
void TextStartPage(void);
void TextStartLine(void);
void TextPrepareMoney(void);
void TextMoneyDigits(void);
struct r_a16_y8 ChoiceRunStep(u8 y);
struct r_a16_y8 ChoiceStart(void);
struct r_a16_y8 ChoiceWait(u8 y);
void ChoiceEnd(void);
struct r_a16_y8 ChoiceReadPad(u8 y);
struct r_a16_y8 ChoiceConfirm(u16 a, u8 y, bool z);
struct r_a16_y8 ChoiceCancel(u16 a, u8 y, bool z);
struct r_a16_y8 ChoiceLeft(u16 a, u8 y, bool z);
struct r_a16_y8 ChoiceRight(u16 a, u8 y, bool z);
struct r_a16_y8 ChoiceTurnMark(void);
struct r_a16_y16 MenuSoundConfirm(void);
u16 MenuSoundCursor(void);
struct r_a16_y16 MenuSoundCancel(void);
struct r_a16_y16 MenuSoundPlay(u8 a, u8 s1);
struct r_a16_x16 WindowPutEmptyTile(void);
struct r_a16_x16 WindowPutTile(u16 x);
void TextSendAll(void);
void WindowSendMap(void);
void WindowClearMap(void);
void TextSendTiles(void);
void TextSendSpriteTiles(void);
void TextSendWindowTiles(void);
void TextSendTwoBlocks(void);
void TextSendBlock(void);
void MenuRun(u8 a, u16 x);
u16 MenuSendChanges(u16 y);
u16 MenuCursorBlink(u16 y);
u16 MenuCursorShow(void);
struct r_x16_y16 MenuCursorSprites(u16 a);
u16 MenuSpritesHideAll(void);
void MenuSendSprites(void);
void MenuFinishOpen(void);
void MenuSendBackground(void);
void MenuSendCursorTiles(void);
void MenuBackgroundBlock(u16 y);
void MenuSendGaugeTiles(void);
void MenuInterrupt(void);
#if !JP
void MenuSendColorsFor(u8 a);
#endif
void MenuSendColors(u8 s1);
#if !JP
void MenuColorsExchange(u8 a);
#endif
void TextWidenFrameTiles(void);
struct r_x16_y16 TextWidenByte(u16 x, u16 y);
void TextLoadFrameTiles(void);
void MenuDrawScreen(void);
u16 MenuDrawMap(void);
void TextMakeLabels(void);
void TextMakeHelp(void);
#if JP
void TextMakeMenuLine(void);
#endif
#if !JP
void TextMakeMenuLineUs(u16 a);
#endif
void TextLettersToTiles(void);
#if JP
void TextLetterToFourTiles(u16 x, u16 y);
#endif
#if !JP
struct r_x16_y16 TextLetterToTiles(u16 x, u16 y);
#endif
u16 TextLetterMargins(u16 x, u16 y);
u16 TextSendMenuLine(void);
void TextPlaceLabels(void);
u16 WindowDrawList(void);
u16 WindowDraw(u16 y);
u16 WindowDrawInside(u16 x);
u16 WindowSkipInside(u16 x);
#if JP
void WindowFillLetterGrid(u16 x);
#endif
u16 WindowFillInside(u16 x);
u16 WindowDrawTop(u16 x);
void WindowDrawBottom(u16 x);
u16 WindowDrawEdge(u16 a, u16 x);
void MenuSendTileMap(void);
void MenuSendVramFromC7(void);
u16 MenuSendVram(void);
u16 MenuSendVramFromBank(u8 a);
void MenuSendColorsFromC7(void);
void MenuSendColorsFromRam(void);
void MenuSendColorsFromBank(u8 a);
u16 WindowPieceTinted(u16 y);
u16 WindowPiecePad(u16 y);
u16 WindowPieceFour(u16 y);
u16 WindowPieceFive(u16 y);
u16 WindowPieceSix(u16 y);
u16 WindowPieceSeven(u16 y);
u16 WindowPieceGauge(u16 y);
u16 WindowPieceBoard(u16 y);
void WindowBoardSquare(u8 a, u16 x);
void WindowDrawPiece(u16 x, u16 y);
void MenuClearBuffers(void);
u16 MenuSendEditedRows(void);
void MenuSetVideo(void);
#if !JP
void MenuStartFor(u8 a);
#endif
void MenuStart(u8 s1);
void MenuBeginScreen(void);
u16 MenuIdleCount(u16 y);
void MenuWaitBlank(void);
void MenuFadeOut(void);
u16 MenuFadeIn(u16 y);
void MenuFindMember(void);
u16 TextHideMagicLabel(u16 y);
void TextMakeMemberName(void);
struct r_a16_y16 MenuSound(u8 a);
u8 StatusCountMana(void);
u8 SaveCountMana(u16 x);
u16 MenuOpenMagicSkill(void);
u16 MenuOpenWeaponSkill(void);
u16 MenuOpenStatus(void);
u16 MenuOpenActionGrid(void);
u16 MenuOpenNameEntry(void);
u16 MenuOpenGameSelect(void);
u16 MenuOpenLoadFile(void);
u16 MenuOpenSaveFile(void);
u16 MenuOpenSaveConfirm(void);
u16 MenuOpenWindowEdit(void);
u16 MenuOpenControllerEdit(void);
void MenuFinishOpenFar(void);
void MenuDrawScreenFar(void);
u16 MenuSpritesHideAllFar(void);
void MenuSendSpritesFar(void);
void MenuSendTileMapFar(void);
void TextMakeMenuLineFar(u16 a);
void TextSendMenuLineFar(void);
u16 MenuDrawWindowsAnew(void);
void MenuWaitBlankFar(void);
void MenuSendVramFromBankFar(u8 a);
u16 MenuSoundMoveFar(void);
u16 WindowPieceSevenFar(u16 y);
void MenuSendGaugeTilesFar(void);
void TextWidenFrameTilesFar(void);
void MenuSoundFar(u8 a);
u16 MenuButtons(u16 y);
u16 MenuButtonDo(u16 y, bool z);
u16 MenuNoButton(u16 x, u16 y);
u16 MenuColorMix(u16 y);
u16 MenuReadPads(u8 y);
u16 MenuWindowEditA(void);
u16 MenuWindowEditX(void);
u16 MenuWindowEditY(void);
u16 MenuWindowEditPart(u16 y);
void MenuWindowEditSet(void);
u16 MenuWindowEditCancel(u16 y);
u16 MenuWindowPatternNext(u16 y);
u16 MenuWindowPatternBack(u16 y);
u16 MenuWindowColorsBack(u16 y);
u16 MenuWindowColorsNext(u16 y);
u16 MenuFileCursorUp(u16 y);
void MenuFileCursorNothing(void);
u16 MenuFileCursorDown(u16 y);
u16 MenuGameSelectTake(u16 y);
u16 MenuSkillsToMagic(u16 y);
u16 MenuSkillsToWeapons(void);
u16 MenuSkillsSwitch(void);
u16 MenuSkillsTake(u16 y);
u16 MenuSkillsUp(u16 y);
u16 MenuSkillsDown(u16 y);
u16 MenuSkillsLeft(u16 y);
void MenuSkillsNothing(void);
u16 MenuSkillsRight(u16 y);
u16 SaveFileTake(u16 y);
u16 SaveFileWrite(u16 y);
u16 SaveConfirmCancel(u16 y);
u16 SaveLoadFileTake(u16 y);
void MenuStatusNextMember(void);
u16 MenuActionGridTake(u16 y);
u16 MenuActionGridUp(u16 y);
u16 MenuActionGridDown(u16 y);
u16 MenuActionGridLeft(u16 y);
u16 MenuActionGridRight(u16 y);
u16 MenuControllerCancel(u16 y);
void MenuControllerSet(void);
u16 MenuActionGridCancel(u16 y);
void MenuPlainLeave(void);
u16 MenuLoadFileCancel(void);
u16 MenuControllerHoldA(u16 y);
u16 MenuControllerHoldB(u16 y);
u16 MenuControllerHoldX(u16 y);
u16 MenuControllerHoldY(u16 y);
u16 MenuControllerHoldButton(u8 a, u16 y);
void MenuControllerNothing(void);
u16 MenuControllerRelease(u16 y);
u16 MenuControllerShoulder(u16 y);
struct r_y16_drop MenuControllerTurn(u16 y);
void MenuSkillsLeave(void);
u16 MenuNameAddLetter(u16 y);
void MenuNameNothing(void);
u16 MenuNameSelect(u16 y);
u16 MenuNameY(u16 y);
u16 MenuNameRubOut(u16 y);
void MenuNameRubOutNothing(void);
u16 MenuNameDone(u16 y);
u16 MenuNameLeftOrUp(void);
#if JP
u16 MenuNameDown(void);
#endif
#if JP
u16 MenuNameFrameToLine(u8 a);
#endif
#if JP
u16 MenuNameLeft(void);
#endif
u16 MenuNameRight(void);
u16 MenuNameFrameToColumn(u8 a);
void MenuNameNoButton(void);
void MenuNameRepeatPause(void);
bool MenuPadSameAsBefore(void);
u16 MenuPadOffset(void);
u16 MenuButtonTablePlace(void);
void MenuButtonNothing(void);
u16 StatusGateRandom(void);
struct r_a16_x8_y8 StatusGateSpellCast(u16 x, u16 y, u16 dp);
u8 StatusGateSpellLand(u16 x, u16 y);
u16 StatusGatePartyClear(u16 x);
void StatusGateChestSpring(u16 x, u16 y);
void StatusGateMessage(u16 a);
struct r_a16_y8 StatusGateItemUse(u16 a, u16 x);
struct r_a16_x16_y16 StatusGateActorTurn(u8 a, u16 x, u16 y);
void StatusGateNewGame(void);
void StatusGateNothing(void);
struct r_a16_y16 StatusGateActorUpdate(u16 x, u16 y);
void StatusGateActorUpdate_a16(u16 x);
void StatusGateActorBuild(u16 x);
void StatusGateActorMarkUpdate(u16 x);
void StatusGateEnemySetUp(u8 a, u16 x);
void StatusGateRandomStart(u16 a);
struct r_a8_x16 StatusGateWeaponHit(u16 x, u16 y);
void StatusGateMoney(u16 a, u8 x);
void StatusGatePartyWeapons(void);
u8 StatusGateMessageFrame(u16 y);
void StatusGateFightReset(void);
u8 StatusGateSkillPercent(u16 a, u16 x, u16 y);
void StatusGateChestTouch(u16 a, u16 x);
void StatusGateActorSetWeapon(u8 a, u16 x);
void StatusGateActorEnd(u16 x);
void StatusGatePlaceMark(void);
void StatusNothing(void);
u8 StatusFarSpellLand(u16 x, u16 y);
struct r_a16_x8_y8 StatusFarSpellCast(u16 x, u16 y, u16 dp);
struct r_a8_x16 StatusFarWeaponHit(u16 x, u16 y);
#if !JP
void StatusFarChestTouch(u16 a, u16 x);
#endif
#if !JP
void StatusFarChestSpring(u16 x, u16 y);
#endif
u16 StatusRandomFar(void);
u8 StatusRandomBelowFar(u8 a);
u8 StatusRandomBelow(u8 a);
u8 StatusRandomByteFar(void);
u16 StatusRandom(void);
void StatusVariablesClear(u16 a);
struct r_a16_x16_y16 StatusTakePairFar(u16 x, u16 y);
struct r_a16_x16_y16 StatusTakePair(u16 x, u16 y);
void StatusPlaySoundFar(u8 a);
void StatusPlaySound(u8 a);
void StatusCapSum(void);
void StatusMoneyChange(u16 a, u8 x);
struct r_a16_x16_y16 StatusActorRefresh(u16 x);
struct r_a16_x16_y16 StatusActorTurn(u8 a, u16 x, u16 y);
struct r_a16_y16 StatusActorMarked(u16 a, u16 x, u16 y);
void StatusActorTurnEnd(u8 a);
struct r_a16_x16_y16 StatusActorFullTurn(u16 x, u16 y);
u16 StatusTimers(u16 x, u16 y);
struct r_x16_y16 StatusManaSwordEnds(u16 x);
struct r_x16_y16 StatusFallAndDeath(u16 x, u16 y);
void StatusTimerAilments(u16 x);
void StatusTimerConfusion(u16 x);
void StatusTimerBits3And4(u16 x);
void StatusTimerPoison(u16 x);
struct r_x16_y16 StatusTimerMagic(u16 x, u16 y);
struct r_x16_y16 StatusLeavePlaceMark(u16 x, u16 y);
void StatusPlaceMark(void);
struct r_a16_x16_y16 StatusActorNewConditions(u16 a, u16 x);
struct r_a16_x16_y16 StatusActorTellSprites(u16 a, u16 x, u16 y);
struct r_a16_y16 StatusPadsTurnFar(void);
struct r_a16_y16 StatusPadsTurn(void);
#if !JP
struct r_a16_x8_y8 StatusSpellCost(u8 y);
#endif
#if !JP
u8 StatusSpellLand(u16 x, u16 y);
#endif
#if !JP
void StatusSpellReturn(void);
#endif
struct r_a16_x16_y16 StatusPointsSettle(u16 a, u16 x, u16 y);
void StatusSoundOfBlow(u16 x);
void StatusEnemyBeaten(u16 x);
u8 StatusSkillPercent(u16 a, u16 x, u16 y);
struct r_x16_y16 StatusActorDies(u16 x);
struct r_x16_y16 StatusEnemyReward(u16 x, u16 y);
u16 StatusForgetActor(void);
u16 StatusSkillForAll(u16 x, u16 y);
u16 StatusSkillGain(u16 y);
u16 StatusSkillKeepPoints(void);
u16 StatusExperienceForAll(u16 y);
void StatusMoneyFromEnemy(void);
u16 StatusBeginActor(u16 x);
struct r_a16_x16_y16 StatusActorUpdate(u16 x, u16 y, u16 dp);
void StatusActorUpdate_a16(u16 x, u16 dp);
void StatusUpdateReturn(void);
u16 StatusEnemyUpdate(u16 x, u16 dp);
struct r_a16_x16_y16 StatusEnemyWorkOut(u16 x);
void StatusActorSetWeapon(u8 a, u16 x);
struct r_a16_x16_y16 StatusBossWorkOut(u16 x);
u16 StatusHeroAbilities(u16 x);
u16 StatusEnemyAbilities(u16 x);
struct r_a16_x16 StatusActorTellKind(u16 x);
struct r_a16_x16 StatusActorTellKind_a16(u16 x);
void StatusFindEquipment(u16 x);
void StatusWeaponSkill(u16 x);
bool StatusBothManaMagics(void);
void StatusAttackValues(u16 x);
void StatusCriticalChance(u16 x);
void StatusHeroElements(u16 x);
void StatusEnemyElements(u16 x);
u16 StatusHeroDefence(u16 x);
struct r_x16_y16 StatusWeaponBonuses(u16 x);
u16 StatusArmourBonuses(u16 x);
u16 StatusArmourBonus(u8 a, u16 x);
u16 StatusLimitAbilities(u16 x);
u16 StatusLimitDefence(u16 x);
u16 StatusPartyClear(u16 x);
void StatusPartyWeapons(void);
void StatusHeroBuild(u16 x);
void StatusRecordClear(u16 x);
void StatusActDodgeFar(u16 x);
void StatusActDodge(u16 x);
void StatusActFallDead(u16 x);
u16 StatusActStruck(u16 x);
u16 StatusActMagicLost(u16 x);
u16 StatusActHealed(u16 x);
void StatusActSet(u8 a, u16 x);
struct r_x16_y16 StatusBlowsTaken(u16 x, u16 y);
void StatusStruckValues(u16 x);
bool StatusBlowHits(u16 y);
void StatusBlowElements(u16 x, u16 y);
void StatusBlowAilments(u16 x, u16 y);
struct r_x16_y16 StatusBlowDamage(u16 x, u16 y);
void StatusAttackRoll(u16 y);
void StatusDefenceRoll(void);
struct r_x16_y16 StatusCriticalRoll(u16 x, u16 y);
void StatusWallAgainstBlow(u16 x);
void StatusPercentOfFar(void);
void StatusPercentOf(void);
void StatusMultiplyFar(void);
void StatusMultiply(void);
struct r_a16_y8 StatusItemUseOrChestOpen(u16 a, u16 x);
#if JP
void EnemyChestReturn(void);
#endif
#if JP
void EnemyChestGive(u16 x);
#endif
#if JP
void EnemyChestSpring(u16 x, u16 y);
#endif
#if JP
void EnemyChestTrapNone(void);
#endif
#if JP
void EnemyChestTrapRiotGas(void);
#endif
#if JP
void EnemyChestTrapHurt(void);
#endif
#if JP
void EnemyChestTrapPoison(void);
#endif
#if JP
void EnemyChestTrapStone(void);
#endif
#if JP
void EnemyChestTrapDoom(void);
#endif
#if JP
void EnemyChestShowOrb(u16 y);
#endif
#if JP
struct r_a16_y8 StatusItemUse(u16 a, u16 x);
#endif
u16 StatusItemHeal(u16 a, u16 y);
void StatusItemReturn(void);
u16 StatusItemHealAll(u16 y);
u16 StatusItemMagic(u16 a, u16 y);
void StatusItemCure(u16 y);
void StatusItemReturnNear(void);
u16 StatusItemRevive(u16 y);
void StatusItemMoogle(u16 y);
void StatusItemPygmy(u16 y);
void StatusItemBarrel(u16 y);
void EnemySetUpRecord(u8 a, u16 x);
void SaveNewGameBags(void);
u8 TextQueueShowNext(u16 y);
u16 TextSayRecoveryFailed(void);
u16 TextSayMagicFaded(u16 x);
void TextSayMoneyInside(u8 a);
void TextSayThingFound(void);
void TextSayThingNoRoom(void);
void TextSayTrapName(void);
void TextSayStrengthChanges(u16 x, u16 y);
void TextSayMagicRepelled(void);
void TextSayGetsWhacked(u16 x);
u16 TextSayAnalyzed(u16 a, u16 x);
u16 TextQueueStayShort(u16 y);
u16 TextSayAilments(u16 a, u16 x);
struct r_a16_x8_y8 TextSaySpellCast(void);
struct r_x16_y16 TextSayLevelUp(u16 x);
struct r_x16_y16 TextPutLevelEnd(u8 a, u16 y);
u16 TextSayWeaponSkillUp(u16 x);
void TextSayMagicSkillUp(u16 x);
void TextSayRandomEffect(u16 a);
u16 TextSayNoWallUndo(void);
void TextSayStillAlive(void);
void TextSayEnemyAttack(u16 a);
u8 TextQueueOpenWindow(void);
u8 TextQueueCloseWindow(void);
u16 TextPutActorName(u16 x, u16 y);
struct r_x8_y16 TextPutFixed(u16 x, u16 y);
u16 TextPutTwoDigits(u8 a, u16 y);
struct r_a16_y16 TextPutNumber(u16 y);
struct r_a16_y16 TextQueueAddLast(void);
struct r_a16_y16 TextQueueAddFirst(void);
u16 TextQueueClearPlace(u16 y);
u16 TextQueueReset(void);
void RingStartGameDoor(void);
void RingOpenDoor(u16 a, u16 x, u16 y);
void RingLoadIconsDoor(u16 x);
void RingShopBuyDoor(u16 a, u16 x, u16 y);
void RingShopSellDoor(u16 a, u16 x, u16 y);
void RingForgeDoor(u16 a, u16 x, u16 y);
void RingScreenPutAwayDoor(void);
void RingScreenBringBackDoor(void);
u16 SaveBagAddDoor(u8 a);
void SaveBagAddMarkedDoor(u8 a, u8 x);
u16 RingWeaponNumberDoor(u8 y);
void RingLoadIcons(u16 x);
void RingLoadColors(u16 a, u16 x, u16 y);
void RingStartGame(void);
void RingFarReturn(void);
void RingScreenPutAway(void);
void RingScreenBringBack(void);
u16 RingWeaponNumber(u8 y);
void RingSetBanks(void);
void SaveBagAddMarked(u8 a, u8 x);
u16 SaveBagAdd(u8 a);
u16 SaveBagAddNoted(u8 a);
u8 SaveBagPlace(void);
void RingOpenMember(u16 a, u16 x, u16 y);
void RingClose(void);
void RingCloseReturn(void);
struct r_a16_y8 RingRunMember(u8 y);
struct r_a16_y8 RingRunMember_a16x16(u16 a, u8 y);
struct r_a16_y8 RingRestoreScreen(u16 a, u8 y);
void RingForgetPad(void);
void RingShopBuy(u16 a, u16 x, u16 y);
void RingShopRun(void);
void RingShopOpenAndRun(void);
void RingShopClose(void);
void RingShopSell(u16 a, u16 x, u16 y);
void RingForge(u16 a, u16 x, u16 y);
u8 RingRunShop(u16 a, u16 y);
void RingStart(u16 a, u16 x, u16 y);
struct r_a16_y16 RingOpen(void);
u16 RingTurn(u16 a);
u8 RingUpDown(u8 y);
struct r_a16_y8 RingButtonsMember(u16 a, u8 y);
struct r_a16_y8 RingButtons(u16 a, u8 y);
struct r_a16_y8 RingButtons_a16x16(u16 a, u16 y);
struct r_a16_y8 RingButtons_x16(u16 a, u16 y);
struct r_a16_y8 RingShowChosen(void);
struct r_a16_y8 RingShowNew(void);
struct r_a16_y8 fn_C06887_x8(void);
void RingButtonsDoneNear(void);
struct r_a16_y8 RingWaitButtonsUp(u8 y);
struct r_a16_y8 RingWaitButtonsUp_x16(u16 a, u8 y);
struct r_a16_y8 RingWaitButtonsUp_a16x16(u16 a, u8 y);
struct r_a16_y8 RingChoose(u8 y);
void RingButtonsDone(void);
struct r_a16_x8_y16 RingMakeAndSettle(void);
struct r_a16_x8_y16 RingRunToRest(u16 a, u16 y);
struct r_a16_y16 RingMakePlain(void);
struct r_a16_y16 RingMake(void);
struct r_a16_y8 fn_C06906_x8(void);
void RingRecallRing(void);
void RingWaitBackUp(u16 a, u8 y);
u16 RingClearResult(void);
u16 RingWaitFrameFar(u16 a);
u16 RingWaitFrameFar_x16(u16 a);
u16 RingWaitFrameFar_a16x16(u16 a);
struct r_a16_y16 RingWaitFrame(u16 a);
u16 RingWaitFrame_x16(u16 a);
u16 RingWaitFrame_a16x16(u16 a);
u16 RingFrameFar(u8 y);
u16 RingFrameFar_x16(u16 a, u8 y);
struct r_a16_x8_y16 RingFrame(u8 y);
struct r_a16_x8_y16 RingFrame_x16(u16 a, u8 y);
struct r_a16_y8 RingFrame_a16x16(u16 a, u8 y);
struct r_a16_x8_y16 RingReadPad(u8 y);
void RingLoadNewIcons(u16 a);
void fn_C06977_x8(u16 a);
struct r_a16_y16_z RingNextMember(void);
struct r_a16_y8_z RingFindMember(void);
struct r_a16_z RingMemberDead(void);
void RingNoteFirstOwner(void);
void RingFindPad(u8 a);
void ShopRingFindCustomer(void);
u8 RingPickOther(u8 x, u8 y);
u8 RingDrivenCharacters(void);
struct r_a8_y8_z RingIsCharacterFree(u8 x, u8 y);
struct r_a16_x8 RingRemember(void);
u8 RingEntryNumber(void);
struct r_a16_x8_y16 RingMove(u8 y);
struct r_a16_x8_y16 RingShrinkAway(u16 a, u8 x, u16 y);
struct r_a16_x8_y16 RingGrowOpen(u16 a);
struct r_a16_x8_y16 RingGrowAway(u16 a, u8 x, u16 y);
struct r_a16_x8_y16 RingShrinkOpen(u16 a);
struct r_a16_x8_y16 RingSetRadius(u16 a);
struct r_a16_x8_y16 RingMotionDone(u8 x, u16 y);
struct r_a16_x8_y16 RingSettle(void);
struct r_a16_x8_y16 RingDraw(void);
struct r_a16_x8_y16 RingDrawEntries(void);
u8 RingNextEntry(void);
struct r_a16_x8_y16 RingTurnOn(void);
u16 RingDrawEntry(u16 x);
bool RingIsOutside(u16 x);
struct r_a16_x8_y16 RingMotionNext(u8 x, u16 y);
void RingStepKind(void);
void RingOpenSound(void);
struct r_a16_y16 RingOpenSame(void);
struct r_a16_y8 fn_C06F72_x8(void);
struct r_x8_y16 RingOpenNext(void);
struct r_a16_x8_y16 RingStepAndBuild(void);
struct r_a16_y8 fn_C06F7A_x8(void);
struct r_a16_x8_y16 RingBuild(void);
struct r_a16_y8 fn_C06F7D_x8(void);
u16 RingNextColours(u16 a, bool c);
void RingSetMark(u16 x, u16 y);
u16 RingMarkColoursFar(u8 a);
u8 RingPaletteFar(u8 a);
u16 RingMarkColours(u8 a);
void RingReturn(void);
u16 RingPalette(u8 a);
struct r_a16_z RingPlaceAndCount(void);
void RingSetMiddle(u16 x, u16 y);
struct r_a16_z ShopRingPlace(void);
struct r_a16_z RingCount(void);
struct r_a16_y8_drop RingPress(u8 y);
struct r_a16_y8 RingUseItem(u16 a, u8 y);
u16 RingRefuse(void);
u16 RingRefuse_a16(void);
u16 RingCallOff(void);
struct r_a16_y8 RingUseRopeOrDrum(u16 a, u8 y);
struct r_a16_y8 RingCastSpell(u8 y);
u16 RingWriteSpellOrder(u16 y);
struct r_a8_x16_c RingCheckMagicPoints(void);
struct r_a16_y8_drop RingOpenSetting(u8 y);
struct r_a16_y8 ExchangePressWeapon(void);
struct r_a16_y8 ExchangeSecondPick(void);
u8 ExchangeSortOwner(u8 a);
struct r_a16_y8 ExchangeBothLoose(void);
struct r_a16_y8 ExchangePutOnFirst(void);
struct r_a16_y8 ExchangePutOn(void);
struct r_a16_y8 ExchangeThrowAwayWorn(u8 y);
struct r_a16_y8 ExchangeTakeOff(u16 a, u8 y);
struct r_a16_y8 ExchangeDoneQuietly(void);
u16 ExchangeRefuseAloud(void);
u16 ExchangeRefuse(void);
struct r_a16_y8 ExchangeWeaponValues(u16 x);
struct r_a16_y8 ExchangeThrowAway(u8 y);
struct r_a16_y8 ExchangeFinish(void);
u16 ExchangeTellGame(u16 a);
u16 ExchangeEmptyAction(void);
void ExchangeForgetPick(void);
struct r_a16_y8 ExchangeShowRing(void);
u16 ExchangeFindSlot(u16 a);
void ExchangeWeaponLook(u16 x);
u16 ExchangeFindWorn(u16 a);
u16 ExchangeUnmarkWorn(u16 a);
struct r_a16_x8 ExchangeSearchWorn(u16 a);
struct r_a16_y8 ExchangeSameOther(u8 y);
u16 ExchangeNoPartner(void);
struct r_a16_y8 ExchangeSwapOwn(u8 x);
struct r_a16_y8 ExchangeSwap(void);
u16 ExchangeCannotSwap(void);
struct r_a16_y8 ExchangeDoSwap(void);
void ExchangeMarkSlot(u16 a, u16 y);
void ExchangeGive(u16 a, u16 x);
struct r_x16_y16 ExchangeFindWearer(u8 a);
void RingNoteTarget(void);
u8 ItemCountChange(u8 a, u8 x);
u16 RingStopBlinking(void);
void RingClearRecords(void);
void RingHideMarks(void);
struct r_a8_x8_y8 RingPickEntry(void);
struct r_a16_y8 RingListAgain(void);
struct r_a8_y8_z GearMayWear(u8 a, u8 y);
struct r_a16_z GearIsFixed(u8 a);
u16 GearFlags(u8 a);
void GearWorkOutAgain(u16 x);
u16 GearReadWorn(u16 x);
void GearWriteWorn(u16 a, u16 x);
struct r_a16_y8 ShopPress(void);
struct r_a16_y8 ShopBuy(void);
struct r_a16_y8 ShopThanks(u16 y);
u16 ShopShowMoney(u16 y);
u16 ShopShowMoney_a16(u16 y);
void ShopReturn(void);
struct r_a16_y8 ShopNoMoney(u16 y);
struct r_a16_y8 ShopNoRoom(u16 y);
struct r_a16_y8 ShopSell(void);
struct r_a16_y8 ShopRefuse(u16 x, u16 y);
struct r_a16_y8 ShopRefuse_a16(u16 x, u16 y);
struct r_a16_y16 ShopSay(u16 x, u16 y);
struct r_a16_y8 ForgeNoMoney(u16 y);
struct r_a16_y8 ForgeNoOrb(u16 y);
struct r_a16_y8 ForgeAtTop(u16 y);
struct r_a16_y8 ForgeWeapon(void);
struct r_x8_y8 ForgeFindWeapon(void);
struct r_x16_y16 ShopCheckPrice(u8 a);
u16 MoneyIsShort(u16 a);
struct r_a16_y16 ShopPrice(u8 a);
struct r_a16_y16 ShopPriceForTrade(u16 a);
void MoneyPay(void);
u16 MoneyEarn(void);
struct r_y16_z ShopPackBought(u8 a);
struct r_y16_z ShopTakeSold(void);
bool PackCloseUp(u8 x);
bool PackCloseUp_a16x16(u16 x);
bool PackTaken(void);
struct r_a16_y16_z ShopAsk(void);
struct r_a16_y16 ShopFrame(u16 a, u16 y);
struct r_a16_y16 ShopShowText(u16 x, u16 y);
u16 ShopRingText(u16 a);
void ShopTalkReturn(void);
struct r_a16_y16 MenuReadPadsDoor(u8 y);
void BootRestartFar(void);
void BootEnterGame(u16 a);
void FlightStartFromMap(bool c);
void FlightRun(void);
u16 FlightEachFrame(void);
void FlightTryToLand(u16 a);
void FlightFindMapBelow(void);
void FlightChooseMap(u16 a);
void FlightLandByItself(void);
void FlightEnterMap(void);
void FlightEnterSquare(u16 a);
void FlightBeginShow(void);
void FlightFadeView(void);
u16 FlightSetUp(void);
void FlightSetInterrupts(void);
void FlightSetUpGround(void);
void FlightSteer(u16 a);
void FlightScrollGround(void);
void FlightTurnByPad(void);
void FlightTurnHorizon(u8 x, u8 y);
void FlightPlaceHorizon(void);
void FlightClimbOrSink(u16 a);
void FlightMove(void);
void FlightMoveBackwards(u8 x, u8 y);
void FlightMoveForwards(u8 x, u8 y);
void FlightNoteNewTiles(u8 x, u8 y);
void FlightSetSpeed(void);
void FlightSplitSpeed(void);
void FlightTakePresses(void);
void FlightAskOtherView(u8 a);
void FlightDarkenView(void);
void ScreenSwitchOff(void);
void FlightReadPads(void);
u8 FlightSendPictures(void);
u8 FlightSendHorizon(void);
void FlightVerticalBlank(void);
void FlightShowGround(void);
void FlightHorizonInterrupt(void);
void FlightSendColours(u8 a);
u16 ScreenFadeOutFast(void);
void ScreenFadeOut(void);
void ScreenFadeIn(void);
void ScreenFadeFromTo(u16 x, u16 y);
void ScreenFadeStart(u16 y);
void ScreenMosaicStart(bool c);
void ScreenFlashStart(void);
u16 ScreenEffectsStep(u16 a);
void FlightShowStep(void);
void FlightShowDrift(void);
void FlightShowSetUp(void);
u8 FlightShowFindWay(void);
void FlightShowCircle(void);
void FlightUncoverByte(void);
void FlightHeadToGoal(void);
void FlightMakeGround(void);
void FlightFillGroundFirst(u8 x, bool c);
void FlightMakeGroundSecond(u8 x, bool c);
void FlightFillGroundSecond(u8 x, bool c);
void FlightMakeGroundFromAbove(void);
void FlightScaleMatrix(u16 a);
u8 FlightHeadingSigns(void);
void FlightHeadingSines(u16 a);
struct r_a16_y8 ScreenReadPadsFar(u8 y);
void BootRestartFromPads(void);
struct r_a16_y8 ScreenReadPads(u8 y);
u8 ScreenTurnPads(u8 y);
struct r_a8_y8 ScreenTurnPad(u8 a, u8 x, u8 y);
u8 ScreenFetchPads(u8 y);
void FlightShadowSetUp(void);
void FlightShadowDraw(void);
void FlightMapFetch(void);
u8 FlightMapSend(u8 a);
u8 FlightMapSendColumn(u8 a);
u8 FlightMapSendRow(u8 a);
void FlightMapFetchRow(void);
void FlightMapFetchColumn(void);
void MapWorldCopyUnpacker(void);
void FlightMapFillPicture(void);
void MapWorldUnpackRow(u16 a);
void MapWorldUnpackRowTo(u16 y);
void MapWorldUnpackFields(u16 x, u16 y, u8 db);
void FlightSendSprites(void);
void FlightDrawFlyer(void);
void FlightDrawPartFirst(void);
void FlightDrawPartFourth(void);
void FlightDrawPartFifth(void);
void FlightDrawPartSecond(void);
void FlightDrawPartThird(void);
void FlightDrawPartInTurn(u8 a, u8 x);
void FlightDrawPartPicture(u8 x, u8 y);
void FlightDrawPart(u16 a, u8 y);
void FlightDrawPartLast(void);
void FlightPutSprites(void);
void FlightClearSprites(void);
u16 FlightCreatureSetUp(void);
void FlightMoveParts(void);
void FlightPlaceParts(void);
void FlightAimParts(void);
void FlightHideRestOfSprites(void);
void FlightDrawHeroes(void);
void FlightDrawHeroesPresent(void);
void FlightDrawHeroMiddle(u8 a);
void FlightDrawHeroesThree(void);
void FlightPutHero(u16 a, u16 x, u16 y);
void FlightDrawFromAbove(void);
void FlightDrawFirstFromAbove(void);
void FlightDrawFourthFromAbove(void);
void FlightDrawFifthFromAbove(void);
void FlightDrawSecondFromAbove(void);
void FlightDrawThirdFromAbove(void);
void FlightDrawAboveInTurn(u8 a, u8 x);
void FlightDrawAbovePicture(u8 x, u8 y);
void FlightDrawAbovePart(u16 a, u8 y);
void FlightDrawLastFromAbove(void);
void ScreenLogoStep(void);
void ScreenLogoColumn(void);
void MapGlobeShow(void);
void MapGlobeClear(void);
void MapGlobeSetBlank(void);
void MapGlobeVerticalBlank(void);
void MapGlobeSetMatrix(void);
void MapGlobeFade(u8 a);
void MapGlobeSendPart(u8 y);
void MapGlobeRun(u8 s1, u8 s2, u8 s3);
struct r_a8_c MapGlobeSteer(void);
void MapGlobeSetUp(void);
void MapGlobeTurn(void);
void MapGlobeDraw(void);
void MapGlobeMakeRows(void);
void MapFlatShow(void);
void MapFlatSetBlank(void);
void MapFlatVerticalBlank(void);
void MapFlatFade(void);
void MapFlatRun(u8 s1, u8 s2, u8 s3);
struct r_a8_c MapFlatSteer(void);
void MapFlatSetUp(void);
u8 MapFlatShowLower(void);
u8 MapFlatShowUpper(void);
u8 MapFlatSwapRows(u16 a);
void MapFlatDrawMost(void);
void MapFlatDrawRows(void);
void MapFlatDrawTiles(void);
void MapFlatWaitFrame(void);
void MapFlatDraw(void);
void MapFlatKeepRows(u16 a);
void MapFlatDrawLast(void);
void MapFlatClearRows(void);
void MapRun(void);
u8 MapRunFrame(u8 y);
void MapRunShare(u16 a, u16 y);
void MapReleaseHold(u8 a);
void PlayerObeyMenuButtons(u16 a);
u8 WeaponLetGo(u8 a);
struct r_a8_x16_y16_v WeaponStrikeCharged(u16 x, u16 y, bool v);
struct r_x16_y16_v WeaponStrikeChargedFar(u16 x, u16 y, bool v);
struct r_x16_y16_v WeaponStrikeFar(u16 x, u16 y, bool v);
u8 WeaponStrikeByHero(u8 a);
struct r_a8_x16_y16_v WeaponStrike(u16 x, u16 y, bool v);
struct r_a8_y16 WeaponEmptyGauge(u16 x);
struct r_a8_y16_v WeaponEndHeroColours(u16 x, u16 y, bool v);
u8 WeaponRestoreParty(void);
void WeaponChargeUnled(u8 a);
u8 WeaponCharge(u8 a);
void MapCheckLeaving(void);
u8 PlayerSteerHeroes(u8 a);
u8 ObjectSteerHero(void);
void ObjectActOnButtons(void);
u8 ObjectTalkOrStrike(u8 a);
void MapLeaveWalkEnds(void);
void MapLeaveStart(void);
u16 MapLeaveDoorSound(u8 a, u16 x);
void ObjectAskSoundAtPlace(u8 a, u16 x);
void ObjectAskSoundIfPlayer(u8 a, u16 x);
void MapLeaveOpenDoor(u8 a, u16 x);
void MapLeaveTakenBack(u16 x);
struct r_a8_y16 MapLeaveForFlight(void);
void MapSetUp(void);
void MapSetInterrupts(void);
void MapClearVariables(void);
void SpriteHideLeftOver(void);
void SpriteBeginFrame(void);
void HeroChangeForPlayer(u8 y);
struct r_y16_c HeroTakeOver(u16 x, u16 y);
struct r_a16_y8 HeroLetGoFirst(u16 a);
struct r_a16_y8 HeroLetGoSecond(u16 a);
struct r_a16_y8 HeroLetGoThird(u16 a);
struct r_a16_y8 HeroLetGo(u16 a, u16 x);
struct r_a16_y16 HeroStartOwnAction(u16 a, u16 x);
struct r_a16_y8_v PartyJoinOrLeaveFar(u16 a, u8 x, u8 y, bool v);
struct r_a16_y8_v PartyJoinOrLeave(u16 a, u8 x, u8 y, bool v);
void PartyJoinRefused(void);
struct r_a16_y8_v PartyJoinOrLeaveAndShow(u16 a, u8 x, u8 y, bool z, bool v);
struct r_a16_y8 PartyJoinOrLeaveStep(u16 a, u8 x, u8 y, bool z);
struct r_a8_y8 EventStartOnArrival(u8 y);
void MenuOpenRingOverMap(u16 x, u16 y);
struct r_a16_v HeroShowPlayers(u16 a, bool v);
struct r_a16_v HeroShowPlayer(u16 a, u16 x);
void MapScrollForRing(u16 x, bool c);
void MapScrollDownAndShow(u8 a);
void MapScrollAtOpening(void);
void ScreenVerticalBlank(void);
void ScreenSetScroll(void);
void ScreenLineInterrupt(void);
void ScreenServeText(void);
void ScreenSendMapParts(void);
void ScreenRestoreTextColours(void);
void MapNothingForFields(void);
void MapLoadPictures(void);
void MapReadHeader(void);
void MapLoadObjectColours(u8 a);
void MapLoadObjectPalette(u8 a, u16 y);
struct r_a8_y8 MapScrollFindEdges(void);
void MapSendEdges(void);
u8 MapRowPrepare(u8 y);
void MapRowPrepareNothing(void);
u8 MapRowPrepareIfChanged(u8 y);
u8 MapRowPrepareLayers(u8 a, u8 y);
u8 MapRowPrepareWanted(u8 a, u8 y);
u8 MapRowPrepareChanged(void);
u8 MapRowLayOutFirst(void);
struct r_a8_y8 MapColumnPrepare(u8 y);
void MapColumnPrepareNothing(void);
struct r_a8_y8 MapColumnPrepareLayers(u8 a, u8 y);
struct r_a8_y8 MapColumnPrepareWanted(u8 a, u8 y);
u8 MapColumnLayOutFirst(void);
void MapPictureDrawFar(void);
void MapEnter(void);
void MapPictureDraw(void);
void MapPictureRowDown(void);
void MapPiecesRefreshFar(bool c);
void MapPiecesRefresh(bool c);
void MapPictureRedraw(void);
void MapPictureRedrawFar(void);
void MapPiecesLay(void);
void MapPartsClear(void);
void MapPieceTake(void);
void MapPieceLay(void);
void MapPieceUnpack(void);
void MapTilesOwn(void);
u8 MapRowLayOutSecond(void);
u8 MapColumnLayOutSecond(void);
u16 MapScrollFirstLeadsDoor(u16 a);
void ObjectWalkOthers(u8 a);
void ObjectWalkOther(u16 x);
void ObjectRise(u8 a, u16 x, bool n);
void ObjectWalkOnGround(void);
void ObjectForgetMeeting(u16 x);
void ObjectWalkAnimation(void);
void ObjectWalkParty(u8 a);
u8 ObjectWalkHero(u16 x);
u8 ObjectWalkHeroStep(void);
bool ObjectWalkKeepTogether(bool c);
bool ObjectWalkTryGround(void);
void ObjectWalkTakeStep(u16 x);
bool ObjectWalkWouldScrollAcross(void);
bool ObjectWalkHoldAcross(u16 x, bool c);
bool ObjectWalkWouldScrollDown(void);
bool ObjectWalkHoldDown(u16 x, bool c);
u8 MapScrollAfterHero(void);
u16 MapScrollFirstLeads(u16 a);
u8 MapScrollSecondLeads(void);
struct r_a8_c MapScrollFollowStep(u8 a, u8 x);
void MapScrollByItself(void);
void MapScrollSway(u8 x);
void MapScrollSteady(u8 x);
void MapScrollStep(u8 a, u8 x);
u16 MapScrollFirstAcross(void);
u16 MapScrollFirstDown(void);
u16 MapScrollSecondAcross(u16 a);
u16 MapScrollSecondDown(u16 a);
void ObjectPlacesStart(void);
void ObjectPlacesRead(void);
void ObjectPlaceRead(u16 x);
void ObjectPlacesFill(void);
struct r_a16_x16_y16_v ObjectPlacesSearch(u16 a, u16 x, u16 y, bool v);
struct r_a16_x16_y16_c_v ObjectAppear(u16 x, u16 y, bool v);
struct r_a16_x16_y16_c_v ObjectLoadColoursAndLook(u16 x);
struct r_x16_y16_v ObjectLoadColoursAndLookFar(u16 x);
u16 ObjectSetPriority(u16 a, u16 x);
struct r_a8_c_v ObjectPlaceInArea(u16 y);
struct r_a16_x8_y16_v ObjectPlacesLookAhead(u16 a, u16 x, u16 y, bool v);
void ObjectReplace(u16 x);
struct r_y16_v ObjectLoadKindFar(u16 x);
struct r_a16_x16_y16_v ObjectLoadKind(u16 x);
void ObjectAreaAhead(void);
void ObjectAreaAtStart(void);
void ObjectAreaAroundPicture(u16 a);
void ObjectSetPalettePlacesFar(void);
void ObjectRecordsClear(void);
void ObjectSetPalettePlaces(void);
void ObjectNotePlace(u16 x);
void SpritePutPiecesFar(u16 x);
void ObjectDrawForMenuFar(void);
void ObjectDrawForMenu(void);
u16 SpriteTableClearFar(void);
struct r_a16_x16 SpriteTableClear(void);
bool ObjectCountHidden(u8 a, u16 x);
u8 ObjectDrawAll(void);
u8 ObjectDraw(u8 a, u16 x);
void ObjectDrawPlaced(u16 x);
void ObjectDrawHeldAndBody(u16 x);
void SpritePutObjectBody(void);
void SpritePutPiecesAtObject(u16 y);
struct r_a8_x16 SpritePutPieces(u8 a, u16 x);
void SpritePutHeldFlipped(u8 a, u16 x);
u8 SpritePutShadow(u16 x);
u8 SpritePutOneAtObject(u16 a, u16 x, u16 y);
void SpritePutHeldParts(u16 x);
void SpritePutBodyUnlessDone(u8 a);
struct r_a16_x16 ObjectSortDrawOrder(u8 x);
struct r_a16_y16_c_v ObjectLoadLookFar(u16 x);
u8 ObjectLoadPartyLooks(void);
struct r_a16_y16_c_v ObjectLoadLook(u16 x);
struct r_a16_x16_v ObjectSetShapeFar(u16 x);
struct r_a16_x16_v ObjectSetShape(u16 x);
void ObjectMakeFrameFar(u16 a);
struct r_a16_y16 ObjectUpdateParty(u8 y);
u16 ObjectUpdateHeroes(u8 y);
void ObjectUpdateHeroNothing(void);
u16 ObjectUpdateHero(u16 x, u16 y);
u16 StatusRechargeStep(u8 a, u16 x);
void StatusRechargeDigits(void);
void StatusDivideByTen(u8 a);
u16 EffectCyclePalette(u8 a, u16 x, u16 y);
u16 EffectRotateColours(u16 a, u16 y);
u16 EffectCyclePart(u8 a, u16 x, u16 y);
struct r_a8_y16 ObjectFollowLeader(u16 y);
void ObjectGatherParty(void);
struct r_a8_drop ObjectGatherSecondWaitsFirst(void);
struct r_a8_drop ObjectGatherFirstWaitsSecond(void);
struct r_a8_drop ObjectCompareFirstSecond(void);
void ObjectCompareFirstSecondEnd(void);
struct r_a8_drop ObjectGatherThirdWaitsFirst(void);
bool ObjectGatherFirstWaitsThird(void);
struct r_a8_drop ObjectCompareFirstThird(void);
void ObjectCompareFirstThirdEnd(void);
bool ObjectGatherThirdWaitsSecond(void);
bool ObjectGatherSecondWaitsThird(void);
bool ObjectCompareSecondThird(void);
void ObjectCompareSecondThirdEnd(void);
void ObjectSpeedToLeader(void);
void ObjectMakeHeldSecondThird(void);
void ObjectMakeHeldFirst(void);
struct r_a16_x8_y8 ObjectMakeHeldFrame(u16 a, u16 x, u8 y);
void ObjectAnimateParty(u16 y);
struct r_a16_x8_y16 ObjectAnimate(u16 a, u16 x, u16 y);
struct r_a16_x16_y16_c_v ObjectAnimateBody(u16 x, u16 y, bool v);
struct r_a16_x16_y16_c_v ObjectMakeBodyFrame(u16 a);
struct r_x16_y16_v ObjectChooseDeed(u16 x, u16 y, bool v);
struct r_a16_x16_y16_c_v ObjectAnimateNextDeed(u16 x, u16 y, bool v);
struct r_a16_x16_y16_c_v_drop ObjectScriptCommand(u16 a, u16 x, u16 y, bool v);
struct r_a16_x8_y8 MagicShotPieces(u16 x, u16 y);
struct r_a16_y16 ObjectUpdateOthers(u8 a, u16 y);
void ObjectUpdateOtherNothing(void);
u16 ObjectUpdateOther(u16 x, u16 y);
void ObjectLeaveScreen(u16 x);
u8 ObjectAnimateFirstThird(u16 y);
void ObjectAnimateSecondThird(u16 y);
struct r_a16_y8 ObjectAnimateLastThird(u16 a, u16 y);
struct r_a16_x8_y8 ObjectAnimateEnemy(u16 a, u16 x, u16 y);
struct r_a16_x8_y16 ObjectAnimatePeaceful(u16 a, u16 x, u16 y);
void SpriteDoorRestartFirst(void);
void SpriteDoorBlockCopy(u16 a, u16 x, u16 y);
void SpriteDoorRestartSecond(void);
struct r_a16_y16 ActorDoorScriptStart(u16 a, u16 x);
struct r_a16_y16 ActorDoorScriptInterrupt(u16 a, u16 x);
u16 ActorDoorScriptRun(u16 x, bool v);
void EffectDoorSetUp(void);
void EffectDoorUpdate(void);
void SpriteDoorRunParts(u16 x);
void SpriteWaitPadTwoR(void);
void ActorScriptSpareAdvanceStop(u8 a, u16 y);
void ActorScriptSpareAdvance1(u16 y);
void ActorScriptSpareAdvance2(u16 y);
void ActorScriptSpareAdvance3(u16 y);
void ActorScriptSpareAdvance4(u16 y);
void ActorScriptSpareCounter1(u16 y);
void ActorScriptSpareCounter2(u16 y);
u16 ActorScriptRestart(u16 a, u16 y);
u16 ActorScriptAdvanceStop(u8 a, u16 y);
u16 ActorScriptAdvance1(u16 y);
u16 ActorScriptAdvance2(u16 y);
void ActorScriptAdvance3(u16 y);
u16 ActorScriptAdvance4(u16 y);
u8 ActorScriptCounter1(u16 y);
u8 ActorScriptCounter2(u16 y);
u8 ActorScriptCounter3(u16 y);
u8 ActorScriptCounter4(u16 y);
void ActorScriptSetCounter1(u8 a, u16 y);
void ActorScriptSetCounter2(u8 a, u16 y);
void ActorScriptSetCounter3(u8 a, u16 y);
void ActorScriptSetCounter4(u8 a, u16 y);
u16 ActorScriptSkipJump(u16 x, u16 y);
u16 ActorScriptSkipJumpAt1(u16 y);
u16 ActorScriptSkipJumpAt2(u16 y);
void ActorScriptSkipJumpAt3(u16 y);
u16 ActorScriptSkipJumpAt4(u16 y);
u16 ActorScriptSkipJumpAt5(u16 y);
u16 ActorScriptTakeJump(u16 x, u16 y);
u16 ActorScriptJumpAt1(u16 y);
u16 ActorScriptJumpAt2(u16 y);
void ActorScriptJumpAt3(u16 y);
u16 ActorScriptJumpAt4(u16 y);
u16 ActorScriptJumpAt5(u16 y);
u16 ActorScriptCall(u16 x, u16 y);
u16 ActorScriptReturn(u16 x, u16 y);
u16 ActorSeenLineSelf(u16 y);
u16 ActorSeenLineOther(u16 x);
u8 ActorRangeTo(u16 x, u16 y);
u16 ActorDirectionTo(u16 x, u16 y);
struct r_a16_x16 ActorOfPlayer(u8 a);
u8 ActorFacingDirection(u16 y);
bool ActorIsOnScreen(u16 x);
bool ActorIsTarget(u16 x, u16 y);
void ActorSpareIsMonster(u16 x);
bool ActorIsNoMonsterTarget(u16 x, u16 y);
bool ActorIsBystanderTarget(u16 x, u16 y);
struct r_x16_z ActorTargetFirst(u16 x, u16 y);
struct r_x16_z ActorTargetSecond(u16 x, u16 y);
u8 ActorNumber(u16 x);
u16 ActorScriptCounter1Up(u16 y);
u16 ActorScriptCounter2Up(u16 y);
u16 ActorScriptCounter3Up(u16 y);
u16 ActorScriptCounter4Up(u16 y);
u16 ActorScriptCounter1Down(u16 y);
u16 ActorScriptCounter2Down(u16 y);
u16 ActorScriptCounter3Down(u16 y);
u16 ActorScriptCounter4Down(u16 y);
u16 ActorScriptCounter1To2(u16 y);
u16 ActorScriptCounter1To3(u16 y);
u16 ActorScriptCounter1To4(u16 y);
u16 ActorScriptJumpCounter1Set(u16 y);
u16 ActorScriptJumpCounter2Set(u16 y);
u16 ActorScriptJumpCounter3Set(u16 y);
u16 ActorScriptJumpCounter4Set(u16 y);
u16 ActorScriptJumpCounter1Zero(u16 y);
u16 ActorScriptJumpCounter2Zero(u16 y);
u16 ActorScriptJumpCounter3Zero(u16 y);
u16 ActorScriptJumpCounter4Zero(u16 y);
u8 ActorFindHeroAlong(u16 y);
u16 ActorScriptIfHeroAlong(u16 y);
u8 ActorFindHeroAcross(u16 y);
u16 ActorScriptIfHeroAcross(u16 y);
u8 ActorFindMonsterAlong(u16 y);
u16 ActorScriptIfMonsterAlong(u16 y);
u8 ActorFindMonsterAcross(u16 y);
u16 ActorScriptIfMonsterAcross(u16 y);
u8 ActorFindBystanderAlong(u16 y);
u16 ActorScriptIfBystanderAlong(u16 y);
u8 ActorFindBystanderAcross(u16 y);
u16 ActorScriptIfBystanderAcross(u16 y);
u8 ActorFindHeroAt16(u16 y);
u16 ActorScriptIfHeroAt16(u16 y);
u8 ActorFindHeroAt32(u16 y);
u16 ActorScriptIfHeroAt32(u16 y);
u8 ActorFindHeroAt48(u16 y);
u16 ActorScriptIfHeroAt48(u16 y);
u8 ActorFindHeroAt64(u16 y);
u16 ActorScriptIfHeroAt64(u16 y);
u8 ActorFindHeroBeyond64(u16 y);
u8 ActorFindHeroWithin32(u16 y);
u16 ActorScriptIfHeroWithin32(u16 y);
u8 ActorFindHeroWithin48(u16 y);
u16 ActorScriptIfHeroWithin48(u16 y);
u8 ActorFindHeroWithin64(u16 y);
u16 ActorScriptIfHeroWithin64(u16 y);
u8 ActorFindHeroAnywhere(u16 y);
u16 ActorScriptIfHeroAnywhere(u16 y);
u8 ActorFindMonsterAt16(u16 y);
u16 ActorScriptIfMonsterAt16(u16 y);
u8 ActorFindMonsterAt32(u16 y);
u16 ActorScriptIfMonsterAt32(u16 y);
u8 ActorFindMonsterAt48(u16 y);
u16 ActorScriptIfMonsterAt48(u16 y);
u8 ActorFindMonsterAt64(u16 y);
u16 ActorScriptIfMonsterAt64(u16 y);
u8 ActorFindMonsterWithin32(u16 y);
u16 ActorScriptIfMonsterWithin32(u16 y);
u8 ActorFindMonsterWithin48(u16 y);
u16 ActorScriptIfMonsterWithin48(u16 y);
u8 ActorFindMonsterWithin64(u16 y);
u16 ActorScriptIfMonsterWithin64(u16 y);
u8 ActorFindMonsterWithin96(u16 y, bool v);
u16 ActorScriptTargetMonster(u16 y, bool v);
u8 ActorCountMonsters(u16 x);
u16 ActorScriptIfFewMonsters(u16 x, u16 y);
u8 ActorFindBystanderAt16(u16 y);
u16 ActorScriptIfBystanderAt16(u16 y);
u8 ActorFindBystanderAt32(u16 y);
u16 ActorScriptIfBystanderAt32(u16 y);
u8 ActorFindBystanderAt48(u16 y);
u16 ActorScriptIfPersonAt48(u16 y);
u8 ActorScriptFindPersonAt64(u16 y);
u16 ActorScriptIfPersonAt64(u16 y);
u8 ActorScriptFindPersonWithin32(u16 y);
u16 ActorScriptIfPersonWithin32(u16 y);
u8 ActorScriptFindPersonWithin48(u16 y);
u16 ActorScriptIfPersonWithin48(u16 y);
u8 ActorScriptFindPersonWithin64(u16 y);
u16 ActorScriptIfPersonWithin64(u16 y);
u16 ActorScriptIfFirstInColumnWithin64(u16 x, u16 y);
u16 ActorScriptIfFirstInColumnWithin48(u16 x, u16 y);
u16 ActorScriptIfFirstInColumnAnywhere(u16 x, u16 y);
u16 ActorScriptIfFirstInRowWithin64(u16 x, u16 y);
u16 ActorScriptIfFirstInRowWithin48(u16 x, u16 y);
u16 ActorScriptIfFirstInRowAnywhere(u16 x, u16 y);
u16 ActorScriptIfSecondInColumnWithin64(u16 x, u16 y);
u16 ActorScriptIfSecondInColumnWithin48(u16 x, u16 y);
u16 ActorScriptIfSecondInColumnAnywhere(u16 x, u16 y);
u16 ActorScriptIfSecondInRowWithin64(u16 x, u16 y);
u16 ActorScriptIfSecondInRowWithin48(u16 x, u16 y);
u16 ActorScriptIfSecondInRowAnywhere(u16 x, u16 y);
u16 ActorScriptIfFirstAbove(u16 x, u16 y);
u16 ActorScriptIfFirstBelow(u16 x, u16 y);
u16 ActorScriptIfFirstLeft(u16 x, u16 y);
u16 ActorScriptIfFirstRight(u16 x, u16 y);
u16 ActorScriptIfSecondAbove(u16 x, u16 y);
u16 ActorScriptIfSecondBelow(u16 x, u16 y);
u16 ActorScriptIfSecondLeft(u16 x, u16 y);
u16 ActorScriptIfSecondRight(u16 x, u16 y);
u16 ActorScriptIfFirstAt16(u16 x, u16 y);
u16 ActorScriptIfFirstAt32(u16 x, u16 y);
u16 ActorScriptIfFirstAt48(u16 x, u16 y);
u16 ActorScriptIfFirstAt64(u16 x, u16 y);
u16 ActorScriptIfFirstWithin32(u16 x, u16 y);
u16 ActorScriptIfFirstWithin48(u16 x, u16 y);
u16 ActorScriptIfFirstWithin64(u16 x, u16 y);
u16 ActorScriptIfFirstAnywhere(u16 x, u16 y);
u16 ActorScriptIfFirstBeyond64(u16 x, u16 y);
u16 ActorScriptIfSecondAnywhere(u16 x, u16 y);
u16 ActorScriptIfSecondBeyond64(u16 x, u16 y);
u16 ActorScriptIfSecondAt16(u16 x, u16 y);
u16 ActorScriptIfSecondAt32(u16 x, u16 y);
u16 ActorScriptIfSecondAt48(u16 x, u16 y);
u16 ActorScriptIfSecondAt64(u16 x, u16 y);
u16 ActorScriptIfSecondWithin32(u16 x, u16 y);
u16 ActorScriptIfSecondWithin48(u16 x, u16 y);
u16 ActorScriptIfSecondWithin64(u16 x, u16 y);
u16 ActorScriptFirstTargetHeroAt16(u16 y);
u16 ActorScriptFirstTargetHeroAt32(u16 y);
u16 ActorScriptFirstTargetHeroAt48(u16 y);
u16 ActorScriptFirstTargetHeroAt64(u16 y);
u16 ActorScriptFirstTargetHeroBeyond64(u16 y);
u16 ActorScriptFirstTargetHeroWithin32(u16 y);
u16 ActorScriptFirstTargetHeroWithin48(u16 y);
u16 ActorScriptFirstTargetHeroWithin64(u16 y);
u16 ActorScriptFirstTargetEnemyAt16(u16 y);
u16 ActorScriptFirstTargetEnemyAt32(u16 y);
u16 ActorScriptFirstTargetEnemyAt48(u16 y);
u16 ActorScriptFirstTargetEnemyAt64(u16 y);
u16 ActorScriptFirstTargetEnemyWithin32(u16 y);
u16 ActorScriptFirstTargetEnemyWithin48(u16 y);
u16 ActorScriptFirstTargetEnemyWithin64(u16 y);
u16 ActorScriptFirstTargetPersonAt16(u16 y);
u16 ActorScriptFirstTargetPersonAt32(u16 y);
u16 ActorScriptFirstTargetPersonAt48(u16 y);
u16 ActorScriptFirstTargetPersonAt64(u16 y);
u16 ActorScriptFirstTargetPersonWithin32(u16 y);
u16 ActorScriptFirstTargetPersonWithin48(u16 y);
u16 ActorScriptFirstTargetPersonWithin64(u16 y);
u16 ActorScriptFirstTargetSelf(u16 y);
u16 ActorScriptFirstTargetCopy(u16 y);
u16 ActorScriptFirstTargetNone(u16 y);
u16 ActorScriptSecondTargetHeroAt16(u16 y);
u16 ActorScriptSecondTargetHeroAt32(u16 y);
u16 ActorScriptSecondTargetHeroAt48(u16 y);
u16 ActorScriptSecondTargetHeroAt64(u16 y);
u16 ActorScriptSecondTargetHeroBeyond64(u16 y);
u16 ActorScriptSecondTargetHeroWithin32(u16 y);
u16 ActorScriptSecondTargetHeroWithin48(u16 y);
u16 ActorScriptSecondTargetHeroWithin64(u16 y);
u16 ActorScriptSecondTargetEnemyAt16(u16 y);
u16 ActorScriptSecondTargetEnemyAt32(u16 y);
u16 ActorScriptSecondTargetEnemyAt48(u16 y);
u16 ActorScriptSecondTargetEnemyAt64(u16 y);
u16 ActorScriptSecondTargetEnemyWithin32(u16 y);
u16 ActorScriptSecondTargetEnemyWithin48(u16 y);
u16 ActorScriptSecondTargetEnemyWithin64(u16 y);
u16 ActorScriptSecondTargetPersonAt16(u16 y);
u16 ActorScriptSecondTargetPersonAt32(u16 y);
u16 ActorScriptSecondTargetPersonAt48(u16 y);
u16 ActorScriptSecondTargetPersonAt64(u16 y);
u16 ActorScriptSecondTargetPersonWithin32(u16 y);
u16 ActorScriptSecondTargetSelf(u16 y);
u16 ActorScriptSecondTargetCopy(u16 y);
u16 ActorScriptSecondTargetNone(u16 y);
u16 ActorScriptSetChargeFromCounter(u16 y);
void ActorScriptReloadWeapon(u16 x);
u16 ActorScriptSwapWeapon(u16 y);
u16 ActorScriptSetFirstCounter(u16 y);
u16 ActorScriptSetSecondCounter(u16 y);
u16 ActorScriptSetThirdCounter(u16 y);
u16 ActorScriptSetFourthCounter(u16 y);
u8 ActorScriptRollCounter(u16 y);
u16 ActorScriptRollFirstCounter(u16 y);
u16 ActorScriptRollSecondCounter(u16 y);
u16 ActorScriptRollThirdCounter(u16 y);
u16 ActorScriptRollFourthCounter(u16 y);
u16 ActorScriptIfFirstCounterIs(u16 y);
u16 ActorScriptIfSecondCounterIs(u16 y);
u16 ActorScriptIfThirdCounterIs(u16 y);
u16 ActorScriptIfFourthCounterIs(u16 y);
u16 ActorScriptIfFirstCounterIsNot(u16 y);
u16 ActorScriptIfSecondCounterIsNot(u16 y);
u16 ActorScriptIfThirdCounterIsNot(u16 y);
u16 ActorScriptIfFourthCounterIsNot(u16 y);
u16 ActorScriptIfFirstCounterAtMost(u16 y);
u16 ActorScriptIfSecondCounterAtMost(u16 y);
u16 ActorScriptIfThirdCounterAtMost(u16 y);
u16 ActorScriptIfFourthCounterAtMost(u16 y);
u16 ActorScriptIfFirstCounterAtLeast(u16 y);
u16 ActorScriptIfSecondCounterAtLeast(u16 y);
u16 ActorScriptIfThirdCounterAtLeast(u16 y);
u16 ActorScriptIfFourthCounterAtLeast(u16 y);
u16 ActorScriptIfNamedAt16(u16 y);
u16 ActorScriptIfNamedAt32(u16 y);
u16 ActorScriptIfNamedAt48(u16 y);
u16 ActorScriptIfNamedAt64(u16 y);
void ActorScriptIfNamedNotAt16(u16 y);
void ActorScriptIfNamedNotAt32(u16 y);
void ActorScriptIfNamedNotAt48(u16 y);
void ActorScriptIfNamedNotAt64(u16 y);
u16 ActorScriptSetCharge(u16 y);
u16 ActorScriptWalkToFirst(u16 x, u16 y);
u16 ActorScriptWalkToSecond(u16 x, u16 y);
struct r_a16_y16 ActorScriptWalkFromFirst(u16 x, u16 y);
struct r_a16_y16 ActorScriptWalkFromSecond(u16 x, u16 y);
u16 ActorScriptWalkToFirstStraight(u16 x, u16 y);
struct r_a16_y16 ActorScriptWalkFromFirstStraight(u16 x, u16 y);
u16 ActorScriptWalkToFirstSlanting(u16 x, u16 y);
struct r_a16_y16 ActorScriptWalkFromFirstSlanting(u16 x, u16 y);
u16 ActorScriptWalkOn(u16 y);
u16 ActorScriptWalk(u16 y);
u16 ActorScriptIfPlayerFarOrCalm(u16 y);
u16 ActorScriptIfPlayerNearInFight(u16 y);
u16 ActorScriptStand(u16 y);
u16 ActorScriptStrike(u16 y);
u16 ActorScriptStrikePlain(u16 y);
u16 ActorScriptStrikeWith(u16 y);
u16 ActorScriptOrder3(u16 y);
u16 ActorScriptOrder7(u16 y);
u16 ActorScriptOrder6(u16 y);
u16 ActorScriptVanish(u16 y);
u16 ActorScriptPose(u16 y);
void ActorScriptStartSpell(u16 y);
bool ActorScriptSpellPaid(u16 y);
u16 ActorScriptCastOnSecond(u16 y);
u16 ActorScriptCastOnSide(u16 y);
u16 ActorScriptChangeKind(u16 y);
u16 ActorScriptChangeSprite(u16 y);
u16 ActorScriptSound(u16 y);
u16 ActorScriptOrder82(u16 y);
void ActorScriptCallChest(u16 x, u16 y);
u16 ActorScriptChestSpring(u16 x, u16 y);
u16 ActorScriptNameFirstTarget(u16 y);
u16 ActorScriptNameSecondTarget(u16 y);
u16 ActorScriptFindValue(u16 x, u16 y);
u16 ActorScriptIfBitsClear(u16 x, u16 y);
u16 ActorScriptIfBitsSet(u16 x, u16 y);
u16 ActorScriptIfAtLeast(u16 x, u16 y);
u16 ActorScriptIfAtMost(u16 x, u16 y);
u16 ActorScriptIfWordBitsClear(u16 x, u16 y);
u16 ActorScriptIfWordBitsSet(u16 x, u16 y);
u16 ActorScriptIfWordAtLeast(u16 x, u16 y);
u16 ActorScriptIfWordAtMost(u16 x, u16 y);
u16 ActorScriptSetBits(u16 x, u16 y);
u16 ActorScriptKeepBits(u16 x, u16 y);
u16 ActorScriptSetValue(u16 x, u16 y);
u16 ActorScriptIfMoved(u16 y);
u16 ActorScriptIfNotMoved(u16 y);
u16 ActorScriptKeepPlace(u16 y);
u16 ActorScriptIfOnScreen(u16 x, u16 y, bool v);
u16 ActorScriptIfOffScreen(u16 x, u16 y, bool v);
u16 ActorScriptIfChargeWanted(u16 y);
u8 ActorScriptHeroFollows(u16 x, u16 y);
void ActorScriptTurnRound(u16 y);
struct r_a16_y16 ActorScriptStep(u16 y, bool v);
void ActorScriptWalkAhead(u16 y);
u16 ActorScriptRun(u16 x, bool v);
struct r_a16_y16 ActorScriptHeroValues(u16 a, u16 y);
struct r_a16_y16 ActorScriptStart(u16 a, u16 x);
struct r_a16_y16 ActorScriptRestartKind(u16 a, u16 x);
struct r_a16_y16 ActorScriptInterrupt(u16 a, u16 x);
u8 SpriteRandom(void);
u16 SpriteHighestBit(u16 x);
void SpriteSpareHighestBit1(u16 x);
void SpriteSpareRandom1(void);
void SpriteSpareHighestBit2(u16 x);
void SpriteSpareRandom2(void);
void SpriteSpareHighestBit3(u16 x);
void EffectDoorKind3Open(u16 y);
u16 EffectDoorKind3Step(u16 x);
void EffectDoorKind3Close(u16 x);
void EffectQueueOpen(u16 a);
void EffectQueueClose(void);
void EffectQueueTakeCounter(void);
u16 EffectQueueTakeRecord(u16 a);
void EffectQueueDropRecord(u16 x);
u16 EffectQueueAdd(u16 x);
u16 EffectQueueFlush(void);
void EffectQueueReady(void);
u16 EffectQueueSendNow(u16 x);
u16 EffectQueueSend(u16 x);
u16 EffectQueueClear(u16 x);
void EffectDoorKind0Open(u16 y);
u16 EffectDoorKind0Step(u16 x);
void EffectDoorKind0Close(u16 x);
void EffectDoorKind2Open(u16 y);
void EffectDoorKind2Close(u16 x);
u16 EffectDoorKind2Step(u16 x);
void EffectDoorStarOpen(u16 y);
void EffectDoorStarClose(u16 x);
u16 EffectDoorStarStep(u16 x);
void EffectStarOpenFar(u16 y);
void EffectStarOpen(u16 y);
u16 EffectStarMake(u16 a, u16 x);
void EffectStarCloseFar(u16 x);
void EffectStarClose(u16 x);
u16 EffectStarDraw(u16 x);
u16 EffectStarPlace(u16 x, u16 y);
u16 EffectStarStepFar(u16 x);
u16 EffectStarStep(u16 x);
u16 EffectDoorMemoryTake(u16 a, u16 x);
void EffectDoorMemoryGive(u16 x);
u16 EffectDoorSpriteTake(u16 a, u16 x);
void EffectDoorSpriteShow(u16 x);
void EffectDoorSpriteGive(u16 x);
void EffectDoorSpriteHide(u16 x);
u16 EffectDoorPicturesOpen(u16 x, u16 y);
struct r_a16_x16 EffectDoorPieceDraw(u16 x, u16 y, u16 stack4, u16 stack6);
struct r_a16_x16 EffectDoorActorPlace(u16 a, u16 x);
void EffectDoorSpritesTake(u16 a, u16 x);
void EffectDoorSpritesGive(u16 a, u16 x);
void EffectDoorSound(u16 a);
u16 EffectDoorCosine(u16 a, u16 x);
struct r_a16_x16 EffectDoorSine(u16 a, u16 x);
u16 EffectDoorLongSine(u16 a, u16 x);
u16 EffectDoorLongCosine(u16 a, u16 x);
u16 EffectDoorRandomBelow(u16 a);
u16 EffectDoorRegisterTake(u8 a);
void EffectDoorRegisterAdd(u16 x);
void EffectDoorKind4Open(u16 y);
void EffectDoorKind4Close(u16 x);
u16 EffectDoorKind4Step(u16 x);
void EffectBlankTake(void);
void EffectBlankGive(void);
void EffectBlankHandler(void);
u16 EffectWaitBlank(void);
void EffectUnpackPictures(u16 a, u16 x, u16 y);
void EffectSendPictures(u16 a, u16 x, u16 y);
void EffectPalettesDrop(u16 a, u16 x);
void EffectPalettesForBoss(u16 a, u16 x, u16 y);
void EffectPalettesForTargets(u16 a, u16 x, u16 y);
void EffectPalettesChoose(u16 a, u16 x, u16 y);
void EffectScreenColoursKeep(void);
void EffectScreenColoursRestore(void);
u16 EffectColoursOpen(u16 x, u16 y);
void EffectColoursClose(u16 x, u16 y);
void EffectColoursNextOfFive(u16 x, u16 y);
void EffectColoursNextOfThree(u16 x, u16 y);
void EffectColoursTurn(u16 x, u16 y);
void EffectBlendFlicker(u16 x, u16 y);
void EffectBlendRiseBlueGreen(void);
void EffectBlendFullBlueGreen(void);
void EffectBlendRise(void);
void EffectBlendRiseThenFall(u16 y);
void EffectBlendRiseHalf(void);
void EffectBlendFall(void);
void EffectColoursStay(void);
void EffectTargetColoursTurn(u16 x);
u16 EffectColoursStep(u16 x);
void EffectSoundPlay(u16 a);
void EffectSoundStart(u16 a, u16 x);
u16 EffectPicturesOpen(u16 x, u16 y);
u16 EffectSpritePieceDraw(u16 x, u16 y, u16 stack3, u16 stack5);
struct r_a16_x16 EffectActorPlace(u16 a, u16 x);
void EffectSpritesTake(u16 a, u16 x);
void EffectSpritesGive(u16 a, u16 x);
u8 EffectDirection(u16 y);
void EffectKeepVideoMemory(void);
void EffectRestoreVideoMemory(void);
u16 EffectOpen(u16 x);
u16 EffectClose(u16 x);
void EffectRun(u16 x);
void EffectMemoryOpen(u16 x);
u16 EffectMemoryFindBlocks(u16 a);
void EffectMemoryFreeBlocks(u16 x);
u16 EffectMemoryTake(u16 x);
u16 EffectMemoryTakeFilled(u16 a, u16 x);
void EffectMemoryGive(u16 x);
u16 EffectSpritesOpen(u16 a);
void EffectSpritesClose(void);
void EffectSpriteDraw(u16 x);
u16 EffectSpriteFindSingle(u16 a);
u16 EffectSpriteFindGroup(u16 a);
struct r_x16_drop EffectSpriteTake(u16 a, u16 x);
void EffectSpriteHide(u16 x);
void EffectSpriteFreeOne(u16 x);
void EffectSpriteFree(u16 x);
void EffectSpriteShow(u16 x);
u16 EffectSpriteQueueTable(u16 a);
u16 EffectPalettesOpen(void);
void EffectPalettesClose(void);
u16 EffectPaletteTake(u8 a);
void EffectPaletteGive(u16 x);
void EffectPaletteSend(u16 x);
void EffectPaletteFetch(u16 x);
void EffectPaletteCopyColours(u16 a, u16 x, u16 y);
void EffectPaletteTurnDown(u16 a, u16 x);
void EffectPaletteTurnUp(u16 a, u16 x);
void EffectPaletteNumber(void);
void EffectPaletteKeep(u16 x);
void EffectPaletteRestore(u16 x);
void EffectRegistersOpen(void);
void EffectRegistersReset(void);
u16 EffectRegistersShadow(void);
u16 EffectRegisterTake(u8 a);
void EffectRegisterGive(u16 x);
void EffectRegisterAdd(u16 x);
u16 EffectRegistersSend(u16 x);
u16 EffectRegistersNote(u16 x);
u16 EffectRandom(void);
u16 EffectRandomBelow(u16 a);
void EffectBitOf(u8 a);
u16 EffectHighestBit(u16 x);
void EffectMemoryFill(u8 a, u16 x, u16 y);
u16 EffectMemoryCopy(u16 a, u16 x, u16 y);
void EffectMemoryCopyFar(u16 stack3, u16 stack5, u16 stack7, u16 stack9);
void EffectSignExtend(u16 a);
void EffectDoorKind6Open(u16 y);
void EffectDoorKind6Close(u16 x);
u16 EffectDoorKind6Step(u16 x);
void EffectDoorSpareOpen(u16 y);
void EffectDoorSpareClose(u16 x);
u16 EffectDoorSpareStep(u16 x);
void EffectWanderersOpen(void);
void EffectWanderersReserve(void);
void EffectWanderersUpdate(void);
struct r_a16_x16 EffectSineOf(u16 a, u16 x);
u16 EffectCosineOf(u16 a, u16 x);
struct r_a16_x16 EffectSineTimes(u16 a, u16 x);
u16 EffectCosineTimes(u16 a, u16 x);
u16 EffectSineTimesLong(u16 a, u16 x);
u16 EffectCosineTimesLong(u16 a, u16 x);
void BootUnpack(u16 a, u16 x, u16 y);
void BootTitleFirst(void);
void BootTitleSecond(void);
void BootTitleUnpack(void);
struct r_a16_y8 EventDoorStart(u16 a, u8 y);
u16 EffectDoorObjectOrder(u16 a, u16 x);
void EffectDoorUnpackTiles(u16 a, u16 x, u16 y);
void EffectDoorHoldAnimation(u8 a, u16 x);
struct r_a16_x8_y8 EffectDoorCastSpell(u16 x, u8 y);
void EffectDoorScreenCall(void);
u16 EffectShowNumber(u8 a, u16 x, u16 y);
void EffectScreenCall(void);
void EffectHoldAnimation(u8 a, u16 x);
struct r_a16_x8_y8 EffectCastSpell(u16 x, u8 y);
struct r_a16_x16_y16_v ObjectTurnRules(u16 a, u16 x, u16 y, bool v);
struct r_a16_x16_y16_v ObjectTurnBefell(u8 a, u16 x, u16 y, bool v);
struct r_a16_x16_y16_v EffectNumberStart(u16 a, u16 x, u16 y, bool v);
struct r_a16_x16_y8 EffectScriptStep(u16 a, u16 x, u8 y);
struct r_a16_x16_y8 EffectScriptOnTarget(u16 a, u16 x, u8 y);
struct r_a16_v MagicTargetRestore(u16 y);
struct r_a16_x16_y8 EffectScriptCasting(u16 a, u16 x, u8 y);
struct r_a16_y8 EffectScriptShots(u16 a, u16 x, u8 y);
struct r_a16_y8_c EffectScriptFrame(u16 a, u16 x, u8 y);
struct r_y8_c EffectScriptOver(u16 s1);
struct r_y8_c_drop EffectScriptOrder(u8 a, u16 x, u8 y);
u16 ObjectEffectMove(u16 x, u16 y);
struct r_a16_y16_v EffectNumberList(u16 x);
void EffectNumberDigits(u16 x);
u8 EffectNumberDivideByte(u8 a);
u8 EffectNumberDivide(void);
void EffectNumberOneDigit(void);
void EffectNumberTwoDigits(u16 x);
u16 EffectTilesEmpty(u16 x);
u16 EffectNumberColours(u16 x);
struct r_a16_y16 EffectColoursLoad(u8 a, u16 x);
struct r_a16_x16_y16 EffectColoursOfEffect(void);
struct r_a16_x16_y16 EffectColoursOfWeapon(void);
void EffectPictureDigits(u16 x);
struct r_a16_x16_y16_c_v EffectPictureCast(u16 x);
struct r_c_v EffectPictureGather(void);
void EffectPictureGatherFar(void);
struct r_x16_v EffectPictureOfSpell(u16 a, u16 x);
struct r_x16_c_v EffectPictureOpen(u16 a);
struct r_c_v EffectPictureOfItem(u16 x, u16 y);
struct r_a16_c_v EffectSpellLookOf(u16 x, bool v);
struct r_a16_c_v EffectSpellLook(u16 a, bool v);
struct r_a16_x16_y16_c_v MagicSpellLetGo(u16 a, u16 x, u16 y, bool c);
struct r_a16_x16_y16_c_v MagicSpellRelease(u16 x);
struct r_a16_x16_y16_c_v MagicTargetBegin(u16 a, u16 x, u16 y, bool c, bool v);
u16 MagicPlaceBeforeCaster(u16 x);
struct r_a16_x16_y16_v MagicSpellGather(u16 a, u16 x, u16 y);
struct r_a16_y8 MagicTrailAim(u16 x);
struct r_a16_y8 MagicTrailPoint(u16 x);
struct r_a16_c MagicTrailPrepare(u16 x);
struct r_a16_y8 MagicTrailTurn(u16 x, u8 y);
struct r_a16_x16_c MagicShotsPrepare(u16 x);
struct r_a16_x16_y16_c_v MagicSpellWithoutFlight(u16 a);
struct r_a16_y16_c_v MagicSpellLandNext(u16 a, u16 x);
struct r_a16_y16_c_v MagicSpellLand(u16 a, u16 x, u16 y);
u16 MagicShotsMove(u16 x, u16 y);
struct r_a16_x16_y16_c_v MagicWeaponBack(u16 a, u16 x, u16 y);
void MagicWeaponBackNothing(void);
u8 MagicWeaponBackMark(u16 x);
u16 MagicShotsFly(u16 x, u16 y);
u16 MagicShotFly(u16 x, u16 y);
bool MagicShotSteer(u16 y);
struct r_a8_x16_c MagicGatherSpot(void);
u16 MagicGatherSpark(u16 x, u16 y);
struct r_x16_c MagicShotSprites(u16 x, u16 y);
u16 MagicShotHeading(u8 a, u16 x);
u16 MagicLandedMove(u16 x, u16 y);
struct r_a16_x8 MagicShotTurnPictures(u16 x);
struct r_a16_x16_y16_v ObjectConditionChanged(u16 a, u16 x, u16 y, bool v);
struct r_a16_y16_v ObjectClearAction(u16 a, u16 x, u16 y);
void ScreenSendObjectTiles(void);
void ScreenSendBossFirst(void);
void ScreenSendBossSecond(void);
void ScreenSendBossThird(void);
void ScreenSendBossRecord(u16 x);
void ScreenSendHeroBodies(void);
void ScreenSendHeroHeld(void);
void ScreenSendEnemyFirst(void);
void ScreenSendEnemyFirstHeld(void);
void EnemyTilesSendSecondBig(void);
void EnemyTilesSendSecondHeld(void);
void EnemyTilesSendThirdBig(void);
void EnemyTilesSendThirdHeld(void);
void EnemyTilesSendSmallFirst(void);
void EnemyTilesSendSmallMiddle(void);
void EnemyTilesSendSmallLast(void);
u8 MapPicturesTurn(u8 a, u8 y);
u8 MapPictureNextFrame(u8 x, u8 y);
u16 MapPicturesSetUp(u16 a);
struct r_a16_y16 MapPictureMakeRecord(u8 a, u16 y);
u16 MapTilesSetUp(u16 a);
u16 MapTileSetUp(u16 x);
void MapTileRollLeftFirstBytes(void);
void MapTileRollRightFirstBytes(void);
u16 MapTileRollLeftLastBytes(void);
u16 MapTileRollRightLastBytes(void);
void MapTileRollLeft(void);
void MapTileRollRight(void);
u16 MapTileFramesEnd(void);
void MapTileRollUpOddDots(void);
void MapTileRollUpEvenDots(void);
void MapTileRollDownOddDots(void);
void MapTileRollDownEvenDots(void);
u16 MapTileWaveUpright(void);
void MapTilePairTranspose(void);
u8 MapTilePlaneTranspose(u8 y);
void MapTileDealBits(u8 a);
u16 MapTileWave(void);
u16 MapTileWarp(u8 x);
u16 MapTileWarpPlanes(u8 x);
u8 MapTileWarpRow(u8 a, u8 x);
struct r_a8_y16 ObjectFindDetour(u16 y);
struct r_a8_y16 ObjectDetourAcross(u16 x);
struct r_a8_y16_c ObjectDetourLookLeft(void);
struct r_a8_y16_c ObjectDetourLookRight(void);
struct r_a8_y16_c ObjectDetourLookColumn(u8 a);
struct r_a8_y16_c ObjectDetourLookBoth(void);
struct r_a8_y16_c ObjectDetourLookCell(u16 y);
struct r_a8_y16 ObjectDetourUpDown(u16 x);
struct r_a8_y16_c ObjectDetourLookUp(void);
struct r_a8_y16_c ObjectDetourLookDown(void);
struct r_a8_y16_c ObjectDetourLookRow(u8 a);
u8 ObjectDetourTurnBack(u16 x);
bool ObjectCheckStep(void);
bool ObjectCheckAcross(bool c);
bool ObjectCheckUpDown(bool c);
bool ObjectCheckEdges(void);
bool ObjectCheckSlanting(void);
void ObjectCheckBothUnused(void);
bool ObjectProbeLeftwards(void);
bool ObjectProbeUpwards(void);
u8 MapAnimateTiles(u8 y);
u8 MapTileNextFrame(u8 x, u8 y);
u16 MapTilesSwayLeft(void);
u16 MapTilesSwayRight(void);
u16 MapTilesAllLeft(void);
u16 MapTilesAllRight(void);
u16 MapTilesMoveByKind(u8 a);
void MapTileEvenRowsLeft(void);
void MapTileEvenRowsRight(void);
void MapTileOddRowsLeft(void);
void MapTileOddRowsRight(void);
void MapTileAllRowsLeft(void);
bool MapTileAllRowsRight(void);
void MapTileEvenRowsMirror(void);
void MapTileOddRowsMirror(void);
void MapTileAllRowsMirror(void);
u16 MapTileMirrorBits(u16 a);
u16 MapTilesCloseList(void);
void MapTileRollUp(void);
void MapTileRollDown(void);
void ObjectTilesUnpackBySet(u16 a, u16 x, u16 y);
struct r_c_v ObjectTilesUnpack(u8 a, u16 x, u16 y);
struct r_c_v ObjectTilesColoursFirst(u16 x, u16 y, u8 db);
struct r_c_v ObjectTilesColoursSecond(u16 x, u16 y, u8 db);
struct r_c_v ObjectTilesColoursThird(u16 x, u16 y, u8 db);
void ObjectColoursStopSpecial(u16 x);
struct r_a16_y16_v ObjectColoursMarkHero(u16 a, u16 x, u16 y, bool c, bool v);
struct r_a16_y16_v ObjectColoursPutRow(u16 x);
bool ObjectColoursRestOfY(u8 a, u16 y);
bool ObjectDropAttack(u8 a, u16 x);
struct r_a16_y16_v ObjectBringToRest(u16 a, u16 x, u16 y);
struct r_a16_y16_v ObjectColoursRest(u16 a, u16 x, u16 y);
struct r_a8_v ObjectStartRecharge(u16 x);
void ScreenRunEffect(u16 x);
u16 ObjectColoursOrder(u16 a, u16 x);
void MenuOpenRing(u16 x, u16 y);
void ScreenKeepColoursFar(void);
void ScreenKeepColours(void);
struct r_a16_y16_v MapNoteReturnFar(void);
struct r_y16_v MapNoteReturnAndKeep(void);
struct r_a16_y16_v MapNoteReturn(void);
void MapNoteObjectPlace(u16 x);
void MapRecallReturn(void);
void MapScrollAsNoted(void);
void ObjectMeetAll(void);
void ObjectMeetHero(u16 x);
void ObjectMeetPeaceful(u16 x, u16 y);
void ObjectMeetEnemy(u16 x, u16 y);
void ObjectMeet(u16 x, u16 y);
bool ObjectMarkTouchFacing(u16 x, u16 y);
bool ObjectMarkTouch(u16 x, u16 y, bool c);
void ObjectStrike(u16 x, u16 y);
void ObjectAskSound(u8 a, u16 x);
void ObjectAskSoundFar(u8 a, u16 x);
void MapStrikeField(u16 x);
bool ObjectBoxesApart(void);
struct r_a16_y16_v ObjectOrderLong(u8 a, u16 x);
u8 ObjectSoundSide(u16 x, bool z);
u8 ObjectSoundSideOwn(u16 x);
u8 ObjectSoundSideJoin(u8 a);
struct r_a16_y16 ObjectOrderMiddle(u8 a, u16 x);
struct r_a16_y16_c_v ObjectOrderShort(u8 a, u16 x, u16 y, bool v);
struct r_a16_y16_c_v ObjectDoShortOrder(u16 a, u16 x, u16 y, bool v);
struct r_a16_y16_v ObjectOrderPair(u8 a, u16 x, bool v);
struct r_a16_y16_c_v ObjectDoPairOrder(u16 a, u16 x, u16 y, bool v);
struct r_a16_y16 ObjectRestoreColours(u16 x);
struct r_a16_y16_c_v ObjectShowColourSet(u16 x);
struct r_x16_y16_v ObjectObeyScript(u16 x, bool v);
u8 ObjectWalkFacing(u16 x);
void MenuActionStart(void);
void MenuActionShowWeapon(u8 a);
void MenuActionItem(void);
void MenuActionMagic(void);
void MenuActionGiveItem(void);
void PartyEnterMap(void);
u16 PartyWalkIn(u16 a);
void PartyStartScripts(u16 a);
u16 PartyStartScript(u16 a, u16 x);
u16 PartyWalkInSteps(u8 a);
u16 PartyWalkInTop(void);
u16 PartyWalkInBottom(void);
u16 PartyWalkInLeft(void);
u16 PartyWalkInRight(void);
void PartyWalkInStart(u16 a);
u8 PartyPlayerOfHero(u8 a);
u16 ObjectLookUpGroundFar(u16 x);
u16 ObjectLookUpGroundParty(void);
u16 ObjectLookUpGround(u16 x);
void PartySetColourPlaces(void);
void ObjectCopyKindValuesFar(u16 x);
void ObjectCopyKindValues(u16 x);
void ObjectLoadColoursFar(u16 x);
bool ObjectLoadColours(u16 x, bool v);
void PartyPlaceHero(u16 x);
u8 ScreenHealthRebuildFar(void);
void ScreenHealthRebuildShown(void);
bool ScreenAwaitBlank(void);
u8 ScreenHealthRebuild(void);
void ScreenHealthDrawFrames(void);
void ScreenHealthDrawFrame(u8 a, u16 x, u8 y);
void ScreenHealthClearUnled(void);
void ScreenHealthClearLine(void);
void ScreenHealthResetGauges(void);
struct r_a16_y16_v ScreenHealthShow(u16 a, u16 y);
void ScreenHealthWriteFar(void);
struct r_a16_y16_v ScreenHealthWrite(u16 a, u16 y, bool v);
struct r_a16_y16_v ScreenHealthWriteHero(u8 a, u16 x);
struct r_y16_v ScreenHealthNumber(u16 a);
u8 ScreenDivideByTen(u16 y);
struct r_a8_x16_y16_v ObjectChooseAttack(u16 x, bool c);
struct r_a8_y16 ObjectChooseTarget(u16 x, bool c);
void ScreenIconsDrawFar(void);
void ScreenIconsDraw(void);
void ScreenIconDraw(u16 a, u16 y);
void ScreenIconsSendFar(void);
void ScreenIconsRefreshFar(void);
void ScreenIconsRefresh(void);
u8 ScreenIconsSend(void);
u8 ScreenIconSend(u8 a);
void ScreenIconSendTile(u16 a);
struct r_a16_y8 EventStartFromActor(u16 a, u8 y);
struct r_a16_y16_v EventStartFar(u16 a, u16 y, bool v);
struct r_a16_y16_v EventStart(u16 a, u16 y, bool v);
void EventRunFar(u8 y);
void EventRun(u8 y);
void EventOrderEnd(void);
void EventOrderPause(void);
void EventOrderReturn(u8 y);
void EventOrderGather(void);
void EventOrderPartyShow(void);
void EventOrderPartyHold(void);
void EventOrderPartyFree(void);
void EventPassByte(void);
void EventOrderWaitActors(void);
void EventOrderActorsAgain(u8 a);
void EventActorAgain(u16 x);
void EventOrderMapPiecesAll(void);
void EventOrderKeepDoor(void);
void EventOrderForgetDoor(void);
void EventOrderKeptDoor(void);
void EventOrderRingSecond(u8 y);
void EventOrderRingThird(u8 y);
void EventPassDoorOrder(void);
void EventOrderJump(u8 y);
void EventOrderDoor(void);
void EventOrderPlaceAndEnd(void);
void EventOrderPlace(void);
void EventOrderGive(void);
void EventOrderSpecial(u8 x);
void EventOrderCall(u8 y);
void EventOrderWait(u16 a);
void EventOrderFlagUp(u8 y);
void EventOrderFlagDown(u8 y);
void EventSetFlagAndRun(u8 x, u8 y);
void EventOrderJoin(void);
void EventOrderLeave(void);
void EventOrderEffect(u8 y);
void EventOrderShop(void);
void EventOrderHeal(void);
struct r_y16_v EventCure(u16 x, u16 y, bool v);
void EventOrderFlagSet(void);
void EventOrderAnimate(void);
struct r_x16_y8_v EventStartAnimation(void);
void EventOrderWalk(void);
void EventOrderBackColour(void);
void EventOrderAnimateFree(void);
void EventOrderShowHealth(void);
void EventOrderMoney(void);
void EventOrderIfHeroLeads(u8 a);
void EventOrderSetValue(void);
void EventOrderSetFrame(void);
void EventOrderIfPlayer(u8 y);
void EventOrderIfPlayers(void);
void EventOrderNothing3D(void);
void EventOrderNothing3E(void);
void EventOrderNothing3F(void);
void EventOrderSound(void);
void EventOrderMapPiece(void);
void EventOrderIfFlag(void);
void EventOrderFlagBits(void);
void EventFlagBits(u8 y);
void EventPassFive(u8 y);
void EventGoOnAt(u16 a, u8 y);
void EventOrderNothing44(void);
void EventOrderNothing45(void);
void EventOrderNothing46(void);
void EventOrderNothing47(void);
void EventOrderTwoFlags(void);
void EventOrderIfValue(void);
void EventOrderNothing4F(void);
void EventOrderText(void);
void ScreenWindowColoursFar(void);
void ScreenWindowColours(void);
void EventWaitGather(u8 y);
void EventWaitText(u8 y);
void EventWaitFrames(u8 y);
void EventWaitButton(u8 y);
void EventWaitNothing(u8 y);
void EventWaitActors(u8 a, u8 y);
void EventWaitScroll(u8 y);
void EventWaitSpare(u8 y);
struct r_a16_y16 EventHaltHero(u16 x);
void ScreenAfterRing(void);
void ScreenBeforeRing(void);
u16 MapLoadTilesAndColours(void);
u16 MapLoadTileSet(void);
u16 MapLoadTileRun(u16 a, u16 y);
void MapLoadMovingTiles(void);
void MapLoadTileColours(void);
void MapLoadLineTiles(void);
void MapLoadShadows(void);
void MapLoadStatusTiles(void);
void MapLoadShiftedShape(void);
void MapShiftShapeLeft(u8 x, u8 y);
struct r_x8_y8 MapShiftShapeRight(u8 x, u8 y);
void FlightLoadPictures(void);
void FlightLoadGround(void);
void FlightLoadFlyer(void);
void FlightLoadColoursFar(void);
void FlightLoadColours(void);
void FlightSendAllColours(void);
void FlightLoadHorizon(void);
void FlightSendByDma(u16 a, u16 x, u16 y);
void FlightKeepGroundPictures(void);
void FlightSettleLastTile(void);
void FlightLoadHeroes(void);
void FlightMakeHeroFrames(void);
void FlightMakeHeroFrame(u16 x);
void FlightSendHeroTiles(void);
void FlightSendEightTiles(u16 y);
void FlightKeepHeroPieces(u16 x);
void FlightLoadHeroColours(void);
void FlightLoadObjectColours(u8 a, u16 y);
void PartyShiftLeft(void);
void MapSetScreenModeFar(void);
void MapSetScreenMode(void);
void FlightCompassLoad(void);
void FlightCompassDraw(void);
u16 FlightCompassDrawMark(u16 a, u16 x, u16 y);
void ScreenAfterMenu(void);
void ScreenRestoreMap(void);
struct r_a16_x16_y16 ActorDoorBigSetup(u8 x);
struct r_a16_x8_y8 ActorDoorRunAll(u16 y);
u8 ActorDoorShowOne(u16 x);
void ActorDoorBlank(void);
u8 ActorDoorStepBetween(void);
void ActorDoorReset(u16 a);
void ActorDoorBigReload(void);
void ActorDoorBarHeroes(void);
struct r_a16_y8 ActorDoorMarkGone(void);
void ActorResetAll(u16 a);
struct r_a16_x16_y16 ActorSetupBigEnemies(u8 x);
void ActorReloadBigEnemy(void);
void ActorReloadColours(void);
struct r_a16_x8_y8 ActorRunFrame(u16 y);
u8 ActorShowOneFar(u16 x);
u8 ActorStepBetweenFar(void);
void ActorBlankTransfers(void);
void ActorBarHeroes(void);
struct r_a16_y8 ActorMarkGone(void);
u8 ScreenSendLayerMap(void);
u8 ScreenSendTurnLayer(void);
bool ActorWasStruck(u16 x);
bool ActorTakeSecondMark(u16 x);
struct r_a8_x16_y16 EnemyCheckStruck(u16 y);
struct r_a8_x16_y16_c EnemyFindStriker(u16 y);
u16 EnemyCheckStrikes(u16 y);
struct r_x16_y16_c EnemyFindStruckHero(u16 y);
struct r_a8_c ActorBlowMeetsBody(void);
struct r_y16_c EnemyGuardStopsBlow(u16 a);
bool ActorBlowMeetsGuard(void);
struct r_a16_y16_c ActorHeroOutOfHeight(void);
struct r_a16_c ActorHeightsApart(void);
struct r_a8_y16_c EnemyLayOutBody(u16 x, u16 y);
struct r_y16_c EnemyLayOutBlow(u16 x, u16 y);
struct r_y16_c ActorLayOutHeroBody(u16 y);
struct r_y16_c ActorLayOutHeroBlow(u16 y);
struct r_a16_x16 ActorNearnessOfHero(u8 a);
struct r_a16_x16 ActorDistanceSteps(u8 a);
struct r_a16_x16 ActorDistanceToHero(u8 a);
struct r_a16_x16 ActorDistanceToRecord(u16 x);
struct r_a16_x16 ActorHeroDirection4(u8 a);
struct r_a16_x16 ActorHeroDirection8(u8 a);
u16 ActorHeroDirection256(u8 a);
void ActorHeroLossUnused(u8 a);
struct r_a16_x16 ActorOwnLoss(void);
void ActorHeroConditionUnused(u8 a, u16 y);
void ActorHeroChargeUnused(u8 a);
u16 ActorMoveChoosing(u16 a, u16 x);
void ActorMoveFineUnused(u16 a, u16 x);
struct r_a16_c EnemyDefeatBegin(void);
u16 EnemyDefeatFlash(u16 x);
void EnemyDefeatNothing(void);
bool EnemyDefeatVanish(void);
bool EnemyDefeatSparks(void);
u16 EnemyDefeatRunOwn(u16 a, u16 x);
bool EnemyDefeatVanishOwn(void);
#if !JP
void EnemyStartEvent(u16 a);
#endif
#if !JP
void EnemyMarkFirstPlayer(void);
#endif
void EnemyDefeatMakeFlash(void);
void ActorMakeFlashNear(void);
void ActorTurnRowColours(void);
#if !JP
void ActorSetPictureC7(u16 x);
#endif
void ActorClearMemory(void);
struct r_x16_c ActorMake(u16 x, u16 y);
struct r_x8_y16 ActorRunAll(u16 y);
struct r_x8_y16 ActorTakeTurn(u16 x, u16 y);
struct r_x8_y16 ActorEndTurn(u16 y, bool c, u16 s1);
struct r_x8_y16 ActorTurnOver(u16 y, u16 s1);
struct r_x8_y16 ActorNextTurn(u16 x, u16 y);
u16 ActorAfterRoutine(u16 x, u16 y);
u16 ActorCopyLineTable(void);
u16 ActorNoteDistances(u16 x);
u16 EnemyCheckBlows(u16 y);
void EnemyShowStruck(void);
bool ActorRunRoutine(u16 x, u16 y);
u8 ActorShowOne(u16 x);
void ActorPlaceLayer(u16 x);
u16 ActorRunColourOrders(u16 x);
u16 ActorColourOrder(u16 a, u16 x, u16 y);
void ActorRecolourPalette(u8 a);
u16 ActorTurnColours(u16 a, u16 x);
void ActorTurnPalette(u8 a);
u16 ActorColourFlashStart(u16 x, u16 y);
u16 ActorColourFlashEnd(void);
void ActorStep(u16 x);
void ActorFall(u16 x);
void ActorStopHeroes(u16 x);
void ActorStopHero(u16 y);
void ActorBarHero(void);
u8 ActorStepBetween(void);
void ActorSetAnimation(u16 a, u16 x);
u16 ActorAnimate(u16 x, u16 y);
u16 ActorReadAnimation(u16 x);
struct r_x16_y16 ActorAnimationCommand(u8 a, u16 y);
u16 AnimationTurnAcross(void);
u16 AnimationTurnDown(void);
u16 AnimationPlainAcross(void);
u16 AnimationPlainDown(void);
u16 AnimationMirrorAcross(void);
u16 AnimationMirrorDown(void);
struct r_x16_y16 AnimationMove(u16 y);
u16 ActorSlideDown(u16 x);
u16 ActorSlideAcross(u16 x);
struct r_x16_c ActorTouchesWall(u16 x);
void ActorNoteSquare(u16 x);
struct r_x16_c ActorTryWall(u16 x);
void ActorNoteBarredSide(u16 a);
struct r_x16_c ActorTouchesHero(u16 x);
struct r_x16_c ActorMeetsHero(u16 x, u16 y);
u16 AnimationNothing(void);
struct r_x16_y16 AnimationGoTo(u16 y);
struct r_x16_y16 AnimationSetNumber(u16 y);
struct r_x16_y16 AnimationChange(u16 y);
struct r_x16_y16 AnimationSound(u16 y);
struct r_x16_y16 AnimationSetBank(u16 y);
struct r_x16_y16 AnimationRepeat(void);
struct r_x16_y16 AnimationHeroPose(u16 y);
struct r_x16_y16 AnimationPlaceHero(u16 y);
struct r_x16_y16 AnimationHeroPush(u16 y);
struct r_x16_y16 AnimationHeroSpeed(u16 y);
struct r_x16_y16 AnimationAddActor(u16 y);
struct r_x16_y16 AnimationReadPlace(u16 y);
void AnimationClearLayer(void);
u16 AnimationFlickerOn(void);
u16 AnimationFlickerOff(void);
struct r_x16_y16 AnimationEvent(u16 y);
struct r_x16_y16 AnimationSetLine(u16 y);
struct r_x16_y16 AnimationShiftPicture(u16 y);
struct r_x16_y16 AnimationAddActorAs(u16 y);
u16 ActorAskTiles(u16 x);
u16 ActorAskTilesFirst(u16 x);
u16 ActorAskTilesSecond(u16 x);
bool ActorAskBlockFirst(u16 a);
bool ActorAskBlockSecond(u16 a);
void ActorBlockOfTile(u16 a);
bool ActorFindBlockFirst(void);
bool ActorFindBlockSecond(void);
struct r_a8_c ActorFindSlotFirst(void);
struct r_a8_c ActorFindSlotSecond(void);
bool ActorTakeSlotFirst(u8 a);
bool ActorTakeSlotSecond(u8 a);
u16 ActorMakePicture(u16 x);
u8 ActorMapPieces(void);
void ActorWriteMapPiece(void);
u16 ActorReadBoxes(u16 x);
void ActorMakeSprites(void);
void ActorSpriteAcross(void);
void ActorSpriteDown(void);
void ActorSpriteLook(void);
void ActorShow(void);
void ActorWriteSprites(u16 x);
void ActorPlaceOnScreen(u16 x);
bool ActorPieceInFront(void);
bool ActorPieceBehind(void);
bool ActorPieceAcross(u16 x);
bool ActorPieceDown(u16 x);
void ActorPieceTileInFront(u16 x);
void ActorPieceTileBehind(u16 x);
u16 ActorSetupRun(u16 a, u8 x);
u8 ActorSetupCommand(u8 a);
u8 ActorSetupColors(void);
void ActorSetupNothingFirst(void);
u8 ActorSetupActor(void);
void ActorSetupNothingSecond(void);
void ActorSetupClearActors(void);
void ActorSetupMusic(void);
u8 ActorSetupPictureToRam(void);
u8 ActorSetupPictureToVram(void);
void ActorSetupPutWord(void);
void ActorSetupSkipFirst(void);
void ActorSetupSkipSecond(void);
u8 ActorSetupPlacedActor(void);
u8 ActorPlaceFromMap(u16 x);
void ActorLoadColors(u16 a);
u8 ActorSetupBlankLayer(void);
void ActorSetupClearRecords(void);
u8 ActorSetupBoss(void);
u8 ActorSetupTurnPicture(void);
void ActorSetupClearTurnLayer(void);
void ActorSetupCall(void);
void ActorSetupJump(u16 a);
u8 ActorSetupTwicePackedPicture(void);
u8 ActorSetupTwicePackedTurnPicture(void);
void EffectUnpackPieces(u16 a);
void EffectUnpackNextPiece(void);
void EffectUnpackPiece(void);
void EffectUnpackEnd(void);
u16 ActorUnpackToRam(u16 a);
u16 ActorUnpackBytes(void);
u8 ActorUnpackToVram(u16 a);
u8 ActorUnpackVramBytes(void);
u8 ActorUnpackTurnPicture(u16 a);
u8 ActorUnpackTurnBytes(void);
u8 ActorUnpackTwiceToVram(u16 a);
u8 ActorUnpackTwiceTurnPicture(u16 a);
u8 EffectColorsLoad(u16 a, u16 x);
u16 EffectColorsSet(u16 a, u16 x);
u16 EffectColorsCopy(u16 a, u8 x);
void ActorSetupEmpty(void);
u16 EffectFadeStart(u16 a, u16 x, u16 y);
bool EffectFadeUpdate(u16 x);
bool EffectFadeSetSplit(void);
bool EffectFadeColorSplit(void);
void EffectColorsSplit(void);
bool EffectFadeSetDivideFirst(void);
bool EffectFadeSetDivideSecond(void);
bool EffectFadeSetDivideThird(void);
bool EffectFadeSetDivideFourth(void);
bool EffectFadeColorDivide(void);
bool EffectFadeColorWait(void);
void EffectFadeDivide(u16 x);
bool EffectFadeSetStep(void);
bool EffectFadeColorStep(void);
void EffectColorsAdd(void);
void EffectColorsJoin(void);
bool EffectFadeEnd(void);
struct r_a16_x16 ActorCosine(u16 a);
struct r_a16_x16 ActorSine(u16 a);
struct r_a16_x16 ActorSineTurn(u16 a);
struct r_a16_x16 ActorSineHalf(u16 a);
struct r_a16_x16 ActorSineQuarter(u16 a);
void ActorMultiplyBytes(void);
void ActorMultiplyWords(void);
void ActorMultiplyLongs(void);
void ActorMultiplySignedBytes(u16 x);
void ActorMultiplySignedWords(void);
void ActorMultiplySignedLongs(void);
void ActorMatrixMultiplyBytes(void);
void ActorMatrixMultiplyWords(void);
bool ActorDivideBytes(void);
struct r_x16_z ActorDivideWords(u8 x);
bool ActorDivideLongs(void);
void ActorDivideSignedBytes(void);
void ActorDivideSignedWords(void);
void ActorDivideSignedLongs(void);
void ActorSquareRoot(void);
u16 ActorDirectionOf4(void);
u16 ActorDirectionOf8(void);
u16 ActorDirectionOf256(void);
void ActorDirectionWay(void);
void ActorDirectionQuarter(void);
void ActorDirectionLengths(void);
void ActorDirectionPartOf2(void);
void ActorDirectionPartOf3(void);
void ActorDirectionPartOf64(void);
void ActorAimVector(void);
void ActorAimLength(void);
struct r_a16_x16_y16_z ActorRandom(u8 a);
struct r_a8_x8 ActorRandomByte(void);
u8 ActorRandomStep(u8 x);
void ActorRandomStart(u8 a);
void SoundActorOrderOne(u8 a);
void SoundActorEffect(u8 a, u16 x);
void SoundActorOrderPlain(u8 a);
void SoundActorOrderEighty(u8 a);
bool ActorShadowUpdate(u16 x);
bool ActorShadowStart(void);
bool ActorShadowWatch(void);
void ActorShadowMove(u16 x);
bool ActorFlashUpdate(u16 x);
bool ActorFlashStart(void);
bool ActorFlashWatch(void);
bool ActorCarriedUpdate(u16 x);
bool ActorCarriedStart(void);
bool ActorCarriedFollow(void);
struct r_a16_x16_y16 ActorFindNearestHero(void);
struct r_a16_y8 ActorFindFarthestHero(void);
void ActorFindAilingHero(void);
void ActorSpeedUpTowards(u16 x);
void ActorSpeedStraightAtHero(u16 a, u16 x);
void ActorSetAttackWait(u16 x);
void ActorMakeShadow(u16 a, u16 x);
u16 EnemyMakeSpellActor(u16 a, u16 x, u16 y);
u16 EnemyMakeFromDescription(u16 a);
bool EnemyHasFallen(u16 x);
bool EnemyMayGoOn(u16 x);
bool EnemyUpdate(u16 x);
bool EnemyStart(void);
bool EnemyNextScript(void);
bool EnemyReadStep(void);
bool EnemyPlayStep(void);
void EnemyLetSpellGo(void);
void EnemyRunStartRoutine(void);
struct r_a16_drop EnemyChooseScript(u16 x);
struct r_a16_c EnemyChooseAttack(u16 x, bool c);
void EnemyRunStruckRoutine(u16 x);
bool EnemyStepIsDone(u16 x);
struct r_a16_c EnemyRunStepRoutine(u16 a, u16 x);
bool EnemyStepUntilStrike(u16 x);
void ActorMoveWhole(u16 x);
void ActorMoveFine(u16 x);
bool EnemyStepUntilLanded(u16 x);
u16 EnemySetUpStep(u16 a, u16 x);
struct r_x16_y16 EnemyDoCommand(u16 a, u16 y);
struct r_x16_y16 EnemyCommandAnimation(u16 y);
struct r_x16_y16 EnemyCommandSpeed(u16 y);
struct r_x16_y16 EnemyCommandMovement(u16 y);
struct r_x16_y16 EnemyCommandStepRoutine(u16 y);
struct r_x16_y16 EnemyCommandCondition(u16 y);
struct r_x16_y16 EnemyCommandTime(u16 y);
u16 EnemyCommandMirrorAcross(void);
u16 EnemyCommandMirrorDown(void);
u16 EnemyCommandTurnAcross(void);
u16 EnemyCommandTurnDown(void);
u16 EnemyCommandPlainAcross(void);
u16 EnemyCommandPlainDown(void);
struct r_x16_y16 EnemyCommandSetE3(u16 y);
struct r_x16_y16 EnemyCommandShadow(u16 y);
struct r_x16_y16 EnemyCommandSpell(u16 y);
struct r_x16_y16 EnemyCommandSpellActor(u16 y);
struct r_x16_y16 EnemyCommandCall(u16 y);
void EnemyRunCalled(u16 a, u16 x);
struct r_x16_y16 EnemyCommandSetAny(u16 y);
struct r_x16_y16 EnemyCommandMessage(u16 y);
struct r_x16_y16 EnemyCommandWeapon(u16 y);
struct r_x16_y16 EnemyCommandSound(u16 y);
u16 EnemyCommandGoOnAt(u16 y);
u16 ActorAskForMessage(u16 a);
struct r_x16_y16 EnemyPrepareSpell(u16 a, u16 x, u16 y);
struct r_x16_y16 ActorLookAtNearestEight(void);
u16 ActorLookAtNearestFour(void);
struct r_x16_c ActorIsOffHeroLines(u8 a);
void EnemyBurstMake(u16 x);
bool EnemyBurstUpdate(u16 x);
bool EnemyBurstStart(void);
bool EnemyBurstFly(void);
void EnemyBurstMakeDots(void);
void EnemyBurstDrawDot(u16 a);
bool EnemyBurstWipeUpdate(u16 x);
bool EnemyBurstWipeStart(void);
bool EnemyBurstWipe(void);
void ActorMarkHitOnHero(u16 x);
struct r_x16_c ActorOwnerHitsHero(void);
bool ActorHelperFarUpdate(u16 x);
#if !JP
void EnemyThrowerStartFirstLook(u16 x);
#endif
void EnemyThrowerStart(u16 x);
u16 EnemyThrowerChooseMove(void);
struct r_a16_c EnemyThrowerChooseAttack(u16 x);
struct r_a16_c EnemyThrowerAttackFirst(void);
struct r_a16_c EnemyThrowerAttackSecond(void);
bool EnemyThrowerStandbyUpdate(u16 x);
bool EnemyThrowerStandbyStart(void);
bool EnemyThrowerStandbyWait(void);
bool EnemyThrowerStandbyWatch(void);
bool EnemyThrowerStandbyStay(void);
void EnemyThrowerThrow(u16 x);
bool EnemyThrownUpdate(void);
bool EnemyThrownStart(void);
bool EnemyThrownSteer(void);
void ActorMoveFree(u16 x);
struct r_x16_c ActorMissileIsOver(u16 x);
#if !JP
void EnemyTwoPartStartFirstLook(u16 x);
#endif
void EnemyTwoPartStart(u16 x);
u16 EnemyTwoPartChooseMove(void);
bool EnemyTwoPartGetAngry(u16 x);
struct r_a16_c EnemyTwoPartChooseAttack(u16 x);
u16 EnemyTwoPartLookUpStruck(u16 x);
void EnemyTwoPartNothing(void);
bool EnemySecondPartUpdate(u16 x);
bool EnemySecondPartStart(void);
bool EnemySecondPartWatch(void);
void EnemyRiderPartFollow(u16 x);
bool EnemyShineUpdate(u16 x);
bool EnemyShineStart(void);
bool EnemyShineTurn(void);
bool EnemyPulseUpdate(u16 x);
bool EnemyPulseStart(void);
bool EnemyPulseForth(void);
bool EnemyPulseBack(void);
#if JP
bool EnemyPulseSecondUpdate(u16 x);
#endif
#if JP
bool EnemyPulseSecondStart(void);
#endif
#if JP
bool EnemyPulseSecondForth(void);
#endif
#if JP
bool EnemyPulseSecondBack(void);
#endif
#if !JP
void EnemyRiderStartMarked(u16 x);
#endif
void EnemyRiderStart(u16 x);
u16 EnemyRiderChooseMove(void);
struct r_a16_c EnemyRiderChooseAttack(u16 x);
u16 EnemyRiderHitScript(u16 x);
void EnemyRiderNothing(void);
#if !JP
void EnemyRecolourStartMarked(u16 x);
#endif
void EnemyRecolourStart(u16 x);
u16 EnemyRecolourChooseMove(void);
bool EnemyRecolourHalfGone(u16 x);
struct r_a16_c EnemyRecolourChooseAttack(u16 x);
void EnemyRecolourNothing(void);
bool EnemyRecolourNearEnough(u16 x);
void EnemyRecolourChange(u16 x);
bool EnemyRecolourChangeDone(u16 x);
void EnemyRecolourChangeBack(void);
void EnemyRecolourGlide(u16 x);
bool EnemyRootedUpdate(u16 x);
bool EnemyRootedStart(void);
bool EnemyRootedComeUp(void);
void EnemyRootedMakeGlow(u16 x);
bool EnemyRootedWait(void);
bool EnemyRootedGrowArms(void);
u16 EnemyRootedArmPlace(u16 a, u16 x);
bool EnemyRootedLiftHead(u16 y);
bool EnemyRootedHeadFalls(u16 y);
void EnemyRootedHeadFallStep(u16 x, u16 y);
bool EnemyRootedThrow(u16 y);
bool EnemyRootedHeadSinks(u16 y);
bool EnemyRootedGoDown(void);
bool EnemyRootedCast(u16 y);
void EnemyRootedPickSpell(u8 y);
void EnemyRootedSwingHead(u16 x, u16 y);
bool EnemyRootedHeadKnocked(u16 y);
void EnemyRootedHeadKnockStep(u16 x, u16 y);
struct r_x16_c EnemyRootedCheckBeaten(u16 x, u16 y);
struct r_x16_c EnemyRootedCheckHit(u16 x, u16 y);
struct r_x16_c EnemyRootedKnockHead(u16 y);
void EnemyRootedCheckEnd(void);
bool EnemyRootedNewPlace(void);
bool EnemyRootedRest(u16 y);
bool EnemyRootedWatchBall(u16 y);
bool EnemyRootedEnd(void);
bool EnemyArmUpdate(u16 x);
bool EnemyArmStart(void);
bool EnemyArmComeUp(u16 y);
bool EnemyArmGoUnder(void);
u16 EnemyArmPickHero(void);
bool EnemyArmUnderGround(void);
bool EnemyArmGrow(void);
bool EnemyArmStretched(void);
bool EnemyArmShrink(u16 y);
bool EnemyArmHurt(void);
bool EnemyArmWait(void);
bool EnemyArmFallApart(void);
struct r_x16_c EnemyArmCheckHit(u16 x);
void EnemyArmAddPiece(u16 x);
void EnemyArmTipToJoint(u16 x, u16 y);
u16 EnemyArmStepOn(u16 y);
void EnemyArmAimPiece(u16 x);
struct r_a16_x16 EnemyArmTurn(u16 a);
bool EnemyBallUpdate(u16 x);
bool EnemyBallStart(void);
bool EnemyBallChase(void);
bool EnemyBallBurst(void);
void EnemyBallBounce(u16 x);
bool EnemyRootedGlowUpdate(u16 x);
bool EnemyRootedGlowStart(void);
bool EnemyRootedGlowForth(void);
bool EnemyRootedGlowBack(void);
#if !JP
void EnemyPouncerStartMarked(u16 x);
#endif
void EnemyPouncerStart(u16 x);
u16 EnemyPouncerChooseMove(u16 x);
u16 EnemyPouncerMoveFirst(void);
u16 EnemyPouncerMoveSecond(void);
struct r_a16_c EnemyPouncerChooseAttack(u16 x);
struct r_a16_c EnemyPouncerAttackFirst(void);
struct r_a16_c EnemyPouncerAttackSecond(bool c);
u16 EnemyPouncerHitScript(u16 x);
void EnemyPouncerNothing(void);
void EnemyPouncerLeap(u16 x);
bool EnemyPouncerOutOfSight(u16 x);
void EnemyPouncerPin(u16 x);
void EnemyPouncerMarkBothHit(u16 x);
void EnemySideBossLetGo(u16 x);
bool EnemySidePartUpdate(u16 x);
bool EnemySidePartStart(void);
bool EnemySidePartFollow(void);
void EnemySidePartMove(u16 x);
void EnemySidePartPicture(u16 x, u16 y);
#if !JP
void EnemyFallerStartMarked(u16 x);
#endif
void EnemyFallerStart(u16 x);
u16 EnemyFallerChooseMove(void);
struct r_a16_c EnemyFallerChooseAttack(void);
struct r_a16_c EnemyFallerAttackFirst(void);
struct r_a16_c EnemyFallerAttackSecond(void);
u16 EnemyFallerHurtScript(void);
void EnemyFallerNothing(void);
void EnemyFallerDie(u16 x);
void EnemyFallerDeathFlash(u16 x);
void EnemyFallerWake(u16 x);
void EnemyFallerCatch(u16 x);
void EnemyFallerThrow(u16 x);
void EnemyFallerAim(u16 x);
void EnemyFallerBounce(u16 x);
void EnemyFallerChase(u16 x);
bool EnemyFallerLanded(u16 x);
#if !JP
bool EnemyChainArmsStartMarked(u16 x);
#endif
bool EnemyChainArmsStart(u16 x);
bool EnemyChainArmsBodyUpdate(void);
bool EnemyChainArmsOrderWaiting(u16 x);
u16 EnemyChainArmsBodyLook(void);
u16 EnemyChainArmsBodyAttack(void);
u16 EnemyChainArmsBodyCastFlying(u16 a);
struct r_x16_drop EnemyChainArmsBodyCastListed(u16 a);
void EnemyChainArmsBodySetLimit(u16 x);
void EnemyChainArmsBodyHurt(void);
bool EnemyChainArmsEndUpdate(u16 x);
bool EnemyChainArmGrow(u16 x);
bool EnemyChainArmFold(u16 x);
bool EnemyChainArmFoldStep(u16 x);
bool EnemyChainArmAway(u16 x);
bool EnemyChainArmWave(u16 x);
bool EnemyChainArmWaveWait(void);
void EnemyChainArmWaveMove(u16 x);
bool EnemyChainArmEnd(u16 x);
bool EnemyChainArmStrike(u16 x);
bool EnemyChainArmStrikeUpdate(void);
void EnemyChainArmStrikeMove(u16 x);
bool EnemyChainArmReturn(u16 x);
bool EnemyChainArmReturnWait(u16 x);
void EnemyChainArmReturnMove(void);
bool EnemyChainArmHang(u16 x);
bool EnemyChainArmHangWait(void);
void EnemyChainArmHangMove(u16 x);
u16 EnemyChainArmMoveTip(void);
u16 EnemyChainArmGainSpeed(void);
void EnemyChainArmFollowBody(void);
void EnemyChainArmTipLook(void);
#if JP
void EnemyChainArmTipTilesAsCode(u16 a);
#endif
u16 EnemyChainArmChooseSway(void);
void EnemyChainArmCarryOn(void);
void EnemyChainArmHitHeroes(void);
void EnemyChainArmTipOpen(void);
void EnemyChainArmTipClosed(void);
u16 EnemyChainArmTakeOrder(u16 x);
struct r_a16_c EnemyChainArmHalve(u16 a, bool c);
void EnemyChainArmTrailLinks(void);
void EnemyChainArmPicture(void);
bool EnemyCatcherDeathStart(void);
bool EnemyCatcherDeathEvent(void);
bool EnemyCatcherDeathVanish(void);
bool EnemyCatcherDeathEnd(void);
#if !JP
void EnemyCatcherStartMarked(u16 x);
#endif
void EnemyCatcherStart(u16 x);
u16 EnemyCatcherChooseMove(u16 x);
u16 EnemyCatcherMoveAtRest(void);
u16 EnemyCatcherMoveHunting(void);
void EnemyCatcherLookUpUnused(u16 x);
u16 EnemyCatcherMoveHolding(void);
struct r_a16_c EnemyCatcherChooseAttack(u16 x);
struct r_a16_c EnemyCatcherAttackAtRest(void);
struct r_a16_c EnemyCatcherAttackHunting(void);
struct r_a16_c EnemyCatcherAttackHolding(void);
u16 EnemyCatcherHurtScript(u16 x);
u16 EnemyCatcherCleanUp(u16 x);
void EnemyCatcherSetWeapon(void);
bool EnemyCatcherReady(u16 x);
void EnemyCatcherRandomWay(void);
void EnemyCatcherCatch(u16 x);
u16 EnemyCatcherHideHeld(u16 x);
void EnemyCatcherSpit(u16 x);
u16 EnemyCatcherFree(u16 x);
void EnemyCatcherLoadValues(void);
u16 EnemyCatcherColours(void);
void EnemyOrbitStart(u16 x);
u16 EnemyOrbitChooseMove(u16 x);
struct r_a16_c EnemyOrbitChooseAttack(void);
void EnemyOrbitNothing(void);
void EnemyOrbitChase(void);
void EnemyOrbitMakeParts(void);
bool EnemyOrbitPartUpdate(u16 x);
bool EnemyOrbitPartStart(void);
bool EnemyOrbitPartOut(void);
bool EnemyOrbitPartRound(void);
bool EnemyOrbitPartIn(void);
void EnemyCirclerTurn(u16 x);
void EnemyCirclerPlace(u16 x);
void EnemySkimmerStart(u16 x);
u16 EnemySkimmerChooseMove(void);
struct r_a16_c EnemySkimmerChooseAttack(void);
struct r_a16_c EnemySkimmerAttackMode0(void);
struct r_a16_c EnemySkimmerAttackMode1(void);
struct r_a16_c EnemySkimmerAttackMode2(void);
struct r_a16_c EnemySkimmerAttackMode3(void);
struct r_a16_c EnemySkimmerAttackMode4(void);
void EnemySkimmerNothing(void);
void EnemySkimmerPlainColours(void);
void EnemySkimmerFly(u16 x);
void EnemySkimmerModeColours(u16 x);
bool EnemySkimmerGroundUpdate(u16 x);
bool EnemySkimmerGroundStart(void);
bool EnemySkimmerGroundFollow(void);
void EnemySkimmerGroundPicture(void);
#if !JP
void EnemyLeaperStartMarked(u16 x);
#endif
void EnemyLeaperStart(u16 x);
u16 EnemyLeaperChooseMove(u16 x);
u16 EnemyLeaperMoveFromHome(void);
u16 EnemyLeaperMoveFromOuter(void);
u16 EnemyLeaperMoveFromFront(void);
struct r_a16_c EnemyLeaperChooseAttack(void);
struct r_a16_c EnemyLeaperAttackFirst(void);
struct r_a16_c EnemyLeaperAttackSecond(void);
void EnemyLeaperNothing(void);
void EnemyLeaperTurnColours(void);
void EnemyLeaperLeap(u16 x);
void EnemyLeaperAim(u16 x);
void EnemyLeaperAimFirst(void);
void EnemyLeaperAimSecond(void);
void EnemyLeaperSetSpeeds(void);
void EnemyLeaperStand(u16 x);
void EnemyLeaperStandFirst(void);
void EnemyLeaperStandSecond(void);
void EnemyLeaperFly(u16 x);
bool EnemyLeaperLanded(u16 x);
bool EnemyLeaperSideUpdate(u16 x);
bool EnemyLeaperSideStart(void);
bool EnemyLeaperSideFollow(void);
void EnemyLeaperSideMove(void);
void EnemyGrabberStart(u16 x);
u16 EnemyGrabberChooseMove(void);
struct r_a16_c EnemyGrabberChooseAttack(void);
void EnemyGrabberNothing(void);
void EnemyGrabberShoot(u16 x);
void EnemyGrabberMakePuff(u16 x);
void EnemyGrabberLift(u16 x);
void EnemyGrabberDrop(u16 x);
bool EnemyGrabberPuffUpdate(u16 x);
bool EnemyGrabberPuffStart(void);
bool EnemyGrabberPuffWait(void);
void EnemyGrabberRise(u16 x);
bool EnemyGrabberIsHigh(u16 x);
void EnemyGrabberChase(u16 x);
void EnemyGrabberFlyByHero(u16 x);
bool EnemyGrabberShotUpdate(void);
bool EnemyGrabberShotStart(void);
bool EnemyGrabberShotFly(void);
void EnemyPhantomStart(u16 x);
u16 EnemyPhantomChooseMove(u16 x);
struct r_a16_c EnemyPhantomChooseAttack(u16 x);
u16 EnemyPhantomThirdScript(u16 x);
void EnemyPhantomNothing(void);
void EnemyPhantomBlendOn(void);
void EnemyPhantomBlendOff(void);
void EnemyPhantomColoursAway(void);
void EnemyPhantomColoursOther(void);
void EnemyPhantomColoursFirst(void);
bool EnemyPhantomPartUpdate(u16 x);
bool EnemyPhantomPartStart(void);
bool EnemyPhantomPartFollow(void);
bool EnemyPhantomPartEndWait(void);
bool EnemyPhantomPartEnd(void);
u16 EnemyPhantomPartPicture(u16 y);
void EnemyPhantomPartColours(u16 x, u16 y);
void EnemyPhantomColourStepAll(void);
void EnemyPhantomColourStepBoss(void);
void EnemyMarksmanStart(u16 x);
u16 EnemyMarksmanChooseMove(u16 x);
struct r_a16_c EnemyMarksmanChooseAttack(u16 x);
struct r_a16_c EnemyMarksmanAttackFirst(u16 y);
struct r_a16_c EnemyMarksmanAttackSecond(u16 y);
struct r_a16_c EnemyMarksmanAttackThird(u16 y);
void EnemyMarksmanNothing(void);
void EnemyMarksmanShotColours(void);
bool EnemyMarksmanEndStart(void);
bool EnemyMarksmanEndBursts(void);
bool EnemyMarksmanEndLast(void);
u16 EnemyMarksmanFindRow(u16 x);
bool EnemyMarksmanGoToRow(void);
bool EnemyMarksmanIsNear(u16 x);
void EnemyMarksmanFly(u16 x);
void EnemyMarksmanWaveStart(u16 x);
void EnemyMarksmanWaveFly(void);
void EnemyMarksmanShoot(u16 x);
bool EnemyMarksmanShotUpdate(u16 x);
bool EnemyMarksmanShotStart(void);
bool EnemyMarksmanShotFly(void);
bool EnemyMarksmanShotBurst(void);
#if !JP
void EnemyHolderStartMarked(u16 x);
#endif
void EnemyHolderStart(u16 x);
u16 EnemyHolderChooseStep(void);
struct r_a16_c EnemyHolderChooseMove(void);
u16 EnemyHolderLookUpTurn(u16 x);
void EnemyHolderCatch(u16 x);
void EnemyHolderSwayDown(u16 x);
void EnemyHolderSwayUp(u16 x);
void EnemyHolderMoveMiddle(u16 x);
u16 EnemyHolderSwayAcross(u16 x);
void EnemyHolderSwayWith(u16 x);
void EnemyHolderSwayAgainst(u16 x);
bool EnemyTrailUpdate(u16 x);
bool EnemyTrailTurningUpdate(u16 x);
bool EnemyTrailStart(void);
bool EnemyTrailTurningStart(void);
bool EnemyTrailFollow(void);
bool EnemyTrailTurningFollow(void);
bool EnemyTrailBurst(void);
bool EnemyTrailEnd(void);
void EnemyTrailFaceOwner(u16 x);
void EnemyTrailPictureToOwner(u16 x);
void EnemyTrailMove(u16 x);
void EnemyTrailSignalFromBoss(void);
void EnemyTrailSignalFromPart(void);
void EnemyTrailSignalUnseen(void);
void EnemyHolderLetGo(void);
bool EnemyHolderDeathStart(void);
bool EnemyHolderDeathFlash(void);
bool EnemyHolderDeathBurst(void);
bool EnemyHolderDeathVanish(bool c);
bool EnemyHolderDeathReward(void);
bool EnemyHolderDeathMessage(void);
bool EnemyWallUpdate(u16 x);
bool EnemyWallStart(void);
bool EnemyWallWait(void);
bool EnemyWallWatch(void);
bool EnemyWallAct(void);
bool EnemyWallEnd(void);
u16 EnemyWallNextTurn(u16 x);
u16 EnemyWallTakeTurn(u16 x, u8 y);
u16 EnemyWallTurnLeft(void);
u16 EnemyWallTurnRight(void);
u16 EnemyWallTurnOwn(u8 y);
u16 EnemyWallTurnFirstForm(u8 y);
u16 EnemyWallTurnSecondForm(u8 y);
u16 EnemyWallAttack(void);
void EnemyWallCastOnEye(u16 y);
void EnemyWallFall(u16 x);
void EnemyWallMoveDown(u16 x);
struct r_x16_c EnemyWallTouchHeroes(u16 x);
bool EnemyWallLeftEyeUpdate(u16 x);
bool EnemyWallLeftEyeStart(void);
bool EnemyWallLeftEyeWait(void);
bool EnemyWallLeftEyeOpen(void);
bool EnemyWallLeftEyeShut(void);
bool EnemyWallLeftEyeBeaten(void);
struct r_x16_c EnemyWallEyeHit(u16 x);
bool EnemyWallRightEyeUpdate(u16 x);
bool EnemyWallRightEyeStart(void);
bool EnemyWallRightEyeWait(void);
bool EnemyWallRightEyeOpen(void);
bool EnemyWallRightEyeShut(void);
bool EnemyWallRightEyeBeaten(void);
bool EnemyWallLeftPupilUpdate(u16 x, u16 y);
bool EnemyWallLeftPupilStart(void);
bool EnemyWallLeftPupilWatch(void);
bool EnemyWallLeftPupilAct(u16 y);
void EnemyWallLeftEyeOrder(u16 a, u16 x, u16 y);
void EnemyWallEyeSend17(void);
void EnemyWallEyeSend0A(void);
void EnemyWallEyeCastOnWall(u16 y);
void EnemyWallEyeSend10(void);
bool EnemyWallRightPupilUpdate(u16 x, u16 y);
bool EnemyWallRightPupilStart(void);
bool EnemyWallRightPupilWatch(void);
bool EnemyWallRightPupilAct(u16 y);
void EnemyWallRightEyeOrder(u16 a, u16 x, u16 y);
void EnemyWallEyeCast08(u16 y);
void EnemyWallEyeCast06(u16 y);
void EnemyWallEyeCast13(u16 y);
void EnemyWallEyeCast08Second(u16 y);
void EnemyWallEyeSend(u16 a);
void EnemyWallEyeCastOnTarget(u16 a, u16 y);
u16 EnemyWallPupilPlace(u16 x);
bool EnemyWallLeftLidUpdate(u16 x);
bool EnemyWallLeftLidStart(void);
bool EnemyWallLeftLidFollow(void);
void EnemyWallLeftLidPicture(u16 x);
bool EnemyWallRightLidUpdate(u16 x);
bool EnemyWallRightLidStart(void);
bool EnemyWallRightLidFollow(void);
bool EnemyWallRightLidEnd(void);
void EnemyWallRightLidPicture(u16 x);
bool EnemyZoomBossUpdate(u16 x);
bool EnemyZoomBossStart(void);
bool EnemyZoomBossWander(void);
void EnemyZoomBossChangeNature(u16 x);
struct r_x16_c EnemyZoomBossHit(u16 x);
void EnemyZoomBossStep(void);
bool EnemyZoomBossAttack(void);
struct r_a8_x16_y16_c EnemyZoomBossKnowsSpell(u16 x);
void EnemyZoomBossCastRandom(u8 y);
void EnemyZoomBossSendOut(void);
bool EnemyZoomBossRecover(void);
void EnemyZoomBossSetSize(u16 x);
void EnemyZoomBossSizeByLoss(void);
void EnemyZoomBossSizeByLife(void);
bool EnemyZoomBossDeathStart(void);
void EnemyZoomBossDeathUnused(void);
void EnemyZoomBossMessageUnused(void);
bool EnemyZoomFollowerUpdate(u16 x);
bool EnemyZoomFollowerStart(void);
bool EnemyZoomFollowerFollow(void);
bool EnemyZoomFollowerEnd(void);
void EnemyZoomStep(u16 x);
void EnemyZoomRaise(void);
void EnemyZoomLower(void);
bool EnemyMissileUpdate(u16 x);
bool EnemyMissileStart(void);
bool EnemyMissileOpen(void);
bool EnemyMissileFly(void);
bool EnemyMissileBurst(void);
bool EffectGlowUpdate(u16 x);
bool EffectGlowStart(void);
bool EffectGlowCycle(void);
void HoverStart(u16 x);
u16 HoverChooseMove(u16 x);
u16 HoverMoveFromSide(void);
u16 HoverMoveFromAbove(void);
u16 HoverMoveStraight(void);
struct r_a16_c HoverTurnToHero(u16 x);
struct r_a16_c HoverChooseAttack(u16 x);
struct r_a16_c HoverAttackFirst(void);
struct r_a16_c HoverAttackSecond(void);
struct r_a16_c HoverAttackThird(void);
void HoverNothing(void);
u16 HoverBob(void);
void HoverChase(u16 x);
void HoverAimAcross(u16 x);
void HoverAimDown(u16 x);
void HoverDrift(void);
bool HoverFarAcross(void);
bool HoverFarDown(void);
bool HoverFarEither(void);
bool HoverBodyUpdate(u16 x);
bool HoverBodyStart(void);
bool HoverBodyFollow(void);
void HoverBodyMove(u16 x);
bool HoverShadowUpdate(u16 x);
bool HoverShadowStart(void);
bool HoverShadowFollow(void);
bool HoverShadowEnd(void);
void HoverShadowMove(u16 x);
void ActorSetupFightPicture(void);
bool FlyerUpdate(u16 x);
bool FlyerStart(void);
bool FlyerSoarAway(void);
void FlyerMoveCurve(u16 x);
bool FlyerTurnFar(void);
bool FlyerSpinStart(void);
bool FlyerSpinStrike(void);
void FlyerHitAll(void);
bool FlyerCharge(void);
void FlyerMoveClimb(u16 x);
bool FlyerSinkIn(void);
bool FlyerSwoop(void);
void FlyerColoursAway(void);
void FlyerMoveStraight(u16 x);
bool FlyerEnter(void);
bool FlyerFadeOut(void);
bool FlyerChargeStart(void);
bool FlyerFight(void);
void FlyerCastSpell(void);
void FlyerCastRandom(u16 x, u8 y);
void FlyerCastOnHero(u16 x);
void FlyerCastNumber(u16 a, u16 y);
void FlyerSpellFirst(u16 y);
void FlyerSpellSecond(u16 y);
void FlyerSpellThird(u16 y);
void FlyerSpellFourth(u16 y);
void FlyerSpellFifth(u16 y);
void FlyerSpellSixth(u16 y);
void FlyerSpellSeventh(u16 y);
void FlyerSpellCast(u16 a, u16 y);
bool FlyerLeave(void);
bool FlyerRiseIn(void);
bool FlyerLandPrepare(void);
bool FlyerSwoopPrepare(void);
void FlyerPictureLoad(u16 x);
bool FlyerShrinkAway(void);
bool FlyerEnterAgain(void);
bool FlyerDeathWait(void);
void FlyerDeathStart(u16 x);
bool FlyerDeathBlasts(void);
bool FlyerEventEnd(void);
u16 FlyerPictureTurn(void);
void FlyerPictureStretch(void);
bool EffectColourRunUpdate(u16 x);
bool EffectColourRunStart(void);
bool EffectColourRunGo(void);
void EffectColourRunTurn(void);
void MagicShowPlace(u16 x);
void MagicTargetReact(u16 x);
void MagicTargetHold(u16 x);
void MagicTargetFree(u16 x);
void MagicMoveOnTarget(u16 x);
bool MagicStrikeUpdate(u16 x);
bool MagicBoltUpdate(u16 x);
bool MagicShimmerUpdate(u16 x);
bool MagicPlainUpdate(u16 x);
bool MagicColourUpdate(u16 x);
bool MagicPullUpdate(u16 x);
bool MagicHoldUpdate(u16 x);
bool MagicDropUpdate(u16 x);
bool MagicGiveUp(void);
bool MagicCastSign(void);
u16 MagicCastSound(u16 x);
bool MagicStrikeBegin(void);
bool MagicStrikeShow(void);
void MagicFirstTarget(u16 x);
bool MagicNextTarget(void);
void MagicShowOnTarget(void);
u16 MagicHitSound(u16 x);
bool MagicBoltBegin(void);
void MagicBoltAim(u16 x);
void MagicBoltMove(u16 x);
bool MagicBoltFly(void);
bool MagicShimmerBegin(void);
bool MagicShimmerShow(void);
void MagicShimmerColours(u16 x);
bool MagicPlainBegin(void);
void MagicPlainReact(u16 x);
u16 MagicPlainHold(u16 x);
bool MagicPlainShow(void);
void MagicPlainHit(u16 x);
bool MagicColourShow(void);
bool MagicPullStart(void);
bool MagicPullBegin(void);
bool MagicPullDrag(void);
bool MagicPullEnd(void);
void MagicTargetDragged(u16 x);
u16 MagicPullStep(void);
bool MagicHoldStart(void);
bool MagicHoldBegin(void);
bool MagicHoldShow(bool c);
bool MagicDropStart(void);
bool MagicDropFall(void);
bool MagicDropLand(void);
void MagicTargetHit(u16 x);
#if !JP
void MagicTargetHitTail(u16 a, u16 y);
#endif
void MapLoadTiles(u16 a);
void MapLoadTileKinds(u16 x);
void MapUnpackTiles(void);
void MapTileWordChange(u8 a);
void MapTileWordChangeSigned(u8 a);
u8 MapTileWordWhole(u8 x, u8 y);
struct r_a8_x8 MapTakeSixBits(u8 x, u8 y);
u8 MapTileNewLook(u8 x, u8 y);
void ObjectClearRecord(u16 x);
struct r_y16_c_v ObjectFindSpare(u8 a, u16 x, u16 y);
u16 ObjectCopyRecord(u16 x, u16 y);
u16 ObjectHeldGlideStep(u16 x);
struct r_a16_x16_y8 ObjectHeldStart(u16 a, u8 y);
struct r_a16_y8 ObjectHeldPlanGlide(u16 x, u8 y);
u16 ObjectHeldDivideWay(u16 a);
u8 ObjectHeldScriptEnd(u16 s1);
struct r_y8_drop ObjectHeldScriptSkip(u8 a, u8 y);
void MapDriftSetUpFar(void);
void MapDriftSetUp(void);
void MapDriftByNumber(u8 a, u8 y);
void MapDriftByWave(u8 x, u8 y);
void MapDriftSetWave(u16 a, u8 y);
void MapWorldFrameMiddle(u16 a);
void MapWorldMarksShow(void);
u16 MapWorldMarksPlace(void);
void FlightMusicStart(void);
struct r_x16_y16_c ObjectFindOtherHero(u8 x);
bool ObjectHeroIsTaken(u16 x);
void FlightFirstValues(void);
void MapScreenSetUpFar(void);
void MapScreenSetUp(void);
void MapNoteWayBack(u8 a);
void ScreenSpriteColoursBack(void);
void ScreenSpriteColoursKeep(void);
struct r_a8_x16 ObjectHeldDoubleTurned(u16 x, u16 y);
u16 ObjectHeldCopyPieces(u16 x, u16 y);
struct r_a16_x8_y8 ObjectHeldChainStart(u16 x);
u16 ObjectHeldChainStepFar(u16 x, u16 y);
struct r_a16_y16 ObjectHeldChainStep(u16 a, u16 x, u16 y);
void FlightLineTablesSetUp(void);
void MapWorldMarksSetUp(void);
u8 MapWorldMarkTile(u8 x);
u8 MapWorldMarkTileSecond(u8 x);
void MapWorldMarksSprites(void);
void MapWorldSpritesSend(void);
void ObjectStepTableCopy(void);
void FlightHazeSetUp(void);
u8 FlightHazeStrength(u8 a);
u8 PartyChangeBackAll(void);
u8 PartyChangeBack(u16 x);
u16 PartyClearCharge(u16 a, u16 x);
bool PartyHalt(void);
void FlightHoverPushAway(void);
void FlightHoverPlace(bool c);
u16 FlightHoverUpdate(u16 y);
u16 FlightHoverPieces(u16 x, u16 y);
struct r_a8_c FlightHoverProject(void);
void FlightHoverTimesSine(void);
void FlightHoverTimesCosine(void);
u16 FlightHoverTimes(u16 x, bool n);
void EffectBeginOnTarget(u16 x, u16 y);
void MapTileCopyFirst(u16 x, u16 y);
void MapTileCopySecond(u16 x, u16 y);
bool PartyCanLeadAlone(u8 a);
bool PartyCannotLead(u8 s1);
void PartyCanLeadEnd(u8 s1);
struct r_a16_c PartyCanLeadAiling(u8 a);
void ScreenResetRegisters(void);
void PlayerRunAll(void);
void PlayerRunOne(u16 x);
void FlightHoverLoad(void);
u8 MapColourMotionStep(u8 y);
u8 MapColourMotionMove(u8 a, u8 x, u8 y);
u16 MapColourMotionBegin(u16 a);
u16 MapColourMotionAdd(u8 a, u16 x, u16 y, bool n);
void MapColourMotionMix(u8 y);
void MapColourMotionFindPart(u16 y);
struct r_a16_y16_v ObjectShoot(u16 a, u16 x, u16 y, bool v);
struct r_a16_v ObjectShotTiles(u16 x, u16 y);
void ObjectShotCopy(u16 y);
void ObjectShotMake(u8 a, u16 x, u16 y);
void ObjectShotPlace(u16 x, u16 y);
void ObjectShotPhase(u16 x, u16 y);
void ObjectShotAddGround(u16 y);
u8 ObjectShotOverGround(u16 x, u16 y);
u8 ObjectShotGroundHeight(u16 y);
struct r_a8_x16 ObjectShotField(u16 y);
struct r_x16_y16 WeaponMissilesStep(u16 x);
u16 WeaponMissileStep(u16 x, u16 y);
void WeaponMissilesDraw(u16 x);
void WeaponMissileDraw(u16 y);
void WeaponMissileSpin(u16 y);
u16 WeaponMissileOnScreen(u16 y);
struct r_x16_c_drop WeaponMissileMeet(u16 x, u16 y);
struct r_x16_c WeaponMissileFindHit(u16 a, u16 x, u16 y);
struct r_a16_c WeaponMissileTouches(u16 a, u16 x, u16 y);
bool WeaponMissileAwayFromOwner(u16 x);
bool WeaponMissileReturn(u16 x, u16 y);
struct r_a16_c EventFlagInRange(u16 y);
u8 EventTextStep(u8 y);
void MapBandSetChannels(void);
void ScreenColoursExchange(void);
void ScreenColoursKeep(void);
void ScreenColoursStep(void);
void EffectLightRing(void);
void EffectLightRingRun(void);
void EffectLightRingFrame(void);
void EffectLightRingDraw(void);
void EffectLightRingPrepare(void);
void EffectLightRingCircle(void);
void EffectSparksStep(void);
void EffectSparkMove(u16 y);
void EffectSparksHide(void);
void EffectSparksPrepare(void);
void EffectSparksSendTiles(void);
void EffectSparksStart(void);
void MapBandSetUp(void);
u16 ScreenSwapLetters(void);
void ScreenWaitBlank(void);
u16 ScreenSendLetters(u8 a);
#if !JP
bool EnemyPulseOtherUpdate(u16 x);
#endif
#if !JP
bool EnemyPulseOtherStart(void);
#endif
#if !JP
bool EnemyPulseOtherForth(void);
#endif
#if !JP
bool EnemyPulseOtherBack(void);
#endif
u16 EnemyHolderRelease(void);
void SoundStartDoor(void);
void SoundOrderDoor(void);
void SoundStart(void);
void SoundStopLeftOver(u16 s1, u16 s2, u16 s3);
void SoundUpload(u16 x, u16 s1, u16 s2, u16 s3);
void SoundOrder(void);
void SoundTakeOrder(u16 s1, u16 s2, u16 s3);
void SoundOrderEnd(u16 s1, u16 s2, u16 s3);
void SoundPlaySong(u8 a, u16 s1, u16 s2, u16 s3);
void SoundSendCommand(u8 a, u16 s1, u16 s2, u16 s3);
void SoundUnusedSum(void);
void SoundReadyOrder(u8 a, u16 s1, u16 s2, u16 s3);
u16 SoundSendEcho(u16 a);
u16 SoundSendEffects(u16 a);
void FlightFlammieArrives(void);
void FlightFlammieShow(void);
void FlightFlammieSkyLines(void);
void FlightFlammieDrawSky(void);
void FlightFlammieLoadPictures(void);
void FlightFlammieSetMatrix(void);
struct r_a16_c FlightFlammieDivide(u16 a, bool c);
void FlightFlammieWaitFrame(void);
void FlightFlammieWaitColors(void);
void FlightFlammieFadeOut(void);
void FlightFlammieMultiply(void);
void FlightFlammieAddSprite(void);
void FlightFlammieBuildSprites(void);
void FlightFlammieSendSprites(void);
u16 NameEntryOpen(void);
#if JP
u16 NameEntryLayLetters(void);
#endif
u16 NameEntryPlaceFrame(void);
void NameEntryStoreName(void);
bool NameEntryPickLetter(void);
void NameEntryEraseLetter(void);
void NameEntryDrawLetter(void);
u16 NameEntryPutSprite(u16 x, u16 y);
void NameEntryCheckUnique(void);
void NameEntryCompareNames(void);
u16 SaveClearGame(void);
u16 MenuShowMember(void);
u16 SaveOpenStartList(void);
u16 SaveOpenListInGame(void);
u16 SaveOpenListAtStart(void);
u16 SaveOpenList(void);
u16 SaveOpenSlot(void);
u16 SaveTextMember(u16 x);
void SaveDrawMembers(u16 x);
u16 TextPutTwoBlanks(u16 x);
#if JP
u16 TextPutBlankJp(u16 x);
#endif
#if !JP
u16 TextPutBlank(u16 x);
#endif
u16 TextPutLineEnd(u16 x);
u16 TextPutCode(u8 a, u16 x);
u16 SaveTextMemberName(u16 x);
#if JP
u16 SaveTextMemberLevelJp(u16 x);
#endif
#if JP
u16 SaveTextMemberHpJp(u16 x);
#endif
#if !JP
u16 SaveTextMemberLevel(u16 x);
#endif
#if !JP
u16 SaveTextMemberHp(u16 x);
#endif
u16 SaveTextMemberMp(u16 x);
u16 SaveTextMpNumbers(u16 x);
void SaveDrawSideTexts(void);
u16 SaveTextManaCount(void);
u16 SaveTextMoney(void);
u16 TextPutLongNumber(u16 x);
void TextMakeDigits(void);
void SaveLayMemberTiles(void);
u16 SaveLoadSlot(u16 y);
void SaveWriteSlot(void);
u16 SaveWriteNumber(void);
void SaveShareNumber(void);
void SaveFindNumber(void);
void SaveWriteMarks(u16 x);
void SaveWriteLastWord(u16 x);
u16 SaveWriteBlock(u16 x, u16 y);
u16 SaveWriteFlags(u16 x, u16 y);
u16 SaveWriteHeads(u16 x);
u16 SaveWriteThree(u16 x);
u16 SaveWriteLeader(u16 x);
u16 SaveWriteSeventeen(u16 x);
void SaveWriteTwelve(u16 x);
u16 SaveWritePair(u16 x);
u16 SaveWriteSix(u16 x, u16 y);
u16 SaveFindChosenSlot(void);
u16 MenuUnmarkChoice(u16 y);
u16 MenuMarkChoice(u16 y);
u16 MenuColorChoice(u16 y);
u16 SavePickCopy(void);
u16 SaveLoadBlock(u16 x, u16 y);
u16 SaveLoadFlags(u16 x, u16 y);
u16 SaveLoadHeads(u16 x);
u16 SaveLoadThree(u16 x);
void SaveLoadLastWord(u16 x);
u16 SaveLoadLeader(u16 x);
u16 SaveLoadSeventeen(u16 x);
u16 SaveLoadEight(u16 x);
u16 SaveLoadPair(u16 x);
void SaveLoadSum(u16 x);
u16 SaveLoadGrids(u16 x);
void MenuSetLitColors(void);
void SaveDrawList(void);
#if !JP
u16 TextPutColumnDouble(u8 a, u16 x);
#endif
u16 TextPutColumn(u8 a, u16 x);
u16 SaveTextStart(void);
u16 SaveTextHpNumbers(u16 x);
u16 TextPutThreeDigits(u16 x);
u16 SaveTextPlace(u16 x);
u16 SaveTextPlaceName(u16 x);
void SaveTextNothing(void);
u16 SaveTextNumberAlone(void);
u16 SaveTextNumber(u16 x);
u16 SaveTextFirstName(u16 x);
u16 SaveTextFirstLevel(u16 x);
u16 SaveTextLevelNumber(u16 x);
u16 TextPutSmallNumber(u16 x, u16 y);
u16 TextPutLastTwoDigits(u16 x);
u8 SaveCountManaFlags(void);
u16 SaveGetLevel(void);
u16 SaveGetHp(void);
u16 SaveGetHpMost(void);
u16 SaveGetMp(void);
u16 SaveGetMpMost(void);
u16 SaveCheckSlots(u16 y);
bool SaveCheckMarks(void);
void SaveCheckMark(u16 x);
void SaveCheckSums(bool c);
void SaveCheckSum(u16 x, bool c);
struct r_y16_c SaveCompareCopies(u16 y, bool c);
void SaveAddUp(u16 x);
u16 SaveFindShownSlot(void);
void TextMakeNumber(u16 y);
void SaveDrawSlotText(u16 x);
void TextDrawLinesFar(u16 x);
void TextDrawLines(u16 x);
void MenuFindLeadingPlayer(void);
void MenuLoadSpriteGraphics(void);
u16 SaveShowParty(u16 y);
u16 MenuShowNamingFirst(void);
u16 MenuShowNamingSecond(void);
u16 MenuShowGridFirst(void);
u16 MenuShowGridSecond(void);
u16 SaveShowFirst(void);
u16 SaveShowSecond(void);
u16 MenuDrawFigure(u8 a);
u16 MenuShowGridThird(void);
u16 MenuShowNamingThird(void);
u16 SaveShowThird(void);
u16 MenuDrawFigureThird(u8 a);
struct r_x16_y16 MenuDrawFigureBlocks(u16 x, u16 y);
struct r_x16_y16 MenuFindFigure(u8 a);
u16 SaveStartNewGame(void);
u16 MenuSetupWindowEdit(void);
u16 MenuKeepWindowSettings(void);
void MenuKeepWindowColors(void);
void MenuPlaceColorKnobs(void);
void MenuShowColorParts(void);
struct r_a8_x8 MenuTakeColorPart(u8 a, u8 x);
void MenuMakeWindowSample(void);
void MenuLoadWindowPalettes(void);
struct r_a16_y16 MenuLoadWindowPalette(u16 a, u16 y);
void MenuLoadWindowTiles(void);
void MenuDrawWindowSample(void);
u16 MenuRedrawWindowSample(void);
u16 MenuRestoreWindowSettings(void);
u16 MenuColorPartUp(u16 y);
u16 MenuColorPartDown(u16 y);
void MenuJoinColorParts(void);
u16 MenuSetupMagicSkills(void);
u16 MenuSetupWeaponSkills(void);
u16 MenuSetupSkills(void);
u16 MenuSetupStatus(void);
u16 StatusShowSeeds(u16 y);
u16 StatusPutSeed(u16 x, u8 y);
u16 StatusPutSeedSprites(u16 x);
u16 MenuShowSkillData(void);
u16 MenuShowWeaponData(void);
u16 MenuShowMagicData(void);
u16 MenuDrawSkillData(u16 x);
void MenuListMagicSkills(void);
void MenuListWeaponSkills(void);
u16 MenuPutWeaponExperience(u16 x);
u16 MenuPutMagicExperience(u16 x);
u8 MenuGetSpellsKnown(void);
u16 MenuPutMagicLevel(u16 x);
u16 MenuPutWeaponLevel(u16 x);
u16 MenuPutSkillLevel(u16 s1);
struct r_a16_x16 MenuFindSkillByte(void);
void StatusDrawNumbers(void);
void StatusSwapNumbers(void);
struct r_x16_y16 StatusTakeByteNumber(u16 x, u16 y);
struct r_x16_y16 StatusTakeWordNumber(u16 x, u16 y);
struct r_x16_y16 StatusTakeByte(u16 x, u16 y);
void StatusDrawGaugeOfNumber(u16 a, u16 y);
void StatusDrawGauge(u16 y);
void StatusSendGaugeTiles(u16 a, u16 x, u16 y);
u16 StatusScaleNumber(u16 a, u16 y);
void StatusDrawLines(void);
u16 StatusPutAilments(u16 a, u16 x);
u16 StatusPutExperience(u16 x);
u16 StatusPutNextLevel(u16 x);
u16 StatusPutManaPower(u16 x);
u16 StatusPutDigit(u8 a, u16 x);
u16 StatusPutMoney(u16 x);
u16 StatusPutHp(u16 x);
u16 StatusPutMp(u16 x);
u16 StatusPutLevel(u16 x);
u16 StatusPutName(u16 x);
void StatusFindMissingExperience(void);
u16 StatusFindRecord(void);
struct r_a16_z StatusGetAilments(void);
struct r_x16_y16 TextPutDescription(u16 x, u16 y);
u16 TextPutMenuText(u16 x, u16 y);
struct r_x16_y16 TextCopyToMenu(u16 x, u16 y, u8 db);
u16 StatusShowFigure(void);
void StatusLayText(void);
void StatusLayFourRows(u16 a, u16 x, u16 y);
u16 StatusLayTenRows(u16 a, u16 x, u16 y);
u16 StatusLayRows(u16 a, u16 x, u16 y);
void StatusMakeGaugeTiles(void);
u16 StatusFillHalfTile(u8 a, u16 x);
u16 StatusDivide(u8 a, u16 y);
bool MenuIsMemberThere(u8 a);
u8 MenuNextMember(u8 a);
u16 TextPutSixLineEnds(void);
u16 MenuSetupActionGrid(void);
void MenuPlaceChargeCursor(void);
void MenuDrawChargeLevels(void);
void MenuFindMemberWeapon(void);
u16 MenuStoreActionGrid(void);
void MenuMoveFigureToGrid(void);
struct r_x16_y16 MenuDrawFigureBlock(u16 x, u16 y);
struct r_x16_y16 MenuPutFigureSprite(u16 x, u16 y);
void MenuShowGridHelp(void);
void MenuShowChargeHelp(void);
void MenuShowHelpLine(u16 x);
u16 MenuSetupController(void);
u16 MenuShowButtonOrders(void);
u16 MenuDrawShoulders(void);
u16 MenuDrawButtonOrders(void);
void MenuTurnOrderOn(void);
void MenuTurnOrderBack(void);
void MenuTurnOrder(u8 a);
void MenuFindSetup(void);
bool MenuCompareOrders(void);
void MenuKeepOrders(void);
void MenuExchangeOrders(u8 a);
u16 MenuExchangeShoulders(void);
u16 MenuCrossShoulders(void);
void MenuKeepSetups(void);
void MenuRestoreSetups(void);
void MenuTakeSetups(void);
void MenuLoadMagicIcons(void);
void MenuLoadWeaponIcons(void);
void MenuSendIcons(void);
void MenuStartIcons(void);
void MenuPickWeaponIcons(void);
void MenuPickMagicIcons(void);
void MenuNextIconPlace(void);
void MenuPutIconSprite(void);
#if !JP
void StatusChestOpen(u16 a, u16 x);
#endif
#if !JP
void StatusChestReturn(void);
#endif
#if !JP
void StatusChestGive(u16 x);
#endif
#if !JP
void StatusChestSpring(u16 x, u16 y);
#endif
#if !JP
void StatusTrapNone(void);
#endif
#if !JP
void StatusTrapGas(void);
#endif
#if !JP
void StatusTrapHurt(void);
#endif
#if !JP
void StatusTrapPoison(void);
#endif
#if !JP
void StatusTrapStone(void);
#endif
#if !JP
void StatusTrapDoom(void);
#endif
#if !JP
void StatusChestShowOrb(u16 y);
#endif
struct r_a16_x16_y16 StatusAilmentsEnforce(u16 x, u16 y);
struct r_x16_y16 StatusAilmentsRise(u16 x, u16 y);
void StatusAilmentsLowGroup(u16 x);
void StatusAilmentsShapeGroup(u16 x);
void StatusAilmentsDrainGroup(u16 x);
struct r_a16_x16_y16 StatusLookSetBody(u16 a, u16 x, u16 y);
void StatusLookNothing(void);
void StatusLookSetHeldFar(u16 x);
u16 StatusLookSetHeld(u16 a, u16 x);
#if JP
struct r_a16_x8_y8 StatusSpellAfford(u8 y);
#endif
#if JP
u8 StatusSpellStrikes(u16 x, u16 y);
#endif
#if JP
void StatusSpellLeave(void);
#endif
void MagicSpellWorks(u16 x, u16 y);
void MagicTakeAbility(u16 y);
u16 MagicGiveAilments(u16 x);
void MagicElement(u16 x);
struct r_a16_y16 MagicStrength(u16 x);
void MagicDefence(u16 x);
u16 MagicDealDamage(u16 x);
u16 MagicCureAilments(u16 x, u16 y);
void MagicShareLevel(u16 y);
u16 MagicHarmPlain(void);
u16 MagicSlowDown(void);
u16 MagicSaberEarth(void);
u16 MagicSaberWater(void);
u16 MagicSaberFire(void);
u16 MagicSaberWind(void);
u16 MagicSaberLight(void);
u16 MagicSaberMoon(void);
u16 MagicSaber(u8 s1);
u16 MagicSpeedUp(void);
u16 MagicDefenceUp(void);
u16 MagicHarmDefence(void);
u16 MagicDrainHitPoints(u16 y);
u16 MagicRemedy(void);
u16 MagicHeal(void);
u16 MagicHarmAttack(void);
u16 MagicHarmAilment(void);
u16 MagicAilment(void);
u16 MagicAnalyze(u16 a);
u16 MagicDrainMagicPoints(u16 y);
u16 MagicMoonBoost(void);
void MagicMoonEnergy(u16 y);
u16 MagicManaFirst(u16 a);
u16 MagicRevive(u16 a);
void MagicWall(u16 y);
u16 MagicManaSecond(u16 a);
u16 MagicHarmByHalf(u16 y);
u16 MagicTakeOff(void);
u16 MagicBarrier(void);
u16 MagicLunarRandom(void);
u16 MagicLunarHealAll(u16 a);
void MagicLunarAllUp(void);
void MagicLunarAllDown(void);
void MagicLunarConfuseAll(void);
void MagicLunarMoogles(void);
void MagicLunarTinyHeroes(void);
void MagicLunarWeakEnemies(void);
void MagicLunarSenseless(void);
void MagicLunarMagicPoints(void);
struct r_a16_y8 TextRollFrame(u8 y);
struct r_a16_y8 TextRollLoad(void);
struct r_a16_y8 TextRollClear(void);
struct r_a16_y8 TextRollReadLine(void);
struct r_a16_y16_c TextRollColumn(u16 y);
struct r_y16_c TextRollCountAfresh(u16 y);
struct r_a16_y16_c TextRollTextEnd(u16 y);
struct r_a16_y16_c TextRollLineEnd(u16 y);
struct r_a16_y16_c TextRollLetter(u16 y);
void TextRollMoveLine(void);
void TextRollReturn(void);
u16 TextRollMoveOut(u16 a);
u16 TextRollEnd(void);
struct r_a16_y8 TextRollLoadDots(void);
struct r_a16_y8 TextRollCopyText(void);
u16 TextRollNextLine(void);
void TextRollEmptyLine(void);
struct r_a8_y8 ScreenFetchPadWords(u8 y);
struct r_stack20_stack21_stack22_stack23_stack4 ScreenFindPadAdapter(u8 stack20, u8 stack21, u8 stack22, u8 stack23);
struct r_y8_stack10_stack11_stack12_stack13_stack14_stack15_stack16_stack17_stack18_stack19_stack4_stack5_stack7_stack9 ScreenReadPadAdapter(u16 a, u16 stack5, u16 stack7);
struct r_a8_x16 MagicSpellReach(u16 x, u16 y);
struct r_a16_x8_y8 MagicSpellCast(u16 x, u16 y, u16 dp);
void MagicSkillGain(u16 y);
u16 MagicTakeLevel(u16 y);
void MagicSetSpellLevel(u16 x);
struct r_a16_x16_y16 RingGearPlaces(void);
void RingHideSprites(void);
void RingLoadTwelveIcons(u16 x);
void RingIconsReturn(void);
void RingListByNumbers(void);
void RingSendTwelveIcons(void);
u16 RingSendIcons(void);
u16 RingSendSpellIcons(u16 x);
struct r_a16_x16 RingSendSpellIcon(u16 x);
u16 RingSendTwelve(u16 x);
u16 RingSendIconTo(u16 a, u16 x);
struct r_a16_x16 RingSendEntryIcon(u16 x);
struct r_a16_x16 RingSendIcon(u8 a, u16 x);
void RingNextIconColors(void);
void RingUnpackTile(u16 a, u16 x, u16 y);
void RingUnpackIcon(u8 a);
struct r_x16_y16 RingUnpackIconTile(u16 x, u16 y);
void RingTileToFourPlanes(void);
void RingColorsOfTwelve(void);
void RingColors(void);
void RingColorsSecondHalf(void);
void RingColorsAt(u16 x);
u16 RingCopyColor(u16 x);
void RingPutColor(u16 a);
void RingKeepColors(void);
struct r_a16_x8_y16 RingGlow(u8 x, u16 y);
struct r_a16_x8_y16 RingGlowElements(u16 a, u8 x, u16 y);
void RingGlowReturn(void);
struct r_a16_x8_y16 RingGlowSpells(u16 a, u8 x, u16 y);
struct r_a16_x16 RingTurnSpellColors(u16 a, u16 x);
u16 RingPalettes(void);
u16 RingShopkeeperAndDarken(void);
u16 RingDarkenScreen(void);
u16 RingKeepAndDarken(void);
struct r_a16_x16 RingDarkenColor(u16 x);
u16 RingLightenScreen(void);
u8 RingSpriteColors(u8 y);
void RingColorsChanged(void);
u8 ShopRingKeeperColors(void);
void RingSendFrameTiles(void);
u8 RingChosenSpell(void);
u8 RingSpellData(u8 a);
void RingSoundPlay(u8 a, u8 s1);
void RingSoundTarget(void);
void RingSoundRefuse(void);
void RingSoundRefuse_a16(void);
void RingSoundAccept(void);
void RingSoundAccept_a16x16(void);
void RingSoundTurn(void);
void RingSoundOpen(void);
void RingSoundOpen_a16(void);
void RingSoundComeIn(void);
void ShopRingSoundTrade(void);
void ShopRingSoundTrade_a16(void);
void RingSoundEndIn(void);
void RingSoundEndOut(void);
void RingSoundEnemyMarked(void);
void RingMakeList(void);
void ShopRingGoods(void);
void RingListOwned(void);
u16 RingListEntries(u16 y);
struct r_a16_x16_y16 RingListSpell(u16 a, u16 x, u16 y);
struct r_a8_x16 RingGirlElement(void);
struct r_a8_x16 RingSpriteElement(void);
u16 RingListItems(u16 y);
void RingListReturn(void);
u16 RingListMagic(u16 y);
u16 RingListSettings(u16 y);
u16 RingListWeapons(u16 y);
u16 RingThingNumber(u8 a, u8 x);
u16 RingListGear(u16 y);
u16 RingListAdd(u16 a, u16 y);
void RingNoteWearerFar(u16 x);
void RingNoteWearer(u16 x);
void RingClearMarks(void);
void RingTurnList(void);
u16 RingCaptionFrame(u16 a);
u16 RingCaptionFrame_x16(u16 a);
void RingCaptionName(void);
u8 RingEntryPlace(u8 a);
void RingWaitText(u16 a);
void RingOpenWindow(u16 a);
struct r_a16_y16 ShopRingWriteMoney(u16 y);
u8 RingCloseWindow(u16 a, u8 y);
struct r_a16_y16 RingRunText(u16 x, u16 y);
struct r_a16_y16 RingRunTextOf(u8 a, u16 x, u16 y);
u16 RingWaitTextEnd(u16 a);
void RingTextReturn(void);
void RingStartText(u8 a, u16 x);
void RingCaptionNumbers(void);
void RingCaptionItemCount(void);
void RingCaptionMagicPoints(void);
void RingCaptionNoNumbers(void);
void RingCaptionAttack(void);
void RingCaptionDefense(void);
u16 RingWriteFirstNumber(u8 a, u16 x);
u16 RingWriteSign(u16 a, u16 x);
void RingWriteSecondNumber(u8 a, u16 x);
u16 RingWriteLastNumber(u16 a, u16 x);
u16 RingWriteEnd(u16 x);
u16 RingWriteNumber(u16 a, u16 x);
struct r_a8_y16 RingDivide(u8 a, u16 y);
struct r_x16_y16 RingWriteDigitOf(u8 a, u16 x, u16 y);
u16 RingWriteDigit(u8 a, u16 x);
void ShopRingWritePrice(void);
u16 ShopRingWriteNumber(u16 a, u16 x);
struct r_x16_y16 ShopRingWriteDigitOf(u16 a, u16 x, u16 y);
u16 ShopRingPrice(void);
u16 ShopRingLookUpPrice(void);
u16 RingItemCount(u8 a);
u16 RingItemByte(u8 a);
void RingWorkOutMember(void);
u8 RingArmorDefense(u8 a);
void ShopMarkWearers(u8 a, u8 x);
u16 ShopMarkWearer(u16 x, u16 y, bool z);
struct r_a16_x8_y16_z RingListTargets(void);
struct r_x16_y16 RingAddTarget(u16 x, u16 y);
struct r_x8_y16_z RingChooseTarget(u16 y);
struct r_a16_x8_y16_z RingTargetButtons(u16 a, u16 y);
struct r_a16_x8_y16_z RingTargetWaitUp(u16 a, u16 y);
struct r_a16_x8_y16_z RingTargetAgain(u16 a, u16 y);
struct r_a16_y8 RingNextTarget(u16 y);
struct r_a16_x8_y16 RingMarkTargets(u16 y);
struct r_a16_x16_y16 RingMarkTarget(u16 x, u16 y);
struct r_a16_y8 RingSwapFly(u16 a, u8 y);
void RingSwapStart(void);
void RingSwapSprite(u8 a, u16 x);
void RingSwapStep(u8 a, u16 x);
void RingSwapFrom(u16 x, u16 y);
struct r_a16_y8 RingSwapMoveBoth(void);
struct r_a16_y8 RingSwapMove(u16 x);
void MenuShowPlace(void);
struct r_a16_x16 MenuSendDigit(u16 a, u16 x);
struct r_a8_y8 MenuPlaceDigits(u16 a);
#if JP
void MenuPlaceDigitsRest(void);
#endif
#if JP
void MenuPlaceDigitsScrap(void);
#endif
void EffectGatherOpenFar(u16 y);
void EffectGatherOpen(u16 y);
void EffectGatherLaunch(u16 x, u16 y);
u16 EffectGatherMake(u16 a, u16 x);
void EffectGatherCloseFar(u16 x);
void EffectGatherClose(u16 x);
u8 EffectGatherMovePiece(u16 x, u16 y);
u16 EffectGatherStepFar(u16 x);
u16 EffectGatherStep(u16 x);
u16 EffectChaserMake(u16 a, u16 x, u16 y);
void EffectChaserCloseFar(u16 x);
void EffectChaserClose(u16 x);
void EffectChaserOpenFar(u16 y);
void EffectChaserOpen(u16 y);
void EffectChaserDrawPiece(u16 a, u16 x);
u16 EffectChaserTrailPlace(u8 a, u16 x);
void EffectChaserMove(u16 a, u16 x);
struct r_x16_y16 EffectChaserLook(u16 x);
u16 EffectChaserStepFar(u16 x);
u16 EffectChaserStep(u16 x);
void EffectWheelOpenFar(u16 y);
void EffectWheelOpen(u16 y);
u16 EffectWheelMake(u16 a, u16 x);
void EffectWheelCloseFar(u16 x);
void EffectWheelClose(u16 x);
void EffectWheelDrawFigure(u16 a, u16 x);
void EffectWheelNextPair(u16 x);
void EffectWheelDrawPair(u16 x);
u16 EffectWheelStepFar(u16 x);
u16 EffectWheelStep(u16 x);
u16 EffectWanderersMake(u16 a);
void EffectWindPush(u16 x, u16 y);
void EffectWindSlow(u16 a, u16 x);
void EffectWandererMove(u16 x, u16 y);
void EffectWindsChange(u16 x);
void EffectWandererSend(u16 x);
void EffectWanderersStep(u16 x);
void EffectKind6OpenFar(u16 y);
void EffectKind6Open(u16 y);
u16 EffectSparkMake(u16 a, u16 x, u16 y);
void EffectSparkCloseFar(u16 x);
void EffectSparkClose(u16 x);
void EffectSparkDrawTrail(u16 x);
void EffectSparkTurn(u16 x, bool v);
void EffectSparkSetSpeed(u16 a, u16 x);
struct r_x16_y16 EffectSparkLayPiece(u16 x);
u16 EffectSparkArrive(u16 x);
u16 EffectSparkRun(u16 x, u16 y);
u16 EffectSparkFlash(u16 x, u16 y);
u16 EffectSparkFlashBack(u16 y);
u16 EffectSparkFinish(u16 y);
u16 EffectSparkStepFar(u16 x);
u16 EffectSparkStep(u16 x);
void EffectGustOpenFar(u16 y);
void EffectGustOpen(u16 y);
u16 EffectGustMake(u16 a, u16 x);
void EffectGustCloseFar(u16 x);
void EffectGustClose(u16 x);
u16 EffectGustMove(u16 x);
u16 EffectGustSend(u16 x);
u16 EffectGustStepFar(u16 x);
u16 EffectGustStep(u16 x);
struct r_a16_y16 RingPlaceOnCircle(void);
void RingPlaceGoLeft(u16 a);
void RingPlaceGoRight(u16 a);
u16 RingPlaceCosine(u16 y);
u16 RingPlaceSine(u16 y);
u16 RingPlaceTimesRadius(u16 x);
struct r_x8_y16_z RingAreBagsEmpty(u8 x, u8 y);
void RingMarkRefusedFar(void);
void RingMarkRefused(void);
void RingRefuseMagic(u16 x);
void RingRefuseByState(u16 x);
void RingRefuseForState(void);
void RingRefuseAll(void);
void RingRefuseWeapons(void);
void RingRefuseSettings(void);
void RingRefuseNothing(void);
void RingRefuseKeeping(u16 y);
void RingRefuseEntry(u16 x);
void SpriteStoreSendAgain(void);
void SpriteStoreSendSlot(u8 a);
void EffectKind2OpenFar(u16 y);
void EffectKind2Open(u16 y);
u16 EffectKind2Make(u16 a, u16 x);
void EffectKind2CloseFar(u16 x);
void EffectKind2Close(u16 x);
u16 EffectKind2Draw(u16 x);
u16 EffectKind2StepFar(u16 x);
u16 EffectKind2Step(u16 x);
void TitleTilesInit(u16 a);
void TitleTilesFreeAll(u16 x);
u16 TitleTilesOfGroup(u16 a);
struct r_a16_x16 TitleTilesOpen(u16 a, u16 x);
void TitleTilesClose(u16 a);
u16 TitleTileTake(u16 a);
void TitleTileGive(u16 x);
u16 TitleTileSend(u16 a, u16 x, u16 y);
void TitleSceneryColorsInit(u16 a);
void TitleSceneryColorsFree(void);
u16 TitleSceneryReadPart(u16 a, u16 x, u16 y);
void TitleSceneryReadColors(u16 x);
u16 TitleColorCubePlace(u16 x, u8 db);
u16 TitleColorPack(u16 x);
u16 TitleColorCubeMark(u16 x);
u8 TitleColorIsNew(u16 x, u16 y);
u16 TitleColorCubeMarkSigns(u16 x);
u16 TitleColorCubeMarkOrders(u16 x);
void TitleColorCubeClear(void);
void TitleColorCubeFill(void);
u16 TitleScenerySendColors(void);
u8 TitleColorNearest(u16 x, u16 y);
u8 TitleColorNumber(u16 x);
void TitleScreenAreaSet(u16 a, u16 x, u16 y);
u16 TitleTextWriteLine(u16 x, u16 y);
void TitlePrologueColorTable(u16 x, u16 y);
void TitleTextColorTableGive(u16 x);
void TitlePrologueTablesStart(void);
void TitleMakersColorTable(u16 x, u16 y);
void TitleMakersTablesStart(void);
void TitleTextWait(u16 x);
u16 TitlePrologueStripColors(u16 x);
void TitleMakersLineColors(u16 x);
void TitlePrologueScrollLine(u16 x);
u16 TitlePrologueTablesStop(void);
void TitlePrologueThread(void);
void TitlePrologueThreadEnd(void);
u16 TitleMakersTablesStop(void);
void TitleMakersThread(void);
void TitleMakersThreadEnd(void);
void TitleNoticeWrongConsole(u16 x);
void TitleNoticeAdapter(u8 a, u16 x);
void TitleTransferInit(u16 a);
void TitleTransferFreeAll(void);
void TitleTransferTakeCounter(void);
u16 TitleTransferTakeChannel(u16 x);
u16 TitleTransferTake(u16 a);
void TitleTransferGive(u16 x);
struct r_a16_x16 TitleTransferAsk(u16 x);
void TitleTransferSend(void);
void TitleTransferRelease(void);
void TitleTransferSendNow(void);
u16 TitleTransferRunQueue(u16 a);
u16 TitleTransferClearSent(u16 x);
void TitleSkyThread(void);
void TitleSkyThreadEnd(void);
void TitleSkyFigure(u16 x);
u16 TitleSkyLoadSprites(void);
u16 TitleSkyStars(u16 x);
void TitleSkyBackdrop(void);
u16 TitleSkyBuild(void);
void TitleSkyFadeIn(void);
void TitleSkyBlink(u16 x);
void TitleSkyBlinkTail(void);
void TitleSceneryInit(void);
void TitleSceneryFree(void);
void TitleSceneryThreadEnd(void);
void TitleSceneryThread(void);
void TitleTextTilemapTail(u16 x);
void TitleSceneryTilemapTail(u16 x);
void TitleFlyerDraw(u16 dp);
u16 TitleFlyerGiveSprites(u16 dp);
void TitleFlyerInit(u16 a, u16 x, u16 dp);
void TitleFlyerStep(u16 dp);
void TitleFlyerThread(void);
void TitleFlyerThreadEnd(void);
void TitleSceneryLoadSteps(void);
void TitleSceneryFreeSteps(void);
u16 TitleBlockRead(u8 a, u16 x, u16 dp);
u16 TitleBlockRead_a16(u16 a, u16 x, u16 dp);
void TitleBlockScale(u16 dp);
void TitleBlockTransform(u16 dp);
u16 TitleBlockUnpack(u16 x, u16 dp);
u16 TitleTileMake(u16 x);
void TitleSquareUnpack(void);
void TitleSquareTints(void);
u16 TitleBlockColor(u16 x, u16 y);
u16 TitleSquareDraw(void);
void TitlePictureAskLine(u16 a, u16 x);
u16 TitlePictureUnpack(u16 a, u16 x);
void TitleBitsInit(u16 a);
void TitleBitsFree(void);
u16 TitleBitsMakeTree(u16 a, u16 x);
void TitleBitsOpen(u8 a, u16 x, u16 y);
u8 TitleBitsReadCode(u16 x);
u16 TitleBitsReadNumber(u16 x);
void TitleInterruptStart(void);
void TitleInterruptStop(void);
void TitleInterrupt(void);
u16 TitlePadInit(u16 a);
void TitlePadFree(void);
void TitlePadTakeOne(u8 a);
u16 TitlePadTake(u16 a, u16 x);
struct r_a16_x16 TitlePadGive(u16 a, u16 x);
void TitlePadWantPressed(u16 a, u16 x);
void TitlePadWantReleased(u16 a, u16 x);
u16 TitlePadWatchAdapters(void);
void TitlePadWatchAdaptersEnd(void);
u16 TitlePadFindAdapters(u16 x);
u16 TitlePadPort1First(void);
u16 TitlePadPort1Second(void);
u16 TitlePadPort1Third(void);
u16 TitlePadPort1Fourth(void);
u16 TitlePadPort2First(void);
u16 TitlePadPort2Second(void);
u16 TitlePadPort2Third(void);
u16 TitlePadPort2Fourth(void);
struct r_a16_x16 TitlePadRead(u16 x);
u16 TitlePadReadAll(u16 x);
u8 TitlePadAdapters(void);
void TitleThreadInit(void);
void TitleThreadFree(void);
struct r_x16_drop TitleThreadRunAll(void);
void TitleThreadLast(void);
struct r_a16_x16 TitleThreadMakeReady(u16 x);
void TitleThreadSwitchFar(void);
struct r_a16_x16_drop TitleThreadSwitch(void);
struct r_a16_x16 TitleThreadRunNext(u16 a);
struct r_a16_x16 TitleThreadGoOn(u16 x);
void TitleThreadBury(u16 x);
void TitleThreadFinished(void);
void TitleThreadFillStack(u16 x, u16 y);
u16 TitleThreadTakeStack(u16 a, u16 x, u16 y);
void TitleThreadGiveRecord(u16 x);
u16 TitleThreadMake(u16 a, u16 x);
struct r_a16_x16 TitleThreadStart(u16 a, u16 x);
struct r_a16_x16 TitleThreadWaitMessage(void);
struct r_a16_x16 TitleThreadWait(u16 x);
void TitleThreadWaitTail(void);
struct r_a16_x16 TitleThreadGiveWay(void);
struct r_a16_x16 TitleThreadWake(u16 a, u16 x);
struct r_a16_x16 TitleThreadEnd(u16 a, u16 x);
struct r_a8_x16 TitleThreadParent(void);
struct r_a8_x16 TitleThreadSelf(void);
struct r_a16_x16 TitleThreadFind(u16 a, u16 x);
void TitleThreadOwnDirectPage(void);
void TitleThreadOwnMemory(void);
void TitleThreadOwnTimer(void);
u16 TitleProgramInit(void);
void TitleProgramDone(void);
void TitleAdapterPause(u16 x);
struct r_a16_x16 TitleWaitOrButton(u16 x);
void TitleProgramIntro(void);
void TitleProgramSky(void);
void TitleMemoryInit(u16 x);
u16 TitleMemoryTakePages(u16 a);
void TitleMemoryGivePages(u16 x);
u16 TitleMemoryTake(u16 x);
u16 TitleMemoryTakeFilled(u16 a, u16 x);
void TitleMemoryGive(u16 x);
void TitleMemoryGiveThread(u16 a, u16 x);
u16 TitleMessageInit(u16 a);
void TitleMessageFreePool(void);
void TitleMessageGiveThread(u16 a, u16 x);
struct r_a16_x16 TitleMessageTake(u16 x);
u16 TitleMessageGive(u16 a, u16 x);
struct r_a16_x16 TitleMessageUnlink(u16 x);
void TitleMessageGiveList(u16 x);
struct r_a16_x16 TitleMessageSend(u16 a, u16 x);
void TitleMessageSendFirst(u16 a, u16 x);
struct r_a16_x16 TitleMessageWait(void);
void TitleFallerThread(u16 x);
void TitleFallerThreadEnd(void);
u16 TitleFallerInit(void);
void TitleFallerFall(u16 x);
void TitleFallerStep(u16 x);
void TitleFallerGive(u16 x);
void TitleSpriteInit(u16 a);
void TitleSpriteFreeAll(void);
struct r_a16_x16 TitleSpriteDrawNow(u16 x);
struct r_a16_x16 TitleSpriteFindFree(u16 a);
struct r_a16_x16 TitleSpriteFindFreeGroup(u16 a);
struct r_a16_x16_drop TitleSpriteTake(u16 a, u16 x);
void TitleSpriteHide(u16 x);
u16 TitleSpriteGiveOne(u16 x);
u16 TitleSpriteGive(u16 x);
struct r_a16_x16 TitleSpriteDraw(u16 x);
void TitleSpriteSetGroupKind(u16 a, u16 x);
void TitleSpriteSend(void);
void TitleSpriteOrderApply(void);
void TitleSpriteOrderSort(void);
void TitlePanelThread(u16 x);
void TitlePanelThreadEnd(void);
u16 TitlePanelInit(void);
void TitlePanelRun(u16 x);
void TitlePanelRunTail(void);
void TitlePanelStep(u16 x);
void TitlePanelDraw(void);
u16 TitlePaletteInit(void);
void TitlePaletteFreeAll(void);
u16 TitlePaletteTake(u8 a);
void TitlePaletteGive(u16 x);
u16 TitlePaletteSend(u16 x);
void TitlePaletteFetch(u16 x);
void TitlePaletteLoad(u16 a, u16 x, u16 y);
void TitlePaletteSendPlain(u16 x);
void TitlePaletteTurnDown(u16 a, u16 x);
void TitlePaletteTurnUp(u16 a, u16 x);
void TitlePaletteNumber(void);
void TitlePaletteKeep(u16 x);
void TitlePaletteRestore(u16 x);
void TitleSceneryLayTilemap(void);
void TitleSceneryRenewTiles(u16 x);
void TitleSceneryFreeTilemap(void);
u16 TitleSceneryAddTile(u16 a, u16 x);
void TitleRegisterInit(void);
u16 TitleRegisterSetStart(void);
u16 TitleRegisterValues(void);
struct r_a16_x16 TitleRegisterTake(u16 a);
void TitleRegisterGive(u16 x);
u16 TitleRegisterQueue(u16 x);
u8 TitleRegisterCount(void);
u16 TitleRegisterWrite(u16 x);
u16 TitleRegisterKeep(u16 x);
struct r_a16_x16 TitleRandomByte(void);
struct r_a16_x16 TitleRandomBelow(u16 a, u16 x);
void TitleRandomSeed(u16 x);
u16 TitleBitOfNumber(u8 a);
u16 TitleHighestBit(u16 x);
void TitleMemoryFill(u8 a, u16 x, u16 y);
u16 TitleMemoryCopyUp(u16 a, u16 x, u16 y);
void TitleMemoryCopyFar(u16 stack3, u8 stack5, u16 stack6, u8 stack8, u16 stack9);
void TitleMemoryCopyDown(u16 a, u16 x, u16 y);
u16 TitleSortedFind(u16 a, u16 x, u16 y);
void TitleSortedInsert(u16 a, u16 x, u16 y);
void TitleRectClip(u16 a, u16 x, u16 y);
void TitleTilemapInit(u16 a);
void TitleTilemapFreeAll(u16 x);
u16 TitleTilemapOfLayer(u8 a);
u16 TitleTilemapOfBuffer(u16 x);
u16 TitleTilemapOpen(u16 a);
u16 TitleTilemapClose(u16 x);
void TitleTilemapLayerBuffer(u8 a, u16 x);
void TitleTilemapSend(u16 x);
void TitleCopyInit(void);
u16 TitleCopyTake(void);
void TitleCopyGive(u16 x);
void TitleCopyQueue(u16 x);
void TitleCopyRun(u16 x);
u16 TitleCopyRunAll(void);
void TitlePictureThread(void);
void TitlePictureThreadEnd(void);
void TitlePictureDraw(void);
void TitlePictureStart(void);
void TitlePictureLighten(void);
void TitlePictureLightenTail(void);
void TitleTimerInit(u16 a);
void TitleTimerFreeTable(void);
u16 TitleTimerTake(u16 a);
void TitleTimerGive(u16 x);
void TitleTimerGiveThread(u16 a);
void TitleTimerSet(u16 x, u16 y);
void TitleTimerStop(u16 x);
void TitleTimerResume(u16 x);
void TitleTimerStopAgain(u16 x);
u16 TitleTimerRunOut(u16 x);
void TitleTimerCountEarly(void);
u16 TitleTimerCountRest(u16 x);
void TitleIntroThread(void);
void TitleIntroShowScreen(u16 x);
void TitleIntroScreenInit(void);
void TitleIntroNothing(void);
u16 TitleIntroBandSet(u16 x, u16 y);
u16 TitleIntroSceneryMessage(u16 x);
void TitleIntroSpriteMessage(u16 x);
void TitleIntroStartSprites(void);
void TitleIntroTextMessage(u16 x);
void TitleIntroSoundMessage(u16 a, u16 x);
void TitleIntroSkipThread(void);
struct r_a16_x16 TitleIntroSkip(u16 a, u16 x);
struct r_a16_x16 TitleIntroWait(u16 x);
struct r_a16_x16 TitleIntroFadeOut(void);
struct r_a16_x16 TitleIntroFadeIn(void);
struct r_a16_x16 TitleIntroOpening(u16 a);
struct r_a16_x16 TitleIntroBandOpen(u16 x);
struct r_a16_x16 TitleIntroScroll(void);
struct r_a16_x16 TitleIntroBandWiden(u16 x);
struct r_a16_x16 TitleIntroStopPicture(void);
void TitleIntroThreadEnd(u16 a);
struct r_a16_x16 TitleIntroClosing(void);
void TitleIntroCheckConsole(void);
void TitleIntroRun(u16 x);
void TitleIntroAdapterLine(u8 a);
void TitleIntroSoundThread(void);
void TitleIntroSoundThreadTail(void);
void TitleIntroSoundThreadEnd(void);
void TitleVramInit(u16 a);
void TitleVramFreeMap(void);
u8 TitleVramTake(u16 a);
u16 TitleVramGive(u16 a);
u16 TitleVramOwner(u16 x);
#endif
