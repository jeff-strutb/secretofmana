/* Reading a line of text: the bytes of a string become the characters of one line. */
#include "som.h"

enum {
    STATE_LINE_FULL = 0x01,             /* bits of text_state */
    STATE_INSERTED = 0x08,              /* reading a name put into the text */
    STATE_STOP = 0x80,

    COUNT_TEXT_ENDED = 0x80,            /* set in the line's character count */

    BYTE_PAGE_END = 0x7F,
    CODE_FIRST = 0x53,                  /* $53 to $5C: names, columns, choices */
    CODE_COUNT = 10,
    CODE_ENEMY = 1, CODE_THING, CODE_SPELL, CODE_PERSON,
    CODE_INSERTS_END = 5,               /* the codes below it put a string into the text */

    BANK_NAMES = 0xCA,
    BANK_RAM = 0x7E
};

/* One byte of the text, through the data bank. */
static u8 text_byte(u8 bank, u16 at)
{
    return rd8(((u32)bank << 16) + at);
}

/* A text code: its routine, with the place in the line kept for it. The four
   that insert a name leave the data bank where the name lies. */
static u16 run_code(u8 code, u16 y, u16 *column, u8 *bank)
{
    if (code < CODE_INSERTS_END) {
        set8(text_state, STATE_INSERTED);
    }
    wr16(menu_scratch, *column);
    y = TextCodeTable((u16)(code * 2), y, *bank);
    *column = rd16(menu_scratch);
    if (code >= CODE_ENEMY && code <= CODE_SPELL) {
        *bank = BANK_NAMES;
    } else if (code == CODE_PERSON) {
        *bank = BANK_RAM;
    }
    return y;
}

/* The end of an inserted name: back to the text behind the code. */
static u16 leave_inserted(u8 state, u8 *bank)
{
    wr8(text_state, (u8)(state & ~STATE_INSERTED));
    *bank = rd8(text_bank_kept);
    wr8(text_bank, *bank);
    u16 y = (u16)(rd16(text_return_or_colour) + 1);
    wr16(text_pointer, y);
    return y;
}

#if JP
/*
 * @routine_jp C0:199F TextReadLineKana
 * WHAT IT DOES: Reads text from where it stands until a line is full, the text
 * ends, or a page code comes, and leaves the line as characters ready to be drawn.
 * HOW: The line's 16 places are words, the character and its page of the font.
 * Bytes from $80 are single kana. $5F to $67 say that the next 1 to 8 bytes are
 * of page 1, $68 to $7E that the next 1 to 4 are of a page up to 7. $7F ends
 * the text. $53 to $5C are codes with a routine each; any other low byte ends
 * an inserted name, or stops the reading and is left for the window's program.
 * TextPutChar returns past this routine when the line is full.
 * WAITS: no.
 * Entry: the text pointer at text_pointer. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 TextReadLineKana(void)
{
    u16 x = 0;
    wr16(menu_scratch, 16);
    do {
        wr16(text_line_buffer + x, 0x00FF);
        x += 2;
    } while (dec16(menu_scratch) != 0);
    u8 width = rd8(window_line_chars);
    u8 used = rd8(text_line_shown);
    wr8(text_places_left, (u8)(width - used));
    wr8(text_line_count, 0);
    u8 bank = rd8(text_bank);
    u16 y = rd16(text_pointer);
    x = 0;

    for (;;) {
        if (rd8(text_state) & STATE_STOP) {
            return (struct r_a16_y8){ TextMarkEnd(y), (u8)y };
        }
        u8 c = text_byte(bank, y);
        y++;
        if (c == BYTE_PAGE_END) {
            return (struct r_a16_y8){ TextMarkEnd(y), (u8)y };
        }
        if (c >= 0x5F) {
            struct r_a16_x16_y16_drop r;
            if (c >= 0x80) {
                r = TextPutSingle(c, x, y);
            } else if (c < 0x68) {
                wr8(text_page_run, (u8)((c & 7) + 1));
                wr8(text_font_page, 1);
                r = TextPutRun(1, x, y, bank);
            } else {
                wr8(text_font_page, (c & 0x1C) >> 2);
                wr8(text_page_run, (u8)((c & 3) + 1));
                r = TextPutRun(c, x, y, bank);
            }
            x = r.x;
            y = r.y;
            if (r.drop) {
                return (struct r_a16_y8){ r.a, (u8)y };
            }
            if (c >= 0x80 && rd8(text_page_run) == 0) {
                wr8(text_font_page, 0);
                wr8(text_page_run, 1);
            }
            continue;
        }
        set8(menu_state, 0x01);
        if (c >= CODE_FIRST && c < CODE_FIRST + CODE_COUNT) {
            y = run_code((u8)(c - CODE_FIRST), y, &x, &bank);
            continue;
        }
        u8 state = rd8(text_state);
        if (!(state & STATE_INSERTED)) {
            y--;
            return (struct r_a16_y8){ TextKeepPointer(y), (u8)y };
        }
        y = leave_inserted(state, &bank);
    }
}
#endif

#if !JP
/*
 * @routine C0:16B8 TextReadLine
 * WHAT IT DOES: Reads text from where it stands until a line is full, the text
 * ends, or a page code comes, and leaves the line as characters ready to be drawn.
 * HOW: The line starts as 33 blanks. $80 to $D2 are characters. $5F to $7E and
 * $D3 to $FF stand for two characters each, from a table of pairs. $7F ends the
 * text. $53 to $5C are codes with a routine each; any other low byte ends an
 * inserted name, or stops the reading and is left for the window's program.
 * TextPutChar returns past this routine when the line is full.
 * WAITS: no.
 * Entry: the text pointer at text_pointer. Exit: the high byte of A, and Y.
 */
struct r_a16_y8 TextReadLine(u16 a)
{
    (void)a;
    for (u16 i = 0; i < 0x21; i++) {
        wr8(text_line_buffer + i, 0x80);
    }
    u8 width = rd8(window_line_chars);
    u8 used = rd8(text_line_shown);
    wr8(text_places_left, (u8)(width - used));
    wr8(text_line_count, 0);
    u8 bank = rd8(text_bank);
    u16 y = rd16(text_pointer);
    u16 x = 0;

    for (;;) {
        if (rd8(text_state) & STATE_STOP) {
            return (struct r_a16_y8){ TextMarkEnd(y), (u8)y };
        }
        u8 c = text_byte(bank, y);
        y++;
        if (c == BYTE_PAGE_END) {
            return (struct r_a16_y8){ TextMarkEnd(y), (u8)y };
        }
        if (c >= 0x5F) {
            u16 put = c;
            struct r_a16_x16_y16_drop r;
            if (c < 0x80 || c >= 0xD3) {
                u16 pair = (u16)((c < 0x80 ? c - 0x60 : c - 0xC3) * 2);
                put = rd16(letter_pairs + pair);
                wr16(menu_scratch, put);
                r = TextPutChar(put, x, y);
                x = r.x;
                y = r.y;
                if (r.drop) {
                    return (struct r_a16_y8){ r.a, (u8)y };
                }
                put = W(HI(r.a), rd8(menu_scratch + 1));
            }
            r = TextPutChar(put, x, y);
            x = r.x;
            y = r.y;
            if (r.drop) {
                return (struct r_a16_y8){ r.a, (u8)y };
            }
            continue;
        }
        set8(menu_state, 0x01);
        if (c >= CODE_FIRST && c < CODE_FIRST + CODE_COUNT) {
            y = run_code((u8)(c - CODE_FIRST), y, &x, &bank);
            continue;
        }
        u8 state = rd8(text_state);
        if (!(state & STATE_INSERTED)) {
            y--;
            return (struct r_a16_y8){ TextKeepPointer(y), (u8)y };
        }
        y = leave_inserted(state, &bank);
    }
}
#endif

/*
 * @routine C0:179E TextLineFull
 * WHAT IT DOES: Closes a line that has no place left.
 * HOW: Pulls the return address into the reader, so that the reader's caller goes
 * on next. In the Japanese version a routine lies between, and two are pulled.
 * When no characters of a chosen font page are still to come, the page goes back
 * to the plain one and the line is marked as the text's last.
 * WAITS: no.
 * Entry: Y the text pointer; s1 and s2 the return addresses it pulls. Exit: the
 * text pointer in A, and what was pulled in X.
 */
struct r_a16_x16 TextLineFull(u16 y, u16 s1, u16 s2)
{
#if JP
    u16 pulled = s2;
    (void)s1;
#else
    u16 pulled = s1;
    (void)s2;
#endif
    if (rd8(text_page_run) != 0) {
        return (struct r_a16_x16){ TextKeepPointer(y), pulled };
    }
    wr8(text_font_page, 0);
    wr8(text_page_run, 1);
    return (struct r_a16_x16){ TextMarkEnd(y), pulled };
}

/*
 * @routine C0:17B0 TextMarkEnd
 * WHAT IT DOES: Marks the line as closed by the text, then puts the text pointer away.
 * HOW: Sets the top bit of the line's character count.
 * WAITS: no.
 * Entry: Y the text pointer. Exit: the text pointer in A.
 */
u16 TextMarkEnd(u16 y)
{
    set8(text_line_count, COUNT_TEXT_ENDED);
    return TextKeepPointer(y);
}

/*
 * @routine C0:17BA TextKeepPointer
 * WHAT IT DOES: Puts the text pointer away for the next line and starts counting
 * the characters shown of this one.
 * HOW: The data bank its jumpers pushed, that of work RAM, is pulled first, so the
 * count cleared is the one in work RAM.
 * WAITS: no.
 * Entry: Y the text pointer. Exit: the text pointer in A.
 */
u16 TextKeepPointer(u16 y)
{
    wr16(text_pointer, y);
    wr8(text_shown_count, 0);
    return y;
}

#if JP
/*
 * @routine_jp C0:1ACA TextPutRun
 * WHAT IT DOES: Puts a run of characters of one font page into the line.
 * HOW: text_page_run has how many are left and TextPutChar counts it down; then the
 * page goes back to the plain one. When the line fills up on the way,
 * TextPutChar returns past this routine and the reader too, and what is left of
 * the run waits for the next line.
 * WAITS: no.
 * Entry: X the place in the line, Y the text pointer, db the text's bank. Exit:
 * both moved on, and the high byte of A; drop when the line was closed.
 */
struct r_a16_x16_y16_drop TextPutRun(u16 a, u16 x, u16 y, u8 db)
{
    do {
        u8 c = rd8(AT(db, y));
        y++;
        struct r_a16_x16_y16_drop r = TextPutChar(W(HI(a), c), x, y);
        a = r.a;
        x = r.x;
        y = r.y;
        if (r.drop) {
            return r;
        }
    } while (rd8(text_page_run) != 0);
    wr8(text_font_page, 0);
    wr8(text_page_run, 1);
    return (struct r_a16_x16_y16_drop){ W(HI(a), 1), x, y, false };
}

/*
 * @routine_jp C0:1AE3 TextPutSingle
 * WHAT IT DOES: Puts one character into the line.
 * HOW: A call of TextPutChar, so that a full line pulls as many return addresses
 * here as in a run, and returns past this routine and the reader too.
 * WAITS: no.
 * Entry: A the character, X the place in the line, Y the text pointer. Exit: the
 * same as TextPutChar.
 */
struct r_a16_x16_y16_drop TextPutSingle(u16 a, u16 x, u16 y)
{
    return TextPutChar(a, x, y);
}
#endif

/*
 * @routine C0:17C7 TextPutChar
 * WHAT IT DOES: Puts one character into the line; when that was the last place,
 * closes the line.
 * HOW: The Japanese line has the font page beside each character and counts the
 * run of that page down. A full line in the middle of an inserted name drops the
 * rest of the name: the text goes on behind the code.
 * WAITS: no.
 * Entry: A the character, X the place in the line, Y the text pointer. Exit: X
 * moved on, Y the text pointer, the high byte of A; drop when the line was closed.
 */
struct r_a16_x16_y16_drop TextPutChar(u16 a, u16 x, u16 y)
{
    wr8(text_line_buffer + x, LO(a));
    x++;
#if JP
    u8 page = rd8(text_font_page);
    wr8(text_line_buffer + x, page);
    x++;
    dec8(text_page_run);
#endif
    inc8(text_line_count);
    u8 places = rd8(text_places_left);
    dec8(text_places_left);
    if (places != 1) {
        return (struct r_a16_x16_y16_drop){ W(HI(a), places - 1), x, y, false };
    }
    u8 state = rd8(text_state);
    if (state & STATE_INSERTED) {
        wr8(text_state, (u8)((state | STATE_LINE_FULL) & ~STATE_INSERTED));
        y = (u16)(rd16(text_return_or_colour) + 1);
        wr8(text_bank, rd8(text_bank_kept));
    }
    struct r_a16_x16 r = TextLineFull(y, 0, 0);
    return (struct r_a16_x16_y16_drop){ r.a, r.x, y, true };
}
