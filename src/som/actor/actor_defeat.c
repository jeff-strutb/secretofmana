/* The end of a big enemy: it flashes, bursts, is gone, and what follows is started. */
#include "som.h"

enum {
    STEP_VANISH = 0x0008,       /* the frame in which the actor turns into the burst */
    STEP_OVER = 0x0080          /* from this frame on the state may end */
};

/* Starts an event. */
static void start_event(u16 event)
{
#if JP
    (void)EventDoorStart(event, 0);
#else
    EnemyStartEvent(event);
#endif
}

/* The last thing a beaten actor does: once nothing holds it up, its event is started. True if it is done. */
static bool end_with_event(void)
{
    u16 held = rd16(player_hero_bits);
    u16 event;

    held |= rd16(player_hero_bits + 1);
    held |= rd16(player_hero_bits + 2);
    if ((held & 0x0080) != 0) {
        return false;
    }
    if ((rd16(text_status) & 0x0020) != 0) {
        return false;
    }
    event = rd16(actor_end_event + rd16(actor_now));
    if (event != 0) {
        start_event(event);
    }
    return true;
}

/*
 * @routine C2:0AFD EnemyDefeatBegin
 * WHAT IT DOES: First state of a beaten big enemy: waits until it is free of all else, then starts its end.
 * HOW: The byte at $60 and the word at $4C of the record must both be 0; then the next state comes.
 * WAITS: no.
 * Entry: nothing. Exit: a leftover, and always false: the actor stays in play.
 */
struct r_a16_c EnemyDefeatBegin(void)
{
    u16 self = rd16(actor_now);
    u16 busy = rd16(actor_effect + self) & 0x00FF;

    if (busy == 0) {
        busy = rd16(actor_end_routines + self);
        if (busy == 0) {
            (void)inc16(actor_state + self);
            busy = EnemyDefeatFlash(self);
        }
    }
    return (struct r_a16_c){ busy, false };
}

/*
 * @routine C2:0B14 EnemyDefeatFlash
 * WHAT IT DOES: Starts the end of a beaten big enemy: its colours change, a picture is unpacked and a
 * message is asked for.
 * HOW: $60 of the record becomes $20 and the frame count starts again. Up to four rows of colours, named at
 * $18 with 0 as the end, get palette $49. Then picture $27 is unpacked into work RAM, and
 * message $8B00 asked for.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: a leftover of the message.
 */
u16 EnemyDefeatFlash(u16 self)
{
    u16 i, left;

    wr8(actor_effect + self, 0x20);
    wr16(actor_frames + self, 0);
    for (i = 0; i < 4; i++) {
        u16 row = rd16(actor_palettes + (u16)(self + i)) & 0x00FF;

        if (row == 0) {
            break;
        }
        (void)EffectColorsSet(0x0049, row);
    }
    (void)ActorUnpackToRam(0x0027);
    left = ActorAskForMessage(0x8B00);
    EnemyDefeatNothing();
    return left;
}

/*
 * @routine C2:0B4F EnemyDefeatNothing
 * WHAT IT DOES: Nothing.
 * HOW: A bare return where something was once called.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyDefeatNothing(void)
{
}

/*
 * @routine C2:0B50 EnemyDefeatVanish
 * WHAT IT DOES: Last state of a beaten big enemy: it turns into a burst, and its event is started.
 * HOW: In frame 8 the burst is made; the colours go round for 128 frames. Then it waits until bit 7 is set
 * in none of $D9 to $DB and bit 5 of $1D04 is clear, and starts the event at $72 of the record, if any.
 * WAITS: no.
 * Entry: nothing. Exit: true when the actor is done with.
 */
bool EnemyDefeatVanish(void)
{
    u16 self = rd16(actor_now);
    u16 frame = rd16(actor_frames + self);

    if (frame >= STEP_OVER) {
        return end_with_event();
    }
    if (frame == STEP_VANISH) {
        EnemyBurstMake(self);
    }
    ActorTurnRowColours();
    return false;
}

/*
 * @routine C2:0B8B EnemyDefeatSparks
 * WHAT IT DOES: Second state of a beaten big enemy: flashes break out all over it.
 * HOW: In frame 24 event $07F8 is started and bank C0 settles the fight. Until frame 52 a flash is made every
 * fourth frame while the colours go round. Then the shadow goes, message $8A00 is asked for and the next
 * state comes.
 * WAITS: no.
 * Entry: nothing. Exit: always false: the actor stays in play.
 */
bool EnemyDefeatSparks(void)
{
    u16 self = rd16(actor_now);
    u16 frame = rd16(actor_frames + self);

    if (frame == 0x0018) {
        start_event(0x07F8);
        StatusDoorActorEnd(rd16(actor_now));
        self = rd16(actor_now);
        frame = rd16(actor_frames + self);
    }
    if (frame < 0x0034) {
        if ((frame & 0x0003) == 0) {
            EnemyDefeatMakeFlash();
        }
        ActorTurnRowColours();
        return false;
    }
    wr16(actor_shadow_size + self, 0);
    (void)inc16(actor_state + self);
    wr16(actor_frames + self, 0);
    (void)ActorAskForMessage(0x8A00);
    return false;
}

/*
 * @routine C2:0BC9 EnemyDefeatRunOwn
 * WHAT IT DOES: Runs the routine an enemy has of its own for the moment it vanishes.
 * HOW: Jumps through the address given, put at $020C.
 * WAITS: as that routine does.
 * Entry: routine, its address; self, the actor's record. Exit: the record as that routine leaves it.
 */
u16 EnemyDefeatRunOwn(u16 routine, u16 self)
{
    wr16(actor_scratch_pointer, routine);
    return EnemyDefeatOwnRoutineJump(rd16(actor_scratch_pointer), self);
}

/*
 * @routine C2:0BCE EnemyDefeatVanishOwn
 * WHAT IT DOES: Last state of a beaten enemy that may have a routine of its own for the moment it vanishes.
 * HOW: As the plain last state; in frame 8 the routine at $78 of the record, if any, is run before the
 * burst is made.
 * WAITS: no.
 * Entry: nothing. Exit: true when the actor is done with.
 */
bool EnemyDefeatVanishOwn(void)
{
    u16 self = rd16(actor_now);
    u16 frame = rd16(actor_frames + self);

    if (frame >= STEP_OVER) {
        return end_with_event();
    }
    if (frame == STEP_VANISH) {
        u16 own = rd16(actor_vanish_routine + self);

        if (own != 0) {
            self = EnemyDefeatRunOwn(own, self);
        }
        EnemyBurstMake(self);
    }
    ActorTurnRowColours();
    return false;
}

#if !JP
/*
 * @routine C2:0C11 EnemyStartEvent
 * WHAT IT DOES: Starts the event that goes with a big enemy's end.
 * HOW: Marks a player's byte first, which the Japanese version does not.
 * WAITS: as the event's start does.
 * Entry: event, its number. Exit: nothing.
 */
void EnemyStartEvent(u16 event)
{
    EnemyMarkFirstPlayer();
    (void)EventDoorStart(event, 0);
}

/*
 * @routine C2:0C1B EnemyMarkFirstPlayer
 * WHAT IT DOES: Sets bit 7 for the first of the three players who has a character.
 * HOW: Looks through $D9 to $DB for the first byte that is not 0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyMarkFirstPlayer(void)
{
    u16 player;

    for (player = 0; player < 3; player++) {
        u8 character = rd8(player_hero_bits + player);

        if (character != 0) {
            wr8(player_hero_bits + player, character | 0x80);
            break;
        }
    }
}
#endif

/*
 * @routine C2:0C33 EnemyDefeatMakeFlash
 * WHAT IT DOES: Makes one flash on a beaten enemy, colours included.
 * HOW: Palette $48 goes to row 15, then the flash itself is made.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyDefeatMakeFlash(void)
{
    (void)EffectColorsSet(0x0048, 0x000F);
    ActorMakeFlashNear();
}

/*
 * @routine C2:0C3C ActorMakeFlashNear
 * WHAT IT DOES: Makes a flash at a random place on the running actor.
 * HOW: Two random numbers up to 64 go to $0299 and $029B. The place is up to 32 dots to either side and up
 * to 64 dots above the actor's. The US version leaves it at that when there is no room for one more actor;
 * the Japanese does not look and writes the place to $0034 and $003B, over other variables.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorMakeFlashNear(void)
{
    struct r_x16_c flash;
    u16 self, flags, off;

    wr16(actor_scratch_3, ActorRandom(0x40).a);
    wr16(actor_scratch_4, ActorRandom(0x40).a);
    self = rd16(actor_now);
    wr16(actor_scratch_1, rd16(actor_map_x + self));
    wr16(actor_scratch_2, rd16(actor_map_y + self));
    flags = (u16)((rd16(actor_look + self) & 0x0003) | 0xA920);
    flash = ActorMake(at_ActorFlashUpdate, flags);
#if !JP
    if (flash.c) {
        return;
    }
#endif
    off = (u16)-(u16)(rd16(actor_scratch_3) - 0x0020);
    wr16(actor_map_x + flash.x, (u16)(off + rd16(actor_scratch_1)));
    off = (u16)(rd16(actor_scratch_4) - 0x0040);
    wr16(actor_map_y + flash.x, (u16)(off + rd16(actor_scratch_2)));
}

/*
 * @routine C2:0C89 ActorTurnRowColours
 * WHAT IT DOES: Moves the colours of the running actor round by one place.
 * HOW: The rows are named at $18 of the record, 0 as the end. In the palette copy at $0600 the colours 2
 * to 15 of each row move up by one and the last comes to the place of the first of them.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ActorTurnRowColours(void)
{
    u16 entry;

    for (entry = rd16(actor_now);; entry++) {
        u16 row = rd16(actor_palettes + entry) & 0x00FF;
        u16 colours, colour, first;

        if (row == 0) {
            break;
        }
        colours = (u16)(row << 5);
        wr16(setup_progress, colours);
        wr16(actor_scratch_pointer, (u16)(colours + 0x061E));
        wr16(colour_row_first_at, (u16)(rd16(setup_progress) + 0x0604));
        wr16(actor_scratch_1, rd16(AT(0x7E, rd16(actor_scratch_pointer))));
        colour = (u16)(rd16(setup_progress) + 0x001E);
        first = (u16)(rd16(setup_progress) + 0x0004);
        wr16(setup_progress, first);
        do {
            u16 before = (u16)(colour - 2);

            wr16(screen_palettes + colour, rd16(screen_palettes + before));
            colour = before;
        } while (colour != rd16(setup_progress));
        wr16(AT(0x7E, rd16(colour_row_first_at)), rd16(actor_scratch_1));
    }
}

#if !JP
/*
 * @routine C2:0CE0 ActorSetPictureC7
 * WHAT IT DOES: Writes $C7 to $A2 of an actor's record.
 * HOW: One byte.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void ActorSetPictureC7(u16 self)
{
    wr8(actor_picture + 2 + self, 0xC7);
}
#endif
