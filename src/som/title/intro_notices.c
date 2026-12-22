/* Lines the intro writes into its text layer by itself, and the end of the thread with the makers' names. */
#include "som.h"

/* The texts lie one after the other from $7E:59F8; these are offsets into them. */
enum {
    TEXT_WRONG_CONSOLE = VER(0x0215, 0x0226),
    TEXT_ADAPTER_ERROR = VER(0x01A2, 0x0195),
    TEXT_BLANK = VER(0x019E, 0x0191)
};

/* Places in the text layer's buffer: 64 bytes a line. */
enum { LINE_15 = 15 * 64, LINE_17 = 17 * 64, LINE_19 = 19 * 64 };

/*
 * @routine E0:8E94 TitleMakersThreadEnd
 * WHAT IT DOES: What the thread with the makers' names does when it is ended: gives back what it held.
 * HOW: TitleMakersTablesStop does it. The program's table of threads names this routine.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleMakersThreadEnd(void)
{
    (void)TitleMakersTablesStop();
}

/*
 * @routine E0:8EA6 TitleNoticeWrongConsole
 * WHAT IT DOES: Writes the three lines that say the game is not made for this console.
 * HOW: The texts follow one another, so each call goes on where the last one stopped. They go to lines 15,
 * 17 and 19.
 * WAITS: no.
 * Entry: the text layer's buffer in bank 7F. Exit: nothing.
 */
void TitleNoticeWrongConsole(u16 buffer)
{
    u16 text = TitleTextWriteLine(TEXT_WRONG_CONSOLE, (u16)(buffer + LINE_15));

    text = TitleTextWriteLine(text, (u16)(buffer + LINE_17));
    (void)TitleTextWriteLine(text, (u16)(buffer + LINE_19));
}

/*
 * @routine E0:8EE0 TitleNoticeAdapter
 * WHAT IT DOES: Writes the line about an error of the multi player adapter, or a blank line over it.
 * HOW: Line 15 of the buffer gets the one text or the other.
 * WAITS: no.
 * Entry: anything but 0 for the message, 0 for the blank line; the text layer's buffer. Exit: nothing.
 */
void TitleNoticeAdapter(u8 shown, u16 buffer)
{
    u16 text = shown != 0 ? TEXT_ADAPTER_ERROR : TEXT_BLANK;

    (void)TitleTextWriteLine(text, (u16)(buffer + LINE_15));
}
