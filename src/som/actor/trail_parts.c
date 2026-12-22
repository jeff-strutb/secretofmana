/* The parts that trail behind a boss one after the other, each on the path of the one before it. */
#include "som.h"

/* State 6 is the burst; an owner in state 7 or later is already gone. */
enum { STATE_BURST = 6, OWNER_GONE = 7, FIRST_BOSS_RECORD = 0xE600 };

/* Marks a new part as in use, with the movement along its owner's path. */
static void part_start(u16 self)
{
    wr16(actor_in_use + self, 1);
    inc16(actor_state + self);
    wr16(actor_move_routine + self, at_EnemyTrailMove);
}

/* The owner's place becomes the part's. */
static void take_owner_place(u16 self)
{
    u16 owner = rd16(actor_owner + self);

    wr16(actor_map_x + self, rd16(actor_map_x + owner));
    wr16(actor_map_y + self, rd16(actor_map_y + owner));
}

/* Direction from the part to its owner, left at $026A. */
static void find_owner_direction(u16 self)
{
    u16 owner = rd16(actor_owner + self);

    wr16(multiply_a, rd16(actor_map_x + self));
    wr16(multiply_b, rd16(actor_map_y + self));
    wr16(product_low, rd16(actor_map_x + owner));
    wr16(remainder, rd16(actor_map_y + owner));
    (void)ActorDirectionOf4();
}

/* The part's look word with the turned bit from $0295. */
static void set_turned(u16 self)
{
    u16 look = (u16)(rd16(actor_look + self) & 0xFF3F);

    look |= rd16(actor_scratch_1);
    wr16(actor_look + self, look);
}

/* The signal goes one step along: from the owner's place for it, through two of the part's, to $14. */
static void pass_signal(u16 self, u32 owner_signal)
{
    wr16(actor_step_time + self, rd16(actor_mood + self));
    wr16(actor_mood + self, rd16(actor_spell_waits + self));
    wr16(actor_spell_waits + self, rd16(owner_signal));
}

/* With the signal arrived the part shows its bulge. */
static void show_signal(u16 self)
{
    if (rd16(actor_step_time + self) == 0xFFFF) {
        ActorSetAnimation(0x013B, self);
    }
}

/*
 * @routine C2:77A7 EnemyTrailUpdate
 * WHAT IT DOES: Runs the state of a trailing part of the first kind.
 * HOW: The state number ($94) picks the routine: start, follow, burst (states 2 to 6), end.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the part may go.
 */
bool EnemyTrailUpdate(u16 self)
{
    return EnemyTrailStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:77BF EnemyTrailTurningUpdate
 * WHAT IT DOES: Runs the state of a trailing part of the second kind, which has pictures for up and down.
 * HOW: The state number ($94) picks the routine: start, follow, burst (states 2 to 6), end.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the part may go.
 */
bool EnemyTrailTurningUpdate(u16 self)
{
    return EnemyTrailTurningStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:77D7 EnemyTrailStart
 * WHAT IT DOES: State 0 of the first kind: brings the part into play where its owner is.
 * HOW: Animation $13C and the movement that keeps it on the owner's path. The American version also sets $A2
 * of the record first.
 * WAITS: no.
 * Entry: nothing. Exit: false, the part stays.
 */
bool EnemyTrailStart(void)
{
    u16 self = rd16(actor_now);

#if !JP
    ActorSetPictureC7(self);
#endif
    take_owner_place(self);
    ActorSetAnimation(0x013C, self);
    part_start(self);
    return false;
}

/*
 * @routine C2:7802 EnemyTrailTurningStart
 * WHAT IT DOES: State 0 of the second kind: brings the part into play where its owner is.
 * HOW: As for the first kind, with animation $140 plus the form in $42.
 * WAITS: no.
 * Entry: nothing. Exit: false, the part stays.
 */
bool EnemyTrailTurningStart(void)
{
    u16 self = rd16(actor_now);

#if !JP
    ActorSetPictureC7(self);
#endif
    take_owner_place(self);
    ActorSetAnimation((u16)(0x0140 + rd16(actor_variant + self)), self);
    part_start(self);
    return false;
}

/*
 * @routine C2:7831 EnemyTrailFollow
 * WHAT IT DOES: State 1 of the first kind: faces its owner and passes the boss's signal down the row.
 * HOW: The part right behind the boss takes the signal from the boss, the others from the part before them.
 * An owner past its burst sends this part to its own.
 * WAITS: no.
 * Entry: nothing. Exit: false, the part stays.
 */
bool EnemyTrailFollow(void)
{
    u16 self = rd16(actor_now);
    u16 owner = rd16(actor_owner + self);

    if (rd16(actor_state + owner) >= OWNER_GONE) {
        wr16(actor_state + self, STATE_BURST);
        return false;
    }
    EnemyTrailFaceOwner(self);
    self = rd16(actor_now);
    if (rd16(actor_owner + self) == FIRST_BOSS_RECORD) {
        EnemyTrailSignalFromBoss();
    } else {
        EnemyTrailSignalFromPart();
    }
    return false;
}

/*
 * @routine C2:785D EnemyTrailTurningFollow
 * WHAT IT DOES: State 1 of the second kind: shows the picture for its owner's direction and passes the
 * signal on.
 * HOW: Form 0 shows the signal when it comes, the other form only passes it. An owner past its burst sends
 * this part to its own.
 * WAITS: no.
 * Entry: nothing. Exit: false, the part stays.
 */
bool EnemyTrailTurningFollow(void)
{
    u16 self = rd16(actor_now);
    u16 owner = rd16(actor_owner + self);

    if (rd16(actor_state + owner) >= OWNER_GONE) {
        wr16(actor_state + self, STATE_BURST);
        return false;
    }
    EnemyTrailPictureToOwner(self);
    self = rd16(actor_now);
    if (rd16(actor_variant + self) == 0) {
        EnemyTrailSignalFromPart();
    } else {
        EnemyTrailSignalUnseen();
    }
    return false;
}

/*
 * @routine C2:7886 EnemyTrailBurst
 * WHAT IT DOES: States 2 to 6 of both kinds: the part bursts.
 * HOW: Next state, look word $9811, animation $15C, frame count from 0.
 * WAITS: no.
 * Entry: nothing. Exit: false, the part stays.
 */
bool EnemyTrailBurst(void)
{
    u16 self = rd16(actor_now);

    inc16(actor_state + self);
    wr16(actor_look + self, 0x9811);
    ActorSetAnimation(0x015C, self);
    wr16(actor_frames + self, 0);
    return false;
}

/*
 * @routine C2:789C EnemyTrailEnd
 * WHAT IT DOES: State 7 of both kinds: the part goes when its burst is over.
 * HOW: The animation is over when $9E is 0; the use mark is cleared then.
 * WAITS: no.
 * Entry: nothing. Exit: true when the part is done.
 */
bool EnemyTrailEnd(void)
{
    u16 self = rd16(actor_now);

    if (rd16(actor_animation_runs + self) != 0) {
        return false;
    }
    wr16(actor_in_use + self, 0);
    return true;
}

/*
 * @routine C2:78AA EnemyTrailFaceOwner
 * WHAT IT DOES: Turns the part's picture to the side its owner is on.
 * HOW: The direction to the owner picks from a table whether bit $40 of the look word is set.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyTrailFaceOwner(u16 self)
{
    find_owner_direction(self);
    wr16(actor_scratch_1, rd16(enemy_trail_turned + (u16)(rd16(picture_scratch_2) << 1)));
    set_turned(rd16(actor_now));
}

/*
 * @routine C2:78DC EnemyTrailPictureToOwner
 * WHAT IT DOES: Gives the part the picture for the direction its owner is in.
 * HOW: The direction, kept in $AB, picks the turned bit from one table and the animation from another, of
 * which there is one for each form.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyTrailPictureToOwner(u16 self)
{
    u16 direction, entry, animation;
    u32 animations;

    find_owner_direction(self);
    direction = rd16(picture_scratch_2);
    self = rd16(actor_now);
    wr16(actor_hero_direction + self, direction);

    animations = rd16(actor_variant + self) == 0 ? enemy_trail_animations : enemy_trail_animations_2;
    entry = (u16)(rd16(actor_hero_direction + self) << 1);
    wr16(actor_scratch_1, rd16(enemy_trail_turned_2 + entry));
    animation = rd16(animations + entry);
    self = rd16(actor_now);
    ActorSetAnimation(animation, self);
    set_turned(self);
}

/*
 * @routine C2:7938 EnemyTrailMove
 * WHAT IT DOES: Movement each frame: the part goes where its owner was five moves ago, bobbing up and down.
 * HOW: A row of five places, the oldest first: $B6/$B8, $BA/$BC, $BE/$76, $78/$7A and $7C/$7E. It moves up
 * by one, with the owner's place now at the end, only when the owner has moved. The height is $B4 plus $B4
 * times the cosine of an angle ($B2) that turns by $10 of $400 a frame.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: nothing.
 */
void EnemyTrailMove(u16 self)
{
    u16 angle, height, owner, across, down;

    wr16(actor_map_x + self, rd16(actor_move_choice + self));
    wr16(actor_map_y + self, rd16(actor_attack_choice + self));

    angle = (u16)(rd16(actor_script_place + self) + 0x0010);
    wr16(actor_script_place + self, angle);
    wr16(multiply_a, ActorCosine(angle).a);
    self = rd16(actor_now);
    wr16(multiply_b, rd16(actor_start_routine + self));
    ActorMultiplySignedWords();
    self = rd16(actor_now);
    height = rd16(product_low + 1);
    height = (u16)(height + rd16(actor_start_routine + self));
    wr16(actor_altitude + self, height);

    owner = rd16(actor_owner + self);
    across = rd16(actor_map_x + owner);
    if (across == rd16(actor_step_flags + self)) {
        down = rd16(actor_map_y + owner);
        if (down == rd16(actor_mode + self)) {
            return;
        }
    }
    wr16(actor_move_choice + self, rd16(actor_struck_choice + self));
    wr16(actor_attack_choice + self, rd16(actor_first_script + self));
    wr16(actor_struck_choice + self, rd16(actor_struck_script + self));
    wr16(actor_first_script + self, rd16(actor_step_table + self));
    wr16(actor_struck_script + self, rd16(actor_vanish_routine + self));
    wr16(actor_step_table + self, rd16(actor_step + self));
    wr16(actor_vanish_routine + self, rd16(actor_step_flags + self));
    wr16(actor_step + self, rd16(actor_mode + self));
    wr16(actor_step_flags + self, rd16(actor_map_x + owner));
    wr16(actor_mode + self, rd16(actor_map_y + owner));
}

/*
 * @routine C2:79B8 EnemyTrailSignalFromBoss
 * WHAT IT DOES: The first part of the row takes the boss's signal and shows it when it has gone through.
 * HOW: The signal is $B4 of the boss's record, cleared once taken. It goes through $80 and $82 to $14, a
 * step a frame; when $FFFF arrives there animation $13B starts.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyTrailSignalFromBoss(void)
{
    u16 self = rd16(actor_now);
    u16 owner = rd16(actor_owner + self);

    pass_signal(self, actor_start_routine + owner);
    wr16(actor_start_routine + owner, rd16(word_zero));
    show_signal(self);
}

/*
 * @routine C2:79E3 EnemyTrailSignalFromPart
 * WHAT IT DOES: A part farther back takes the signal from the part before it and shows it when it has gone
 * through.
 * HOW: As the first part does, but from $82 of the owner, which is left alone.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyTrailSignalFromPart(void)
{
    u16 self = rd16(actor_now);
    u16 owner = rd16(actor_owner + self);

    pass_signal(self, actor_mood + owner);
    show_signal(self);
}

/*
 * @routine C2:7A09 EnemyTrailSignalUnseen
 * WHAT IT DOES: The same for a part that does not show the signal.
 * HOW: The signal is still compared with $FFFF, but nothing comes of it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyTrailSignalUnseen(void)
{
    u16 self = rd16(actor_now);
    u16 owner = rd16(actor_owner + self);

    pass_signal(self, actor_mood + owner);
    (void)rd16(actor_step_time + self);
}
