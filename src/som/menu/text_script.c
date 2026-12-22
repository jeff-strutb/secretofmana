/* Running the text script: one order or letter a frame, and the change to the money window and back. */
#include "som.h"

/* The three windows; each has its own place and size. */
enum { WINDOW_TALK, WINDOW_MESSAGE, WINDOW_MONEY };
enum {
    FLIGHT_SCREEN = 7,          /* the background mode of the flight over the world */
    OP_OPEN = 0x50, OP_CLOSE = 0x51, OP_LETTERS = 0x53, OP_FIRST_LETTER = 0x60,
    OP_CHOICE = 0x7D,
    TEXT_BUSY = 0x01,           /* in the flags at $1D04: the text is still running */
    TEXT_KEPT = 0x80,           /* the same: the text pointer was put aside */
    MONEY_SHOWN = 0x01          /* in $A187: the money window is open */
};

/*
 * @routine C0:0113 TextMessageFrame
 * WHAT IT DOES: One frame of the text in the message window, the two lines at the top of the screen.
 * HOW: Chooses the message window, unless the money window has the turn, and runs the script.
 * WAITS: no.
 * Entry: Y, handed through. Exit: A (its high byte) and Y as the script leaves them.
 */
struct r_a16_y16 TextMessageFrame(u8 y)
{
    if (rd8(window_kind) != WINDOW_MONEY) {
        wr8(window_kind, WINDOW_MESSAGE);
        wr8(message_text_flags, 1);
    }
    return TextScriptFrame(y);
}

/*
 * @routine C0:012C TextTalkFrame
 * WHAT IT DOES: One frame of the text in the talk window.
 * HOW: A message that still holds the screen is dropped first, if it is being closed or its request to
 * be shown is still open. Then the talk window is chosen, unless the money window has the turn, and the
 * script runs.
 * WAITS: no.
 * Entry: Y, handed through. Exit: Y as the script leaves it.
 */
u8 TextTalkFrame(u8 y)
{
    if (rd8(window_kind) != WINDOW_MONEY) {
        wr8(text_caller, 2);
        if (rd8(message_text_flags) & 0x01) {
            wr8(message_text_flags, 0);
            if (rd8(text_command) == OP_CLOSE || rd8(text_send_wanted) & 0x20) {
                TextRestartAsTalk();
            }
        }
        wr8(window_kind, WINDOW_TALK);
    }
    return (u8)TextScriptFrame(y).y;
}

/* The script has ended: takes back the flags of the text, and all of them when the window is closed. */
static u8 end_of_text(u8 high)
{
    if (rd8(text_status) & TEXT_KEPT) {
        u16 text = rd16(choice_pointer);
        wr16(text_pointer, text);
        high = HI(text);
    }
    wr8(text_step, 0);
    clear8(text_status, TEXT_BUSY);
    clear8(text_state, 0x04);
    if (rd8(text_state) & 0x80) {
        clear8(text_state, 0x80);
        clear8(text_status, 0x80);
        if (!(rd8(money_window_open) & MONEY_SHOWN)) {
            clear8(text_status, 0x20);
            clear8(text_send_wanted, 0x20);
            clear8(message_text_flags, 0x01);
        }
    }
    return high;
}

/*
 * @routine C0:0165 TextScriptFrame
 * WHAT IT DOES: The heart of the text engine: does one frame's work of the text script.
 * HOW: An order that takes several frames stays in $A170 and goes on there; else the next byte of the
 * text at $1D01 is looked at. $50 to $5F are orders, each with a routine in the table; $7D is the choice,
 * whose code lies in another bank; $60 and up are letters, which share order $53; below $50 the text ends.
 * In the flight the message window is always used. While the screen still has a window change to send
 * nothing is done.
 * WAITS: no.
 * Entry: Y, handed through. Exit: A (its high byte) and Y (its low byte) as the last routine leaves them.
 */
struct r_a16_y16 TextScriptFrame(u8 y)
{
    struct r_a16_y16 out = { 0, y };

    u8 screen = rd8(map_screen_mode) & 7;
    wr8(text_mode, screen);
    if (screen == FLIGHT_SCREEN) {
        wr8(window_kind, WINDOW_MESSAGE);
    }
    if (!(rd8(text_status) & 0x02)) {
        set8(text_status, TEXT_BUSY);
        u8 bank = rd8(text_bank);
        u16 text = rd16(text_pointer);
        u8 order = rd8(text_command);
        out.y = LO(text);
        if (order == 0) {
            order = rd8(AT(bank, 0) + text);
            if (order >= OP_FIRST_LETTER && order != OP_CHOICE) {
                order = OP_LETTERS;
            }
            if (order < OP_OPEN) {
                out.a = W(end_of_text(0), 0);
                wr8(text_caller, 0);
                return out;
            }
        }
        struct r_a16_y8 done;
        if (order == OP_CHOICE) {
            done = TextRollFrame((u8)text);
        } else {
            wr8(text_command, order);
            done = TextOrderTable((u8)((order - OP_OPEN) << 1), order, text);
        }
        out.a = done.a;
        out.y = done.y;
    }
    wr8(text_caller, 0);
    return out;
}

/*
 * @routine C0:0D8B WindowLoadPlace
 * WHAT IT DOES: Takes the place and size of the current window from the tables.
 * HOW: Each of the three windows has two bytes a table. The place of the frame is handed back, that of
 * the text inside is stored, and the size is stored twice: one copy counts down as the window is drawn.
 * While a window is closed ($51) its opening place, one tile further out, is handed back and the place
 * of the text is left alone. The money window has its own number of the text's speed.
 * WAITS: no.
 * Entry: nothing. Exit: A the row (high) and column of the frame; Y the rows (high) and columns inside.
 */
struct r_a16_y16 WindowLoadPlace(void)
{
    struct r_a16_y16 place;

    u32 window = (u8)(rd8(window_kind) << 1);
    u8 rows = rd8(window_size + window);
    u8 columns = rd8(window_size + 1 + window);
    place.y = W(rows, columns);
    wr8(window_map_bytes, rd8(window_map_sizes + window));
    wr8(window_map_bytes + 1, rd8(window_map_sizes + 1 + window));
    if (rd8(window_kind) == WINDOW_MONEY) {
        wr16(window_map_bytes, 0x0500);
    }
    if (rd8(text_command) != OP_CLOSE) {
        wr16(ailment_lines, rd16(window_text_size + window));
        wr16(text_top_row, rd16(window_text_place + window));
        u8 row = rd8(window_open_place + window);
        u8 column = rd8(window_open_place + 1 + window);
        place.a = W(row, column);
    } else {
        u8 row = rd8(window_close_place + window);
        u8 column = rd8(window_close_place + 1 + window);
        place.a = W(row, column);
    }
    wr16(window_rows_left, W(columns, rows));
    wr16(window_rows, W(columns, rows));
    return place;
}

/*
 * @routine C0:0F08 TextKeepPlace
 * WHAT IT DOES: Keeps the place in the text behind the current order, and the window, while the money
 * window has the turn.
 * HOW: Nothing if the money window already has it.
 * WAITS: no.
 * Entry: A (its high byte). Exit: A (its high byte), that of the kept place if one was kept.
 */
u16 TextKeepPlace(u16 a)
{
    if (rd8(window_kind) != WINDOW_MONEY) {
        a = (u16)(rd16(text_pointer) + 1);
        wr16(text_return_or_colour, a);
        wr8(text_bank_kept, rd8(text_bank));
        wr8(window_kind_kept, rd8(window_kind));
    }
    return a;
}

/*
 * @routine C0:0F2C TextGoBackToPlace
 * WHAT IT DOES: Ends the turn of the money window: the text goes on in the window and at the place kept.
 * HOW: Nothing if another window has the turn.
 * WAITS: no.
 * Entry: A (its high byte) and Y. Exit: the same, or what the routines on the way leave there.
 */
struct r_a16_y8 TextGoBackToPlace(u16 a, u8 y)
{
    struct r_a16_y8 out = { a, y };

    if (rd8(window_kind) == WINDOW_MONEY) {
        wr8(window_kind, rd8(window_kind_kept));
        out.y = (u8)WindowLoadPlace().y;
        TextStartPage();
        out.a = rd16(text_return_or_colour);
        wr16(text_pointer, out.a);
        wr8(text_bank, rd8(text_bank_kept));
    }
    return out;
}

/*
 * @routine C0:0F59 TextOrderCloseMoney
 * WHAT IT DOES: Text order $5E: closes the money window.
 * HOW: Becomes the order to close a window, with the money window in turn. If it is not open the closing
 * starts at its last step, which only goes on in the text.
 * WAITS: no.
 * Entry: A (its high byte). Exit: A (its high byte).
 */
u16 TextOrderCloseMoney(u16 a)
{
    wr8(text_command, OP_CLOSE);
    if (rd8(money_window_open) & MONEY_SHOWN) {
        return TextTurnToMoney(a);
    }
    wr8(window_close_step, 4);
    TextTurnReturn();
    return a;
}

/*
 * @routine C0:0F6C TextOrderOpenMoney
 * WHAT IT DOES: Text order $5D: opens the money window.
 * HOW: Becomes the order to open a window, with the money window in turn. If that is open already the
 * window of the text itself is opened again.
 * WAITS: no.
 * Entry: A (its high byte). Exit: A (its high byte).
 */
u16 TextOrderOpenMoney(u16 a)
{
    wr8(text_command, OP_OPEN);
    if (rd8(money_window_open) & MONEY_SHOWN) {
        TextTurnReturn();
        return a;
    }
    set8(money_window_open, MONEY_SHOWN);
    return TextTurnToMoney(a);
}

/*
 * @routine C0:0F7D TextTurnToMoney
 * WHAT IT DOES: Gives the money window the turn, with the place in the text kept.
 * HOW: Keeps the place, then changes the number of the window.
 * WAITS: no.
 * Entry: A (its high byte). Exit: A (its high byte).
 */
u16 TextTurnToMoney(u16 a)
{
    a = TextKeepPlace(a);
    wr8(window_kind, WINDOW_MONEY);
    TextTurnReturn();
    return a;
}

/*
 * @routine C0:0F86 TextTurnReturn
 * WHAT IT DOES: Nothing: the shared return of the money orders.
 * HOW: A return.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TextTurnReturn(void)
{
}

/*
 * @routine C0:0F87 TextOrderPrintMoney
 * WHAT IT DOES: Text order $5F: writes the party's money in the money window.
 * HOW: Keeps the place in the text, gives the money window the turn, makes the amount into a small text
 * of its own, which the text pointer then points to, and goes on as if letters were being printed.
 * WAITS: no.
 * Entry: nothing. Exit: A (its high byte) and Y as the window's place leaves them.
 */
struct r_a16_y8 TextOrderPrintMoney(void)
{
    TextKeepPlace(0);
    wr8(window_kind, WINDOW_MONEY);
    TextPrepareMoney();
    struct r_a16_y16 place = WindowLoadPlace();
    TextStartPage();
    wr8(text_command, OP_LETTERS);
    wr8(text_state, (rd8(text_state) | 0x04) & 0xBF);
    return (struct r_a16_y8){ place.a, (u8)place.y };
}

/*
 * @routine C0:0FFA TextAskScreenUpdate
 * WHAT IT DOES: Marks parts of the window to be sent to the screen.
 * HOW: The bits always go to $1D12. They go to $1D04, which the vertical blank looks at, in the flight,
 * while the money window is open, and for every window but the message window; that one is sent when the
 * fighting code says so.
 * WAITS: no.
 * Entry: the bits. Exit: A (its high byte), the last thing looked at or, for the message window, the bits.
 */
u16 TextAskScreenUpdate(u8 parts)
{
    set8(text_send_wanted, parts);
    u8 seen = rd8(text_mode);
    if (seen != FLIGHT_SCREEN) {
        seen = rd8(money_window_open);
        if (!(seen & MONEY_SHOWN)) {
            seen = rd8(window_kind);
            if (seen == WINDOW_MESSAGE) {
                return W(parts, seen);
            }
        }
    }
    set8(text_status, parts);
    return W(seen, parts);
}
