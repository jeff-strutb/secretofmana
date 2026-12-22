/* actor_animation.c: a big enemy's animation: starting one, its count of frames, and the reading of its script. */
#include "actor/actor.h"

#include "actor/actor_drawing.h"
#include "actor/actor_tiles.h"
#include "actor/animation_commands.h"
#include "data/data.h"

/*
 * @routine C2:1394 ActorSetAnimation
 * WHAT IT DOES: Starts an animation on an actor. Its first picture is read at the actor's next turn. The hits it has
 * dealt no longer count.
 */
void ActorSetAnimation(Actor *a, int number)
{
    a->boss.animation = (u16)number;
    a->boss.animation_runs = 1;
    a->boss.animation_at = data_at(SET_ACTOR_ANIMATIONS, data.animation_scripts[number]);
    a->has_hit = 0;
}

/* Counts the frames of the picture shown. True on the frame the count runs out; a count of 0 stands still. */
static bool picture_is_over(Actor *a)
{
    if (a->boss.animation_runs == 0)
        return false;
    return --a->boss.animation_runs == 0;
}

/*
 * @routine C2:13EB ActorReadAnimation
 * WHAT IT DOES: Reads an actor's animation up to the next picture and carries out the commands before it.
 */
static void read_animation(Actor *a)
{
    const u8 *at = a->boss.animation_at;

    while (*at & 1)
        at = ActorAnimationCommand(a, (AnimationCommand)*at, at + 1);
    a->boss.picture = data_at(SET_ACTOR_PICTURES, data_u16(at));
    a->boss.animation_runs = at[2];
    a->boss.animation_at = at + 3;
}

/*
 * @routine C2:13AD ActorAnimate
 * WHAT IT DOES: Takes an actor's animation one frame on and makes the list of its sprites.
 * HOW: One whose tiles are in the shared store has them asked for and its list made anew every time, as a tile's place
 * may have changed; for others the list is made only when the picture changes.
 */
void ActorAnimate(Actor *a)
{
    bool over = picture_is_over(a);

    if (over)
        read_animation(a);
    if (a->boss.look & LOOK_STORE_TILES) {
        ActorAskTiles(a);
        ActorMakePicture(a);
    } else if (over) {
        ActorMakePicture(a);
    }
}
