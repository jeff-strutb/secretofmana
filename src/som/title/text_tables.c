/* Tables, line by line, that fade the prologue's text and the makers' names in and out and scroll them. */
#include "som.h"

/* A transfer line by line. */
#define TRANSFER_MODE     title_record_head
#define TRANSFER_REGISTER (title_record_head + 1)
#define TRANSFER_FROM     (title_record_head + 2)
#define TRANSFER_BANK     (title_record_head + 4)
enum { TRANSFER_BY_LINE = 5, ONE_BYTE = 0, TWICE_ONE_REGISTER = 2 };
enum { TO_BG2VOFS = 0x10, TO_CGADD = 0x21, TO_CGDATA = 0x22, TO_WH1 = 0x27, TO_TS = 0x2D };

/* The program's own copy of a screen register, lent out by TitleRegisterTake and queued by TitleRegisterQueue. */
#define REGISTER_VALUE (title_record_head + 2)
enum {
    REG_W12SEL = 0x23, REG_WH0 = 0x26, REG_WH1 = 0x27, REG_TMW = 0x2E, REG_CGWSEL = 0x30, REG_CGADSUB = 0x31
};

/* Where a table of colors and its transfer are kept: two words in bank 7F. */
#define HOLDER_TABLE    title_record_head
#define HOLDER_TRANSFER (title_record_head + 2)
enum { COLOR_1 = 0x0042, COLOR_2 = 0x0046, COLOR_3 = 0x004A };

/* In the tables of colors: the word for the second and for the third group of lines. */
#define SECOND_COLOR (title_record_head + 4)
#define THIRD_COLOR  (title_record_head + 7)

/* Sets the value of a screen register, to be written in the next vertical blank. Hands back where the
   program's copy of it is. */
static u16 set_register(u8 number, u8 value)
{
    u16 copy = TitleRegisterTake(number).x;

    wr8(REGISTER_VALUE + copy, value);
    (void)TitleRegisterQueue(copy);
    return copy;
}

/* Takes a transfer line by line. A's high byte, the owner's number, is not set by the original: it is that of
   the stack pointer, and so the record counts for the owner with the number of the thread's page of stack. */
static u16 take_by_line(void)
{
    return TitleTransferTake(W(HI(stack_now()), TRANSFER_BY_LINE));
}

/* Fills in the rest of a transfer line by line and starts it. */
static void start_by_line(u16 transfer, u8 bank, u8 to, u8 mode)
{
    wr8(TRANSFER_BANK + transfer, bank);
    wr8(TRANSFER_REGISTER + transfer, to);
    wr8(TRANSFER_MODE + transfer, mode);
    (void)TitleTransferAsk(transfer);
}

/* Copies a table of colors to bank 7F, where it can be changed, and starts its transfer. */
static void start_colors(u16 holder, u16 from, u16 bytes)
{
    u16 table = TitleMemoryTake(bytes);
    u16 transfer;

    TitleMemoryCopyFar(table, 0x7F, from, 0x7E, bytes);
    transfer = take_by_line();
    wr16(TRANSFER_FROM + transfer, table);
    wr16(HOLDER_TABLE + holder, table);
    wr16(HOLDER_TRANSFER + holder, transfer);
    start_by_line(transfer, 0x7F, TO_CGDATA, TWICE_ONE_REGISTER);
}

/*
 * @routine E0:886E TitlePrologueColorTable
 * WHAT IT DOES: Starts the transfer, line by line, of one of the colors of the prologue's text.
 * HOW: Copies the table's 52 bytes from bank 7E to memory taken for it, so that the fading can change it, and
 * keeps the addresses of table and transfer.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: where the two addresses are kept in bank 7F, the table's address in bank 7E. Exit: nothing.
 */
void TitlePrologueColorTable(u16 holder, u16 from)
{
    enum { BYTES = 0x34 };

    start_colors(holder, from, BYTES);
}

/*
 * @routine E0:88CF TitleTextColorTableGive
 * WHAT IT DOES: Ends the transfer of one of the text's colors and gives its table back.
 * HOW: The two addresses were kept side by side.
 * WAITS: no.
 * Entry: where the two addresses are kept in bank 7F. Exit: nothing.
 */
void TitleTextColorTableGive(u16 holder)
{
    TitleTransferGive(rd16(HOLDER_TRANSFER + holder));
    TitleMemoryGive(rd16(HOLDER_TABLE + holder));
}

/*
 * @routine E0:88E7 TitlePrologueTablesStart
 * WHAT IT DOES: Sets the screen up for the prologue: its text scrolls and fades by itself in the lower part,
 * and a strip of eight lines near the top fades on its own.
 * HOW: Seven transfers line by line: layer 2's scroll, from a table in fixed places whose third group of
 * lines is the text's; the number of the first color to be set, 4; the text's three colors from there on,
 * from tables that get darker toward the text's edges; the layers on the sub screen; and the window's right
 * edge. The last two are copied so that the strip can be changed. Then the window and the color math that go
 * with them. The colors come first with interrupts off. Memory for the last two tables is never given back.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: nothing. Exit: nothing.
 */
void TitlePrologueTablesStart(void)
{
    enum {
        SCROLL_TABLE = 0x0056, EDGE_BYTES = 0x11,
        COLOR_3_FROM = VER(0x5CFB, 0x5D0C), COLOR_2_FROM = VER(0x5CC7, 0x5CD8),
        COLOR_1_FROM = VER(0x5C93, 0x5CA4),
        NUMBERS_FROM = VER(0x5C75, 0x5C86), LAYERS_FROM = VER(0x5C64, 0x5C75), EDGE_FROM = VER(0x5C53, 0x5C64)
    };
    u16 transfer, table;

    wr8(title_scroll_lines_1, 0x78); /* so many lines, then the scroll for them, a word */
    wr8(title_scroll_lines_2, 0x1F);
    wr8(title_scroll_lines_3, 0x38);
    wr8(title_scroll_lines_4, 0x01);
    wr8(title_scroll_end, 0x00);
    wr16(title_scroll_1, 0);
    wr16(title_scroll_2, 0);
    wr16(title_scroll_3, 0);
    wr16(title_scroll_4, 0);
    transfer = TitleTransferTake(TRANSFER_BY_LINE);
    wr16(title_text_scroll_transfer, transfer);
    wr16(TRANSFER_FROM + transfer, SCROLL_TABLE);
    start_by_line(transfer, 0x7F, TO_BG2VOFS, TWICE_ONE_REGISTER);

    TitlePrologueColorTable(COLOR_3, COLOR_3_FROM);
    TitlePrologueColorTable(COLOR_2, COLOR_2_FROM);
    TitlePrologueColorTable(COLOR_1, COLOR_1_FROM);
    transfer = take_by_line();
    wr16(title_text_numbers_transfer, transfer);
    wr16(TRANSFER_FROM + transfer, NUMBERS_FROM);
    start_by_line(transfer, 0x7E, TO_CGADD, ONE_BYTE);

    table = TitleMemoryTake(EDGE_BYTES);
    wr16(title_text_layers, table);
    TitleMemoryCopyFar(table, 0x7F, LAYERS_FROM, 0x7E, EDGE_BYTES);
    transfer = take_by_line();
    wr16(title_text_layers_transfer, transfer);
    wr16(TRANSFER_FROM + transfer, rd16(title_text_layers));
    start_by_line(transfer, 0x7F, TO_TS, ONE_BYTE);

    table = TitleMemoryTake(EDGE_BYTES);
    wr16(title_text_edges, table);
    TitleMemoryCopyFar(table, 0x7F, EDGE_FROM, 0x7E, EDGE_BYTES);
    transfer = take_by_line();
    wr16(title_text_edge_transfer, transfer);
    wr16(TRANSFER_FROM + transfer, rd16(title_text_edges));
    start_by_line(transfer, 0x7F, TO_WH1, ONE_BYTE);

    (void)set_register(REG_WH0, 0x00);
    (void)set_register(REG_WH1, 0xFF);
    (void)set_register(REG_CGWSEL, 0x02);
    (void)set_register(REG_CGADSUB, 0x31);
    (void)set_register(REG_TMW, 0x02);
    (void)set_register(REG_W12SEL, 0x30);
}

/*
 * @routine E0:8A54 TitleMakersColorTable
 * WHAT IT DOES: Starts the transfer, line by line, of one of the colors of the makers' names.
 * HOW: As TitlePrologueColorTable, with a table of 13 bytes. An oddity of the original: 119 bytes are copied,
 * not 13. TitleMemoryCopyFar loses an odd count below 17 and goes by the first byte it copied instead,
 * which is the table's first number of lines, 120: that byte and 59 words. The 106 bytes too many are
 * whatever lies behind the table; they stay within the 128 bytes that memory is given out in, and do no harm.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: where the two addresses are kept in bank 7F, the table's address in bank 7E. Exit: nothing.
 */
void TitleMakersColorTable(u16 holder, u16 from)
{
    enum { BYTES = 0x0D };

    start_colors(holder, from, BYTES);
}

/*
 * @routine E0:8AB5 TitleMakersTablesStart
 * WHAT IT DOES: Sets up the colors for the makers' names: eight lines of the screen fade by themselves.
 * HOW: Four transfers line by line: the three colors, and the number of the color to be set, whose table is
 * sent as it lies in bank 7E. Interrupts are off meanwhile.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: nothing. Exit: nothing.
 */
void TitleMakersTablesStart(void)
{
    enum {
        COLOR_3_FROM = VER(0x5D86, 0x5D97), COLOR_2_FROM = VER(0x5D79, 0x5D8A),
        COLOR_1_FROM = VER(0x5D6C, 0x5D7D),
        NUMBERS_FROM = VER(0x5D63, 0x5D74)
    };
    u16 transfer;

    TitleMakersColorTable(COLOR_3, COLOR_3_FROM);
    TitleMakersColorTable(COLOR_2, COLOR_2_FROM);
    TitleMakersColorTable(COLOR_1, COLOR_1_FROM);
    transfer = take_by_line();
    wr16(title_text_numbers_transfer, transfer);
    wr16(TRANSFER_FROM + transfer, NUMBERS_FROM);
    start_by_line(transfer, 0x7E, TO_CGADD, ONE_BYTE);
}

/* Puts one step of a color's fading into its table, if there is a table. */
static void set_step(u32 color, u32 holder, u32 place)
{
    u16 value = rd16(color);
    u16 table = rd16(holder);

    if (table != 0) {
        wr16(place + table, value);
    }
}

/* One step of the fading of four colors. */
static void set_steps(u16 step, u32 place)
{
    set_step(title_text_fade_1 + step, title_text_colors_1, place);
    set_step(title_text_fade_2 + step, title_text_colors_2, place);
    set_step(title_text_fade_3 + step, title_text_colors_3, place);
    set_step(title_text_fade_4 + step, title_text_colors_4, place);
}

/*
 * @routine E0:8B15 TitlePrologueStripColors
 * WHAT IT DOES: Gives the strip near the top of the prologue's screen one step of its fading.
 * HOW: Tables have 32 steps from black to full for each of four colors. The step goes into the second group
 * of lines. Nothing in the program makes a table for the fourth color.
 * WAITS: no.
 * Entry: the step times 2. Exit: the same.
 */
u16 TitlePrologueStripColors(u16 step)
{
    set_steps(step, SECOND_COLOR);
    return step;
}

/*
 * @routine E0:8B5D TitleMakersLineColors
 * WHAT IT DOES: Gives the line with a maker's name one step of its fading.
 * HOW: As TitlePrologueStripColors, for the third group of lines.
 * WAITS: no.
 * Entry: the step times 2. Exit: nothing.
 */
void TitleMakersLineColors(u16 step)
{
    set_steps(step, THIRD_COLOR);
}

/*
 * @routine E0:8CA6 TitlePrologueTablesStop
 * WHAT IT DOES: Undoes what TitlePrologueTablesStart set up.
 * HOW: Ends the seven transfers, gives the tables of colors back, and switches window and color math off. The
 * tables of the layers and of the window's edge are not given back.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the program's copy of the last register.
 */
u16 TitlePrologueTablesStop(void)
{
    TitleTransferGive(rd16(title_text_scroll_transfer));
    TitleTextColorTableGive(COLOR_3);
    TitleTextColorTableGive(COLOR_2);
    TitleTextColorTableGive(COLOR_1);
    TitleTransferGive(rd16(title_text_numbers_transfer));
    TitleTransferGive(rd16(title_text_layers_transfer));
    TitleTransferGive(rd16(title_text_edge_transfer));

    (void)set_register(REG_WH0, 0x00);
    (void)set_register(REG_CGWSEL, 0x30);
    (void)set_register(REG_CGADSUB, 0x00);
    (void)set_register(REG_TMW, 0x00);
    return set_register(REG_W12SEL, 0x00);
}

/*
 * @routine E0:8DAC TitleMakersTablesStop
 * WHAT IT DOES: Undoes what TitleMakersTablesStart set up.
 * HOW: Ends the four transfers and gives the three tables of colors back.
 * WAITS: no.
 * Entry: nothing. Exit: the address of the last transfer's record.
 */
u16 TitleMakersTablesStop(void)
{
    u16 transfer;

    TitleTextColorTableGive(COLOR_3);
    TitleTextColorTableGive(COLOR_2);
    TitleTextColorTableGive(COLOR_1);
    transfer = rd16(title_text_numbers_transfer);
    TitleTransferGive(transfer);
    return transfer;
}
