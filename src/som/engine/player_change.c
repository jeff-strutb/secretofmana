/* Which hero each player leads: changing him, joining the game and leaving it. */
#include "som.h"

enum { HERO_RECORD = 0x0200 };

/* The player's number as it stands in $E02C of his hero: 1, 2 and 4. */
static u8 player_mark(u8 player)
{
    u8 mark = (u8)(player + 1);
    return mark == 3 ? 4 : mark;
}

/*
 * @routine C0:BCF3 HeroChangeForPlayer
 * WHAT IT DOES: Gives a player the next hero whom nobody leads.
 * HOW: Tries the other two in turn, from the one after his own. The candidates and
 * his own hero are kept at $00, $02 and $04 as record offsets.
 * WAITS: for the vertical blank when a hero was changed and the status line is shown.
 * Entry: y the player, 0 to 2. Exit: nothing.
 */
void HeroChangeForPlayer(u8 y)
{
    wr8(scratch_a, 0);
    wr8(scratch_c, 0);
    wr8(scratch_e, 0);
    u8 first;
    u8 second;
    u8 own;
    u8 hero = rd8(player_hero_bits + y);
    if (hero & 1) {
        first = HI(HERO_RECORD);
        second = HI(2 * HERO_RECORD);
        own = 0;
    } else if (hero & 2) {
        first = HI(2 * HERO_RECORD);
        second = 0;
        own = HI(HERO_RECORD);
    } else {
        first = 0;
        second = HI(HERO_RECORD);
        own = HI(2 * HERO_RECORD);
    }
    wr8(scratch_b, first);
    wr8(scratch_d, second);
    wr8(scratch_f, own);

    struct r_y16_c tried = HeroTakeOver(rd16(scratch_a), y);
    if (!tried.c) {
        (void)HeroTakeOver(rd16(scratch_c), tried.y);
    }
}

/*
 * @routine C0:BD3D HeroTakeOver
 * WHAT IT DOES: Lets a player lead another hero, if that one is free and well.
 * HOW: The hero must be in play, without the ailments that take him out of hand,
 * and led by nobody. The player's bit and the hero's mark are changed, the old
 * hero is let go, and unless he was marked at $E08C his own action is started
 * anew. Then the marks in the status line are written.
 * WAITS: for the vertical blank when the status line is shown.
 * Entry: x the new hero's record, y the player, the old hero's record in $04.
 * Exit: carry set when it was done, y the player, or what starting the action left.
 */
struct r_y16_c HeroTakeOver(u16 x, u16 y)
{
    enum { OUT_OF_HAND = 0xC160 };

    u8 state = rd8(object_state + x);
    if (state == 0 || state & 0x80) {
        return (struct r_y16_c){ y, false };
    }
    if (rd16(actor_condition_now + x) & OUT_OF_HAND) {
        return (struct r_y16_c){ y, false };
    }
    u8 led = rd8(object_player + x);
    led |= rd8(object_player_waits + x);
    if (led != 0) {
        return (struct r_y16_c){ y, false };
    }

    wr16(scratch_a, x);
    u8 hero = rd8(scratch_b);
    wr8(player_hero_bits + y, hero == 0 ? 1 : hero);
    wr8(object_player + x, player_mark(LO(y)));
    wr8(object_slant + x, 0);

    u16 old = rd16(scratch_e);
    wr8(object_player + old, 0);
    u8 waited = rd8(object_player_waits + old);
    wr8(object_player_waits + old, 0);
    u16 last = 0;
    if (waited == 0) {
        struct r_a16_y16 begun = HeroStartOwnAction(0, old);
        last = begun.a;
        y = begun.y;
    }
    (void)HeroShowPlayers(last, false);
    return (struct r_y16_c){ y, true };
}

/*
 * @routine C0:BD91 HeroLetGoFirst
 * WHAT IT DOES: Lets the first hero go by himself again.
 * HOW: Names his record.
 * WAITS: no.
 * Entry: a its high byte only handed on. Exit: a and y as starting his action
 * leaves them.
 */
struct r_a16_y8 HeroLetGoFirst(u16 a)
{
    return HeroLetGo(a, 0);
}

/*
 * @routine C0:BD98 HeroLetGoSecond
 * WHAT IT DOES: Lets the second hero go by himself again.
 * HOW: Names his record.
 * WAITS: no.
 * Entry: a its high byte only handed on. Exit: a and y as starting his action
 * leaves them.
 */
struct r_a16_y8 HeroLetGoSecond(u16 a)
{
    return HeroLetGo(a, HERO_RECORD);
}

/*
 * @routine C0:BD9F HeroLetGoThird
 * WHAT IT DOES: Lets the third hero go by himself again.
 * HOW: Names his record.
 * WAITS: no.
 * Entry: a its high byte only handed on. Exit: a and y as starting his action
 * leaves them.
 */
struct r_a16_y8 HeroLetGoThird(u16 a)
{
    return HeroLetGo(a, 2 * HERO_RECORD);
}

/*
 * @routine C0:BDA4 HeroLetGo
 * WHAT IT DOES: Takes a hero from his player and starts his own action.
 * HOW: Clears the player's mark and the one that waits for him to be well again.
 * WAITS: no.
 * Entry: x the hero's record, a its high byte only handed on. Exit: a and y as
 * starting his action leaves them.
 */
struct r_a16_y8 HeroLetGo(u16 a, u16 x)
{
    wr8(object_player + x, 0);
    wr8(object_player_waits + x, 0);
    struct r_a16_y16 begun = HeroStartOwnAction(a, x);
    return (struct r_a16_y8){ begun.a, LO(begun.y) };
}

/*
 * @routine C0:BDB0 HeroStartOwnAction
 * WHAT IT DOES: Starts what a hero does when nobody leads him.
 * HOW: The number at $E180 of his record goes to the program that runs the actors.
 * WAITS: no.
 * Entry: x the hero's record, a its high byte only handed on. Exit: a and y as the
 * call leaves them.
 */
struct r_a16_y16 HeroStartOwnAction(u16 a, u16 x)
{
    return ActorDoorScriptStart(W(HI(a), rd8(object_body_kind + x)), x);
}

/*
 * @routine C0:BDBB PartyJoinOrLeaveFar
 * WHAT IT DOES: Lets a player join or leave, for code in other banks.
 * HOW: A near call with the data bank set to 0.
 * WAITS: as the near routine.
 * Entry: as the near routine. Exit: as the near routine.
 */
struct r_a16_y8_v PartyJoinOrLeaveFar(u16 a, u8 x, u8 y, bool v)
{
    return PartyJoinOrLeave(a, x, y, v);
}

/*
 * @routine C0:BDC5 PartyJoinOrLeave
 * WHAT IT DOES: The start button of one player: he joins the game, or leaves it.
 * HOW: Nothing while bit 7 of his byte at $D9 is set.
 * WAITS: for the vertical blank when the status line is shown.
 * Entry: x the player, 0 to 2; a (its high byte), y and overflow only handed on.
 * Exit: a (its high byte), y and overflow as the last step left them.
 */
struct r_a16_y8_v PartyJoinOrLeave(u16 a, u8 x, u8 y, bool v)
{
    u8 hero = rd8(DP(player_hero_bits, x));
    a = W(HI(a), hero);
    if (hero & 0x80) {
        PartyJoinRefused();
        return (struct r_a16_y8_v){ a, y, v };
    }
    return PartyJoinOrLeaveAndShow(a, x, y, hero == 0, v);
}

/*
 * @routine C0:BDC9 PartyJoinRefused
 * WHAT IT DOES: Nothing: the way out when a player can not join or leave.
 * HOW: Returns at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void PartyJoinRefused(void)
{
}

/*
 * @routine C0:BDCA PartyJoinOrLeaveAndShow
 * WHAT IT DOES: Lets a player join or leave and writes the marks in the status line.
 * HOW: Two calls.
 * WAITS: for the vertical blank when the status line is shown.
 * Entry: a the player's byte at $D9, x the player, z set when that byte is 0; y and
 * overflow only handed on. Exit: a (its high byte), y and overflow as the calls
 * leave them.
 */
struct r_a16_y8_v PartyJoinOrLeaveAndShow(u16 a, u8 x, u8 y, bool z, bool v)
{
    struct r_a16_y8 done = PartyJoinOrLeaveStep(a, x, y, z);
    struct r_a16_v shown = HeroShowPlayers(done.a, v);
    return (struct r_a16_y8_v){ shown.a, done.y, shown.v };
}

/* Does one of the two other players lead a hero? */
static bool another_plays(u8 player)
{
    if (player == 0) {
        return rd8(player_hero_bits + 1) != 0 || rd8(player_hero_bits + 2) != 0;
    }
    if (player == 1) {
        return rd8(player_hero_bits) != 0 || rd8(player_hero_bits + 2) != 0;
    }
    return rd8(player_hero_bits) != 0 || rd8(player_hero_bits + 1) != 0;
}

enum { NOBODY = 0xFF };

/* The first hero who is free and well, or at least free, as the high byte of his
   record's offset. `last` gets what the search leaves when there is none. */
static u8 find_free_hero(u16 *last)
{
    for (u8 hero = 0; hero <= 4; hero += 2) {
        if (!PartyCanLeadAlone(hero)) {
            return hero;
        }
    }
    for (u8 hero = 0; hero <= 4; hero += 2) {
        struct r_a16_c looked = PartyCanLeadAiling(hero);
        *last = looked.a;
        if (!looked.c) {
            return hero;
        }
    }
    return NOBODY;
}

static struct r_a16_y8 join(u8 player)
{
    enum { ILL_LOW = 0x60, ILL_HIGH = 0x41 };

    wr8(scratch_a, player_mark(player));
    u16 last = 0;
    u8 hero = find_free_hero(&last);
    if (hero == NOBODY) {
        return (struct r_a16_y8){ last, 0 };
    }
    wr8(DP(player_hero_bits, player), hero == 0 ? 1 : hero);
    wr8(DP(pads_pressed, player), 0);

    u16 record = W(hero, 0);
    bool ill = rd8(actor_condition_now + 1 + record) & ILL_HIGH;
    if (!ill) {
        ill = rd8(actor_condition_now + record) & ILL_LOW;
    }
    u8 mark = rd8(scratch_a);
    if (ill) {
        wr8(object_player_waits + record, mark);
    } else {
        wr8(object_player + record, mark);
        wr8(object_slant + record, 0);
    }
    return (struct r_a16_y8){ W(hero, mark), 0 };
}

/*
 * @routine C0:BDD0 PartyJoinOrLeaveStep
 * WHAT IT DOES: Lets a player leave the game when he leads a hero and somebody else
 * plays too, or join it when a hero is free.
 * HOW: Leaving: a hero who is busy ($E01C, $E060) can not be left. Here is an
 * original bug: for the third hero the record looked at is the one at $E800, which
 * is none of a hero, so he is as a rule not held back. The last player can not
 * leave. Joining: the first hero who is free and well is taken, else the first one
 * who is free; one with certain ailments is only marked at $E08C and waits.
 * WAITS: no.
 * Entry: a the player's byte at $D9, x the player, z set when it is 0; y only handed
 * on. Exit: a (its high byte) and y as the last step left them.
 */
struct r_a16_y8 PartyJoinOrLeaveStep(u16 a, u8 x, u8 y, bool z)
{
    if (!z) {
        wr8(scratch_a, x);
        u8 hero = (u8)(LO(a) - 1);
        if (hero == 3) {
            hero = 4;
        }
        hero = (u8)(hero << 1);
        u16 record = W(hero, 0);
        u8 busy = rd8(object_deed + record);
        busy |= rd8(object_effect + record);
        a = W(hero, busy);
        if (busy != 0) {
            PartyJoinRefused();
            return (struct r_a16_y8){ a, y };
        }
        x = rd8(scratch_a);
    }

    u8 led = rd8(DP(player_hero_bits, x));
    if (led == 0) {
        return join(x);
    }
    if (!another_plays(x)) {
        PartyJoinRefused();
        return (struct r_a16_y8){ W(HI(a), 0), led };
    }
    wr8(DP(player_hero_bits, x), 0);
    if (led & 1) {
        return HeroLetGoFirst(a);
    }
    if (led & 2) {
        return HeroLetGoSecond(a);
    }
    return HeroLetGoThird(a);
}

/*
 * @routine C0:BF38 HeroShowPlayers
 * WHAT IT DOES: Writes for each hero in the status line which player leads him.
 * HOW: Nothing while $CF00 is 0. Waits until the interrupt has taken bit 1 of $EC
 * and then writes to video memory. The high byte of the place is only set for the
 * first of the three; if the first lay in the first $21 words of its page, the
 * others would come out a page too low.
 * WAITS: for the vertical blank, when $CF00 is set.
 * Entry: a its high byte and overflow only handed on. Exit: both as the last step
 * left them.
 */
struct r_a16_v HeroShowPlayers(u16 a, bool v)
{
    enum { BLANK_ASKED = 0x02, STATUS_PAGE = 0x5B };

    if (rd8(event_flags) == 0) {
        return (struct r_a16_v){ W(HI(a), 0), v };
    }
    wr8(blank_wanted, BLANK_ASKED);
    u8 marks;
    do {
        marks = rd8(blank_wanted);
    } while (marks & BLANK_ASKED);
    struct r_a16_v shown = { W(STATUS_PAGE, 0), marks & 0x40 };

    wr8(VMAIN, 0);
    shown.a = W(HI(shown.a), rd8(status_line_place));
    if (LO(shown.a) != 0) {
        shown = HeroShowPlayer(shown.a, 0);
    }
    shown.a = W(HI(shown.a), rd8(recharge_tiles + 21));
    if (LO(shown.a) != 0) {
        shown = HeroShowPlayer(shown.a, HERO_RECORD);
    }
    shown.a = W(HI(shown.a), rd8(recharge_tiles + 37));
    if (LO(shown.a) != 0) {
        shown = HeroShowPlayer(shown.a, 2 * HERO_RECORD);
    }
    return shown;
}

/*
 * @routine C0:BF73 HeroShowPlayer
 * WHAT IT DOES: Writes the mark of the player who leads a hero.
 * HOW: The place is a row and a column before the hero's hit points. Tiles $21 to
 * $23 are the three players, $16 is the frame's own. A hero who waits for his
 * player at $E08C has the mark too.
 * WAITS: no; the caller has waited for the blank.
 * Entry: a the place of the hit points in video memory, x the hero's record. Exit:
 * a the high byte of the place, overflow from the subtraction.
 */
struct r_a16_v HeroShowPlayer(u16 a, u16 x)
{
    enum { ROW_AND_ONE = 0x21, FRAME = 0x16, FIRST_PLAYER = 0x21, SECOND_PLAYER = 0x22, THIRD_PLAYER = 0x23 };

    u16 place = (u16)(a - ROW_AND_ONE);
    bool v = (a ^ ROW_AND_ONE) & (a ^ place) & 0x8000;
    wr16(VMADDL, place);
    u8 mark = rd8(object_player + x);
    if (mark == 0) {
        mark = rd8(object_player_waits + x);
    }
    u8 tile = FRAME;
    if (mark & 1) {
        tile = FIRST_PLAYER;
    } else if (mark & 2) {
        tile = SECOND_PLAYER;
    } else if (mark != 0) {
        tile = THIRD_PLAYER;
    }
    wr8(VMDATAL, tile);
    return (struct r_a16_v){ W(HI(place), tile), v };
}
