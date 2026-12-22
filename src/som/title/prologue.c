/* The threads that write the prologue and the makers' names into the intro's text layer. */
#include "som.h"

/* A message between threads. */
#define MESSAGE_KIND  (title_record_head + 3)
#define MESSAGE_VALUE (title_record_head + 4)
enum { KIND_READY = 1, KIND_DONE = 2 };

/* The texts lie one after the other from $7E:59F8; these are offsets into them. */
enum {
    TEXT_PROLOGUE = 0,
    TEXT_BLANK = VER(0x019E, 0x0191),
    TEXT_BLANK_AGAIN = VER(0x01A0, 0x0193),
    TEXT_MAKERS = VER(0x01BE, 0x01B1)
};
enum { COLUMNS = 32, TILE_BLANK = 0x60 };

/* The text layer's buffer: 64 bytes a line. */
enum { LINE_BYTES = 64, STRIP_LINE = 2, MAKERS_LINE = 17, FIRST_LINE = 18, NEW_LINE = 26 };

/* Colors fade in 32 steps, a word each. */
enum { STEPS = 32, STEP_BYTES = 2 };

/* The scroll that has the text eight dots lower than it lies. */
enum { ONE_LINE_LOWER = 0xFFF8 };

/* Puts a tile's number in the buffer; its high byte stays. */
static u16 put_tile(u16 to, u8 tile)
{
    wr8(title_record_head + to, tile);
    return (u16)(to + 2);
}

/*
 * @routine E0:8820 TitleTextWriteLine
 * WHAT IT DOES: Writes one line of text, 32 columns, into a tilemap's buffer.
 * HOW: A line of text is the number of blanks before it, the letters, and a 0. The letters are tile numbers;
 * a space becomes tile $60, and the rest of the line is filled with it. A 0 where the number of blanks should
 * be is the end of the texts.
 * WAITS: no.
 * Entry: the text's offset, the place in bank 7F. Exit: the offset of the next line of text, or 0 at the end.
 */
u16 TitleTextWriteLine(u16 text, u16 to)
{
    u8 column = rd8(title_texts + text);
    u8 left = column;

    if (column == 0) {
        return 0;
    }
    do {
        to = put_tile(to, TILE_BLANK);
        left--;
    } while (left != 0);
    for (;;) {
        u8 letter;

        text = (u16)(text + 1);
        letter = rd8(title_texts + text);
        if (letter == 0) {
            break;
        }
        to = put_tile(to, letter == ' ' ? TILE_BLANK : letter);
        column++;
    }
    text = (u16)(text + 1);
    while (column < COLUMNS) {
        to = put_tile(to, TILE_BLANK);
        column++;
    }
    return text;
}

/*
 * @routine E0:8B00 TitleTextWait
 * WHAT IT DOES: Waits a number of frames, and before that for as long as the adapter for more controllers is
 * on the first port.
 * HOW: Asks for the ports' state over and over; the interrupt changes it. Then the thread gives way for the
 * frames.
 * WAITS: for the adapter to be gone, then the frames.
 * Entry: how many frames. Exit: nothing.
 */
void TitleTextWait(u16 frames)
{
    enum { ADAPTER_PORT_1 = 0x40 };

    while ((TitlePadAdapters() & ADAPTER_PORT_1) != 0) {
    }
    (void)TitleThreadWait(frames);
}

/* While a strip fades, every fourth step moves the text up by a dot. */
static void scroll_with_steps(u16 steps_left)
{
    if ((steps_left & 3) == 1) {
        (void)inc16(title_scroll_3);
    }
}

/*
 * @routine E0:8BA5 TitlePrologueScrollLine
 * WHAT IT DOES: Moves the prologue's text up by one line, and fades the strip near the top in or out when its
 * time has come.
 * HOW: Counts the lines. As a rule the text goes a dot every eight frames. From line 38 to 42 the strip fades
 * in instead, with the text moving on: 32 steps of two frames, a dot every fourth. Once its second color is
 * full, the strip is only switched over to stand without the fading, and the text goes on as before. At line
 * 43 it is switched back and fades out in the same way. The line of text the strip shows is made blank before
 * the one and after the other.
 * WAITS: 65 or 66 frames, and as TitleTextWait does.
 * Entry: the text layer's buffer in bank 7F. Exit: nothing.
 */
void TitlePrologueScrollLine(u16 buffer)
{
    enum { LINE_FADE_IN = 0x26, LINE_FADE_OUT = 0x2B, STRIP_VALUE = 3 };
    u8 line = inc8(title_prologue_line);
    u16 step, left;

    if (line >= LINE_FADE_IN && line < LINE_FADE_OUT) {
        u16 color = rd16(title_record_head + 4 + rd16(title_text_colors_2));

        if (color != rd16(title_text_fade_2 + 62)) {
            (void)TitleTextWriteLine(TEXT_BLANK_AGAIN, (u16)(buffer + STRIP_LINE * LINE_BYTES));
            TitleTextWait(1);
            wr16(title_scroll_3, ONE_LINE_LOWER);
            step = 0;
            for (left = STEPS; left != 0; left--) {
                TitleTextWait(2);
                step = (u16)(TitlePrologueStripColors(step) + STEP_BYTES);
                scroll_with_steps(left);
            }
            return;
        }
        wr8(title_record_head + STRIP_VALUE + rd16(title_text_edges), 0xFF);
        wr8(title_record_head + STRIP_VALUE + rd16(title_text_layers), 0x00);
    } else if (line == LINE_FADE_OUT) {
        wr8(title_record_head + STRIP_VALUE + rd16(title_text_edges), 0x00);
        wr8(title_record_head + STRIP_VALUE + rd16(title_text_layers), 0x02);
        TitleTextWait(1);
        wr16(title_scroll_3, ONE_LINE_LOWER);
        TitleTextWait(1);
        wr16(title_scroll_3, ONE_LINE_LOWER);
        step = STEPS * STEP_BYTES;
        for (left = STEPS; left != 0; left--) {
            TitleTextWait(2);
            step = TitlePrologueStripColors((u16)(step - STEP_BYTES));
            scroll_with_steps(left);
        }
        (void)TitleTextWriteLine(TEXT_BLANK, (u16)(buffer + STRIP_LINE * LINE_BYTES));
        return;
    }

    TitleTextWait(1);
    wr16(title_scroll_3, ONE_LINE_LOWER);
    do {
        TitleTextWait(8);
    } while (inc16(title_scroll_3) != 0);
}

/* Tells the thread that started this one that it is ready, and hands back its answer. */
static struct r_a16_x16 tell_ready(struct r_a8_x16 parent)
{
    struct r_a16_x16 message = TitleMessageTake(parent.x);

    wr8(MESSAGE_KIND + message.x, KIND_READY);
    (void)TitleMessageSend(W(HI(message.a), parent.a), message.x);
    return TitleMessageWait();
}

/*
 * @routine E0:8D1A TitlePrologueThread
 * WHAT IT DOES: The thread that rolls the prologue over the intro's picture. The program starts it from its
 * table of threads.
 * HOW: Tells the thread that started it, whose answer has the text layer's buffer. Then line by line: the
 * eight lines of text in the buffer move up by one, a new one comes in below them, where it cannot be seen
 * yet, the buffer is sent, and the scroll brings it up. At the texts' end it undoes the screen's settings and
 * says so with a message of kind 2.
 * WAITS: for the answer, and for frames.
 * Entry: nothing. Exit: nothing.
 */
void TitlePrologueThread(void)
{
    enum { MOVED_BYTES = 0x0200 };
    struct r_a8_x16 parent;
    struct r_a16_x16 answer;
    u16 buffer, text, message;

    wr8(title_prologue_line, 0);
    parent = TitleThreadParent();
    answer = tell_ready(parent);
    buffer = rd16(MESSAGE_VALUE + answer.x);
    (void)TitleMessageGive(buffer, answer.x);
    TitlePrologueTablesStart();

    text = TEXT_PROLOGUE;
    do {
        (void)TitleMemoryCopyUp(MOVED_BYTES, (u16)(buffer + (FIRST_LINE + 1) * LINE_BYTES),
                        (u16)(buffer + FIRST_LINE * LINE_BYTES));
        TitleTilemapSend(buffer);
        text = TitleTextWriteLine(text, (u16)(buffer + NEW_LINE * LINE_BYTES));
        TitlePrologueScrollLine(buffer);
    } while (text != 0);
    TitleTilemapSend(buffer);

    message = TitleMessageTake(TitlePrologueTablesStop()).x;
    wr16(MESSAGE_KIND + message, KIND_DONE);
    (void)TitleMessageSend(W(LO(buffer), parent.a), message); /* only the low byte is the thread's number */
}

/*
 * @routine E0:8DA0 TitlePrologueThreadEnd
 * WHAT IT DOES: What the prologue's thread does when it is ended: undoes the screen's settings.
 * HOW: TitlePrologueTablesStop does it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitlePrologueThreadEnd(void)
{
    (void)TitlePrologueTablesStop();
}

/*
 * @routine E0:8DCD TitleMakersThread
 * WHAT IT DOES: The thread that shows the names of the game's makers, one line after the other. The program
 * starts it from its table of threads.
 * HOW: Tells the thread that started it, whose answer has the text layer's buffer. After a second each line
 * of text goes to the same place, fades in over 31 frames, stays for 240 frames (180 in the Japanese version)
 * and fades out. At the end the place is made blank, the colors' transfers end, and a message of kind 2 says
 * so.
 * WAITS: for the answer, and for frames.
 * Entry: nothing. Exit: nothing.
 */
void TitleMakersThread(void)
{
    enum { FIRST_WAIT = 60, STAYS = VER(240, 180) };
    struct r_a8_x16 parent = TitleThreadParent();
    struct r_a16_x16 message = tell_ready(parent);
    u16 buffer = rd16(MESSAGE_VALUE + message.x);
    u16 line = (u16)(buffer + MAKERS_LINE * LINE_BYTES);
    u16 text;

    (void)TitleMessageGive(line, message.x);
    TitleTextWait(FIRST_WAIT);
    TitleMakersTablesStart();

    for (text = TitleTextWriteLine(TEXT_MAKERS, line); text != 0; text = TitleTextWriteLine(text, line)) {
        u16 step;

        TitleTilemapSend(buffer);
        for (step = 1; step < STEPS; step++) {
            TitleTextWait(1);
            TitleMakersLineColors((u16)(step * STEP_BYTES));
        }
        TitleTextWait(STAYS);
        for (step = STEPS - 1; step != 0; step--) {
            TitleTextWait(1);
            TitleMakersLineColors((u16)((step - 1) * STEP_BYTES));
        }
    }
    (void)TitleTextWriteLine(TEXT_BLANK, line);
    TitleTilemapSend(buffer);
    TitleTextWait(1);

    message = TitleMessageTake(TitleMakersTablesStop());
    wr8(MESSAGE_KIND + message.x, KIND_DONE);
    (void)TitleMessageSend(W(HI(message.a), parent.a), message.x);
}
