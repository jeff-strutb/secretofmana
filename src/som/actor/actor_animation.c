/* An actor's animation: starting one, its count of frames, and the reading of its script. */
#include "som.h"

/*
 * @routine C2:1394 ActorSetAnimation
 * WHAT IT DOES: Starts an animation on an actor.
 * HOW: Notes the number, puts the script at its start and the frame count at 1, so that the first picture is
 * read at the next turn. It also clears the byte at $5A of the record and sets the bank of the pictures to
 * $CA.
 * WAITS: no.
 * Entry: animation, its number; self, the actor's record. Exit: nothing.
 */
void ActorSetAnimation(u16 animation, u16 self)
{
    wr16(actor_animation + self, animation);
    wr16(actor_animation_runs + self, 1);
    wr16(actor_animation_at + self, 0);
    wr8(actor_has_hit + self, 0);
    wr8(actor_picture + 2 + self, 0xCA);
}

/* Counts the frames of the picture shown. True on the frame the count runs out; a count of 0 stands still. */
static bool picture_is_over(u16 self)
{
    wr8(actor_script + 2, 0xC1);
    if (rd8(actor_animation_runs + self) == 0) {
        return false;
    }
    return dec8(actor_animation_runs + self) == 0;
}

/*
 * @routine C2:13AD ActorAnimate
 * WHAT IT DOES: Takes an actor's animation one frame on and makes the list of its sprites.
 * HOW: When the picture's frames are over the script is read on. An actor with the top bit of its look set
 * gets its tiles from the shared store, so its tiles are asked for and its list is made anew every frame; for
 * others the list is made only when the picture changes.
 * WAITS: no.
 * Entry: self, the actor's record; kept, handed back when nothing is made. Exit: the offset the last routine
 * left off at in the picture's data, else what came in.
 */
u16 ActorAnimate(u16 self, u16 kept)
{
    if (rd16(actor_look + self) & 0x8000) {
        if (picture_is_over(self)) {
            self = ActorReadAnimation(self);
        }
        self = ActorAskTiles(self);
        return ActorMakePicture(self);
    }
    if (picture_is_over(self)) {
        self = ActorReadAnimation(self);
        kept = ActorMakePicture(self);
    }
    return kept;
}

/*
 * @routine C2:13EB ActorReadAnimation
 * WHAT IT DOES: Reads an actor's animation script up to the next picture.
 * HOW: The script of each number is found through a table of addresses in bank C1. A byte with bit 0 set is a
 * command, whose routine reads what belongs to it. One with bit 0 clear begins a picture: the byte and the
 * next are the address of its data, the third how many frames it is shown, 0 for ever.
 * WAITS: no.
 * Entry: self, the actor's record; the script's bank in (actor_script + 2). Exit: the actor's record.
 */
u16 ActorReadAnimation(u16 self)
{
    u16 at = (u16)(rd16(actor_animation + self) * 2);
    u8 first;

    wr16(actor_script, rd16(animation_scripts + at));
    self = rd16(actor_now);
    at = rd16(actor_animation_at + self);
    for (;;) {
        struct r_x16_y16 next;

        first = rd8(rd24(actor_script) + at);
        wr8(actor_count_scratch, first);
        at++;
        if (!(first & 0x01)) {
            break;
        }
        next = ActorAnimationCommand(first, at);
        self = next.x;
        at = next.y;
    }
    wr8(actor_picture + self, first);
    wr8(actor_picture + 1 + self, rd8(rd24(actor_script) + at));
    at++;
    wr8(actor_animation_runs + self, rd8(rd24(actor_script) + at));
    at++;
    wr16(actor_animation_at + self, at);
    return self;
}

/*
 * @routine C2:1425 ActorAnimationCommand
 * WHAT IT DOES: Runs one command of an animation script.
 * HOW: The byte without its bit 0 is the offset into a table of routines.
 * WAITS: no.
 * Entry: command, the byte; at, the offset in the script of what follows it. Exit: the actor's record and the
 * offset in the script where reading goes on.
 */
struct r_x16_y16 ActorAnimationCommand(u8 command, u16 at)
{
    u16 index = command & 0xFE;

    return AnimationCommandTable(index, index, at);
}
