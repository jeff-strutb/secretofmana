/* The queue of one-line messages shown over the field: twelve places of 30 bytes
   at $7E:FE00, and the small writers that fill them.
   Of a place, byte 0 is how long the line stays (0: empty), text starts at byte
   1; an ailment's line keeps the actor's record at 16 and its status word at 18. */
#include "som.h"

enum {
    PLACES = 12,
    PLACE_SIZE = 30,
    TIME_NORMAL = VER(0x60, 0x40),
    DIGIT_ZERO = VER(0xB5, 0x80),
    DIGIT_PAGE = 0x60, /* Japanese text: the next byte is from the page with the digits */
    TEXT_BANK = 0xC0
};

/*
 * @routine C0:57C9 TextQueueShowNext
 * WHAT IT DOES: Shows the next message of the queue when the last one has had
 * its time, and takes the message window away when the queue is empty.
 * HOW: Leaves at once while the text program is busy or the wait counter runs.
 * Then the place to be read next is looked at. A message waiting while no
 * window is open first opens one. Else the line is copied behind the queue, to
 * $7E:FF69, from where the text program reads it. A line about an ailment (top
 * bit of its time) that is not the first since the window opened is dropped,
 * by an end mark at its start, if the actor no longer has the ailment. The more
 * messages wait, the shorter the time of each.
 * WAITS: no.
 * Entry: a register that is handed on. Exit: the place's offset or the text's
 * address, low byte.
 */
u8 TextQueueShowNext(u16 y)
{
    enum { LINE_COPY = 0xFF69, WINDOW_OPEN = 0x20, TEXT_RUNS = 0x01, ABOUT_AILMENT = 0x80 };

    wr8(text_caller, 1);
    y = TextDoorMessageFrame((u8)y).y;
    (void)StatusRandom();
    if (rd8(rules_flags) & 0x80) {
        return (u8)y;
    }
    if (rd8(text_status) & TEXT_RUNS) {
        return (u8)y;
    }
    if (rd8(message_wait) != 0) {
        dec8(message_wait);
        return (u8)y;
    }

    wr8(WRMPYA, rd8(message_first));
    wr8(WRMPYB, PLACE_SIZE);
    u16 place = rd16(RDMPYL);
    if (rd8(message_queue + place) == 0) {
        if (rd8(text_send_wanted) & WINDOW_OPEN) {
            return TextQueueCloseWindow();
        }
        return (u8)place;
    }
    if (!(rd8(text_send_wanted) & WINDOW_OPEN)) {
        return TextQueueOpenWindow();
    }

    inc8(message_first);
    if (rd8(message_first) == PLACES) {
        wr8(message_first, 0);
    }
    if (rd8(message_queue + place) & ABOUT_AILMENT) {
        wr8(message_queue + place, TIME_NORMAL);
        if (rd8(message_shown) != 0) {
            u16 actor = rd16(message_queue + 16 + place);
            u16 ailments = rd16(message_queue + 18 + place);
            if ((ailments & rd16(actor_condition_now + actor)) == 0) {
                wr8(message_queue + 1 + place, 0);
            }
        }
    }
    inc8(message_shown);

    wr8(text_bank, 0x7E);
    wr16(text_pointer, LINE_COPY);
    wr8(rules_scratch, PLACE_SIZE);
    u16 at = 0;
    do {
        wr8(AT(0x7E, LINE_COPY + at), rd8(message_queue + 1 + place + at));
        at++;
    } while (dec8(rules_scratch) != 0);

    dec8(message_count);
    wr8(WRMPYA, (u8)(rd8(message_count) << 3) ^ 0xFF);
    wr8(WRMPYB, rd8(message_queue + place));
    wr8(message_wait, rd8(RDMPYH));
    wr8(message_queue + place, 0);
    return (u8)place;
}

/*
 * @routine C0:5A7F TextQueueStayShort
 * WHAT IT DOES: Gives the message just begun half the usual time.
 * HOW: Writes the byte before the text.
 * WAITS: no.
 * Entry: where the text starts. Exit: the same.
 */
u16 TextQueueStayShort(u16 at)
{
    wr8(message_queue + (u16)(at - 1), 0x30);
    return at;
}

/*
 * @routine C0:5BEA TextQueueOpenWindow
 * WHAT IT DOES: Has the text program open the message window.
 * HOW: Points it at a small script in ROM and starts the count of lines shown
 * in this window.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, low byte.
 */
u8 TextQueueOpenWindow(void)
{
    enum { SCRIPT_OPEN = VER(0x637D, 0x63FA) };

    wr16(text_pointer, SCRIPT_OPEN);
    wr8(text_bank, TEXT_BANK);
    wr8(message_shown, 0);
    return LO(SCRIPT_OPEN);
}

/*
 * @routine C0:5BF8 TextQueueCloseWindow
 * WHAT IT DOES: Has the text program close the message window.
 * HOW: Points it at a small script in ROM and sets the number of waiting
 * messages to none.
 * WAITS: no.
 * Entry: nothing. Exit: the script's address, low byte.
 */
u8 TextQueueCloseWindow(void)
{
    enum { SCRIPT_CLOSE = VER(0x637F, 0x63FC) };

    wr16(text_pointer, SCRIPT_CLOSE);
    wr8(text_bank, TEXT_BANK);
    wr8(message_count, 0);
    return LO(SCRIPT_CLOSE);
}

/*
 * @routine C0:5C06 TextPutActorName
 * WHAT IT DOES: Puts an actor's name into a message.
 * HOW: As a code and a number, which the text program turns into the name: $54
 * and the number, or $57 and the number less $80 for those marked by the top
 * bit of $E1FB.
 * WAITS: no.
 * Entry: the record's offset and where to write. Exit: where the text goes on.
 */
u16 TextPutActorName(u16 actor, u16 at)
{
    enum { NAME_ENEMY = 0x54, NAME_HERO = 0x57 };

    if (rd8(actor_marks + actor) & 0x80) {
        wr8(message_queue + at, NAME_HERO);
        at++;
        wr8(message_queue + at, (u8)(rd8(actor_name + actor) - 0x80));
    } else {
        wr8(message_queue + at, NAME_ENEMY);
        at++;
        wr8(message_queue + at, rd8(actor_name + actor));
    }
    return (u16)(at + 1);
}

/*
 * @routine C0:5C2A TextPutFixed
 * WHAT IT DOES: Copies a piece of fixed text from ROM into a message.
 * HOW: Byte by byte up to a zero, which is not copied.
 * WAITS: no.
 * Entry: the text's address in bank C0 and where to write. Exit: the zero's
 * address, low byte, and where the text goes on.
 */
struct r_x8_y16 TextPutFixed(u16 text, u16 at)
{
    for (;;) {
        u8 letter = rd8(rules_data_bank + text);
        if (letter == 0) {
            return (struct r_x8_y16){ (u8)text, at };
        }
        wr8(message_queue + at, letter);
        at++;
        text++;
    }
}

/*
 * @routine C0:5C38 TextPutTwoDigits
 * WHAT IT DOES: Writes a number of up to two digits into a message.
 * HOW: Counts tens and ones by subtracting; a leading zero is left out. The
 * Japanese text has a page byte before each digit.
 * WAITS: no.
 * Entry: the number and where to write. Exit: where the text goes on.
 */
u16 TextPutTwoDigits(u8 number, u16 at)
{
    wr8(rules_new_conditions, number);
    wr8(rules_scratch, 0);
    wr8(rules_scratch_second, 0);
    for (;;) {
        number = (u8)(number - 10);
        if (number & 0x80) {
            break;
        }
        inc8(rules_scratch);
    }
    number = (u8)(number + 10);
    for (;;) {
        number--;
        if (number & 0x80) {
            break;
        }
        inc8(rules_scratch_second);
    }

    u8 digit = (u8)(rd8(rules_scratch) + DIGIT_ZERO);
    if (digit != DIGIT_ZERO) {
        wr8(rules_scratch, digit);
#if JP
        wr8(message_queue + at, DIGIT_PAGE);
        at++;
#endif
        wr8(message_queue + at, rd8(rules_scratch));
        at++;
    }
#if JP
    wr8(message_queue + at, DIGIT_PAGE);
    at++;
#endif
    wr8(message_queue + at, (u8)(rd8(rules_scratch_second) + DIGIT_ZERO));
    return (u16)(at + 1);
}

/*
 * @routine C0:5C6C TextPutNumber
 * WHAT IT DOES: Writes a number of up to five digits into a message.
 * HOW: Takes away 10000, 1000, 100, 10 and 1, from a table in ROM, as often as
 * the result stays positive, and counts in digit codes; then writes them from
 * the first that is not zero on, the last one always. The Japanese text has a
 * page byte before each digit. Made for numbers below 32768.
 * WAITS: no.
 * Entry: where to write; the number at $03D0. Exit: only the high byte of the
 * word means anything, that of what was left over; where the text goes on.
 */
struct r_a16_y16 TextPutNumber(u16 at)
{
    enum { DIGITS = 5, PLACE_VALUES = VER(0x5CC5, 0x5E8B) };

    wr8(rules_table_bank, TEXT_BANK);
    wr16(rules_seed, 0);
    wr16(rules_count_or_limit, DIGITS);
    u16 left;
    u16 digit = 0;
    do {
        u32 table = rd24(rules_seed);
        wr16(rules_new_conditions, rd16(table + PLACE_VALUES + digit * 2u));
        wr16(DP(rules_scratch, digit), DIGIT_ZERO);
        left = rd16(rules_sum);
        for (;;) {
            left = (u16)(left - rd16(rules_new_conditions));
            if (left & 0x8000) {
                break;
            }
            inc16(DP(rules_scratch, digit));
        }
        left = (u16)(left + rd16(rules_new_conditions));
        wr16(rules_sum, left);
        digit++;
    } while (dec16(rules_count_or_limit) != 0);

    wr8(rules_count, DIGITS - 1);
    digit = 0;
    while (rd8(DP(rules_scratch, digit)) == DIGIT_ZERO) {
        digit++;
        if (dec8(rules_count) == 0) {
            break;
        }
    }
    inc8(rules_count);

    u8 code;
    do {
#if JP
        wr8(message_queue + at, DIGIT_PAGE);
        at++;
#endif
        code = rd8(DP(rules_scratch, digit));
        wr8(message_queue + at, code);
        at++;
        digit++;
    } while (dec8(rules_count) != 0);
    return (struct r_a16_y16){ W(HI(left), code), at };
}

/*
 * @routine C0:5CCF TextQueueAddLast
 * WHAT IT DOES: Begins a message at the end of the queue.
 * HOW: Clears the next free place, gives it the usual time and counts it. With
 * twelve messages already waiting the original loads the last place's offset
 * but then goes on as always, so the oldest message is written over.
 * WAITS: no.
 * Entry: nothing. Exit: only the high byte of the word means anything; where
 * the text starts.
 */
struct r_a16_y16 TextQueueAddLast(void)
{
    (void)rd8(message_count);
    wr8(WRMPYA, rd8(message_last));
    wr8(WRMPYB, PLACE_SIZE);
    u16 place = rd16(RDMPYL);
    u16 cleared = TextQueueClearPlace(place);
    wr8(message_queue + place, TIME_NORMAL);
    inc8(message_count);
    inc8(message_last);
    u8 next = rd8(message_last);
    if (next == PLACES) {
        next = 0;
        wr8(message_last, 0);
    }
    return (struct r_a16_y16){ W(HI(cleared), next), (u16)(place + 1) };
}

/*
 * @routine C0:5D08 TextQueueAddFirst
 * WHAT IT DOES: Begins a message that is shown before all those waiting.
 * HOW: Takes the place before the one to be read next, clears it, gives it the
 * usual time and counts it.
 * WAITS: no.
 * Entry: nothing. Exit: only the high byte of the word means anything; where
 * the text starts.
 */
struct r_a16_y16 TextQueueAddFirst(void)
{
    u8 number = (u8)(rd8(message_first) - 1);
    if (number & 0x80) {
        number = PLACES - 1;
    }
    wr8(message_first, number);
    wr8(WRMPYA, number);
    wr8(WRMPYB, PLACE_SIZE);
    u16 place = rd16(RDMPYL);
    u16 cleared = TextQueueClearPlace(place);
    wr8(message_queue + place, TIME_NORMAL);
    inc8(message_count);
    return (struct r_a16_y16){ W(HI(cleared), TIME_NORMAL), (u16)(place + 1) };
}

/*
 * @routine C0:5D33 TextQueueClearPlace
 * WHAT IT DOES: Fills one place of the queue with zeros.
 * HOW: 15 words.
 * WAITS: no.
 * Entry: the place's offset. Exit: 0.
 */
u16 TextQueueClearPlace(u16 place)
{
    for (u16 at = 0; at < PLACE_SIZE; at += 2) {
        wr16(message_queue + (u16)(place + at), 0);
    }
    return 0;
}

/*
 * @routine C0:5D46 TextQueueReset
 * WHAT IT DOES: Empties the message queue and settles the three characters'
 * records, as after a fight or on a change of place.
 * HOW: Zeros 512 bytes from $7E:FE00. For each character, last first: forgets
 * damage and healing still to come, clears status bits 0, 1, 4 and 11, and has
 * the sprite set up anew if the character is not in play or has one of the
 * ailments in $4160. Then the queue's counters and the text program are reset.
 * WAITS: no.
 * Entry: nothing. Exit: a register the last call left, or 0.
 */
u16 TextQueueReset(void)
{
    enum { LAST_MEMBER = 0x0400, STATUS_KEPT = 0xF7EC, SHOWN_BY_SPRITE = 0x4160 };

    for (u16 at = 0; at < 0x200; at += 2) {
        wr16(message_queue + at, 0);
    }

    u16 left = 0;
    wr16(rules_seed, LAST_MEMBER);
    do {
        u16 member = rd16(rules_seed);
        wr16(actor_damage + member, 0);
        wr16(actor_healing + member, 0);
        wr16(actor_magic_loss + member, 0);
        u16 status = rd16(actor_condition_now + member) & STATUS_KEPT;
        wr16(actor_condition_now + member, status);
        wr8(menu_actor_hit_by + member, 0);
        bool renew = rd8(object_player + member) == 0;
        if (!renew) {
            status = rd16(actor_condition_now + member);
            renew = (status & SHOWN_BY_SPRITE) != 0;
        }
        if (renew) {
            left = ActorDoorScriptInterrupt(W(HI(status), 1), member).y;
        }
        dec8(rules_seed + 1);
    } while (!(dec8(rules_seed + 1) & 0x80));

    wr8(message_wait, 0);
    wr8(message_count, 0);
    wr8(message_first, 0);
    wr8(message_last, 0);
    wr8(message_shown, 0);
    TextDoorClearAll();
    return left;
}
