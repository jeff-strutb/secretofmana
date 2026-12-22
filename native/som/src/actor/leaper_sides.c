/* leaper_sides.c: the two parts at the sides of the leaping boss, which stay with it and look as it does. */
#include "actor/enemy_leaper.h"

#include "actor/actor.h"
#include "actor/boss_scripts.h"

enum { SIDE_START, SIDE_FOLLOWS };
enum { BOSS_GONE = 6 };         /* his state from when he bursts on */

/*
 * @routine C2:6A98 EnemyLeaperSideMove
 * WHAT IT DOES: Keeps the part at its side of the boss, at his height, and drawn before him on the first side, behind him on
 * the second. With the boss mirrored the two change sides.
 * HOW: Down it also goes by the shift of the boss's picture, read without its sign. The original adds the two with a carry
 * from the sum with the part's offset, which never comes: both offsets are above 0 and so is the boss's place.
 */
static void EnemyLeaperSideMove(Actor *a)
{
    const Actor *boss = a->boss.owner;
    int side = leaper_side_own(a)->side;
    const s16le *offset = &data.leaper_side_offsets[side * 2];
    int across = boss->boss.look & LOOK_MIRROR_ACROSS ? -offset[0] : offset[0];
    int down = offset[1] + (u8)boss->boss.picture_shift_y;

    set_whole(&a->boss.place_x, (s16)(whole(boss->boss.place_x) + across));
    set_whole(&a->boss.place_y, (s16)(whole(boss->boss.place_y) + down));
    set_whole(&a->boss.altitude, whole(boss->boss.altitude));
    a->plane = boss->plane;
    a->screen_y = (s16)(boss->screen_y + (side == 0 ? 8 : -8));
}

/*
 * @routine C2:6A37 EnemyLeaperSideFollow
 * WHAT IT DOES: Mirrors the part as the boss is and gives it the animation for his picture, whenever that is another one.
 * True once he bursts.
 * HOW: The number his animations leave in picture_shift_y is looked up in a list of four; one that is not in it gets the
 * fifth animation, number 0.
 */
static bool EnemyLeaperSideFollow(Actor *a)
{
    enum { PICTURES = 4 };
    const Boss *boss = &a->boss.owner->boss;
    EnemyLeaperSideOwn *own = leaper_side_own(a);
    u8 picture = (u8)boss->picture_shift_y;
    int i = 0;

    if (boss->state >= BOSS_GONE)
        return true;
    a->boss.look = (u16)((a->boss.look & ~LOOK_MIRROR_ACROSS) | (boss->look & LOOK_MIRROR_ACROSS));
    if (picture == own->picture_seen)
        return false;
    own->picture_seen = picture;
    while (i < PICTURES && picture != data.leaper_side_pictures[i])
        i++;
    ActorSetAnimation(a, data.leaper_side_animations[i]);
    return false;
}

/*
 * @routine C2:6A1D EnemyLeaperSideStart
 * WHAT IT DOES: Brings the part into play.
 */
static void EnemyLeaperSideStart(Actor *a)
{
    boss_show(a, true);
    a->boss.state = SIDE_FOLLOWS;
    ActorSetAnimation(a, 0x14A);
    a->boss.move_routine = EnemyLeaperSideMove;
}

/*
 * @routine C2:6A11 EnemyLeaperSideUpdate
 * WHAT IT DOES: Runs the part; true when it may go.
 */
bool EnemyLeaperSideUpdate(Actor *a)
{
    if (a->boss.state == SIDE_START)
        EnemyLeaperSideStart(a);
    return EnemyLeaperSideFollow(a);
}
