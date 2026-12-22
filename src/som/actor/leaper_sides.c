/* The two parts at the sides of the leaping boss, which stay with it and look as it does. */
#include "som.h"

enum { MIRRORED = 0x0040 };

/*
 * @routine C2:6A11 EnemyLeaperSideUpdate
 * WHAT IT DOES: Runs the state of a part at the boss's side.
 * HOW: The state number ($94) picks one of two routines: start, follow.
 * WAITS: no.
 * Entry: self, the actor's record. Exit: true when the part may go.
 */
bool EnemyLeaperSideUpdate(u16 self)
{
    return EnemyLeaperSideStateTable((u16)(rd16(actor_state + self) << 1));
}

/*
 * @routine C2:6A1D EnemyLeaperSideStart
 * WHAT IT DOES: State 0: brings the part into play.
 * HOW: Animation $14A and the movement that keeps it at the boss's side, then the next state's work at once.
 * The American version also sets $A2 of the record first.
 * WAITS: no.
 * Entry: nothing. Exit: true when the part may go.
 */
bool EnemyLeaperSideStart(void)
{
    u16 self = rd16(actor_now);

#if !JP
    ActorSetPictureC7(self);
#endif
    wr16(actor_in_use + self, 1);
    inc16(actor_state + self);
    ActorSetAnimation(0x014A, self);
    wr16(actor_move_routine + self, at_EnemyLeaperSideMove);
    return EnemyLeaperSideFollow();
}

/*
 * @routine C2:6A37 EnemyLeaperSideFollow
 * WHAT IT DOES: State 1: mirrors the part as the boss is and gives it the animation for the boss's picture.
 * HOW: When the byte at $89 of the boss's record is not the one seen last ($B4), it is looked up in a list of
 * four and its position picks the animation; a byte not in the list gets the fifth entry, animation 0. The
 * part goes when the boss is in state 6 or later.
 * WAITS: no.
 * Entry: nothing. Exit: true when the part may go.
 */
bool EnemyLeaperSideFollow(void)
{
    enum { BOSS_GONE = 6, PICTURES = 4 };
    u16 self = rd16(actor_now);
    u16 boss = rd16(actor_owner + self);
    u16 look;
    u8 picture;

    if (rd16(actor_state + boss) >= BOSS_GONE) {
        return true;
    }
    wr16(actor_scratch_1, rd16(actor_look + boss) & MIRRORED);
    look = (u16)(rd16(actor_look + self) & 0xFFBF);
    look |= rd16(actor_scratch_1);
    wr16(actor_look + self, look);

    picture = rd8(actor_picture_shift + 1 + boss);
    if (picture != rd8(actor_start_routine + self)) {
        u16 i = 0;

        wr8(actor_start_routine + self, picture);
        while (i < PICTURES && picture != rd8(leaper_side_pictures + i)) {
            i++;
        }
        look = rd16(leaper_side_animations + i * 2u);
        ActorSetAnimation(look, rd16(actor_now));
    }
    return false;
}

/*
 * @routine C2:6A98 EnemyLeaperSideMove
 * WHAT IT DOES: Keeps the part at its side of the boss, at his height and drawn before or behind him.
 * HOW: Each side ($B2) has an offset across and down; with the boss mirrored the one across changes its sign.
 * The place down also gets the byte at $89 of the boss's record, and one dot more when the sum with the
 * offset carries. The drawing place ($22) is the boss's plus 8 for the first side, minus 8 for the second.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EnemyLeaperSideMove(void)
{
    u16 self = rd16(actor_now);
    u16 boss = rd16(actor_owner + self);
    u16 entry = (u16)(rd16(actor_script_place + self) << 2);
    u16 place;
    bool carry = false;

    wr16(actor_scratch_1, rd16(actor_map_x + boss));
    wr16(actor_scratch_2, rd16(actor_map_y + boss));
    wr16(actor_scratch_3, rd16(actor_altitude + boss));
    wr16(actor_scratch_4, rd16(actor_screen_y + boss));
    wr16(actor_scratch_5, rd16(leaper_side_offsets + entry));
    wr16(actor_scratch_6, rd16(leaper_side_offsets + 2 + entry));
    if (rd16(actor_look + boss) & MIRRORED) {
        u16 across = rd16(actor_scratch_5);

        across ^= rd16(word_ones);
        wr16(actor_scratch_5, (u16)(across + 1));
    }

    self = rd16(actor_now);
    wr8(actor_scratch_7 + 1, 0);
    wr8(actor_scratch_7, rd8(actor_picture_shift + 1 + boss));
    place = rd16(actor_scratch_1);
    place = (u16)(place + rd16(actor_scratch_5));
    wr16(actor_map_x + self, place);
    place = rd16(actor_scratch_2);
    place = add16(place, rd16(actor_scratch_6), &carry);
    place = add16(place, rd16(actor_scratch_7), &carry);
    wr16(actor_map_y + self, place);
    wr16(actor_altitude + self, rd16(actor_scratch_3));
    wr16(actor_plane + self, rd16(actor_plane + boss));

    if (rd16(actor_script_place + self) == 0) {
        place = (u16)(rd16(actor_scratch_4) + 8);
    } else {
        place = (u16)(rd16(actor_scratch_4) - 8);
    }
    wr16(actor_screen_y + self, place);
}
