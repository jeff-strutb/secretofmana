/* The band of lines in the middle of the intro's screen in which the picture shows. */
#include "som.h"

/* The program's own copy of a screen register, lent out by TitleRegisterTake and queued by TitleRegisterQueue. */
#define REGISTER_VALUE (title_record_head + 2)
enum { REG_BG1VOFS = 0x0E, REG_TM = 0x2C };

/* A small copy for the vertical blank, whose bytes stand in its record. */
#define COPY_TO    (title_record_head + 1)
#define COPY_BYTES (title_record_head + 4)
#define COPY_BYTE_0 (title_record_head + 5)
#define COPY_BYTE_1 (title_record_head + 6)
#define COPY_BYTE_2 (title_record_head + 7)

/* A transfer record, here for one that runs line by line. */
#define TRANSFER_MODE  title_record_head
#define TRANSFER_PORT  (title_record_head + 1)
#define TRANSFER_FROM  (title_record_head + 2)
#define TRANSFER_BANK  (title_record_head + 4)
enum { TRANSFER_BY_LINE = 5 };

enum {
    PICTURE_LAYERS = 0x11,      /* layer 1 and the sprites */
    MOST_LINES = 0x7F,          /* what one entry of the table can count */
    BAND_CENTRE = 0x70
};

/* Queues the record as an entry of the table: two bytes, a count of lines and the layers for them. */
static void queue_entry(u16 copy, u16 entry)
{
    wr8(COPY_BYTES + copy, 2);
    wr16(COPY_TO + copy, entry);
    TitleCopyQueue(copy);
}

/*
 * @routine E0:CE6B TitleIntroBandSet
 * WHAT IT DOES: Shows the picture and the sprites only in a band of lines around a centre.
 * HOW: Writes a table for a transfer line by line to the register that switches the layers on: lines above
 * the band without them, the band's lines with them, then to the end without them. A stretch of $80 lines or
 * more takes two entries. The entries are put off to the vertical blank as small copies. If the band starts
 * at line 0 the first part is left out and the layers stay on. A band that reaches line $DF loses one line.
 * The register's own copy is kept in step. The first call starts the transfer. The original also hands back
 * the band's end in Y.
 * WAITS: only if all 32 transfer records are in use, for one of them.
 * Entry: the band's height, its centre line. Exit: the band's first line.
 */
u16 TitleIntroBandSet(u16 height, u16 centre)
{
    enum { TWICE_LAST = 0x01BF };
    u16 twice = (u16)(centre << 1);
    u16 top = twice >= height ? (u16)(twice - height) >> 1 : 0;
    u16 end = (u16)(twice + height);
    u16 layers, entry, copy;
    u8 above = LO(top), shown, last;

    if (end > TWICE_LAST) {
        end = TWICE_LAST;
    }
    end >>= 1;
    last = LO(end);
    shown = LO(end - top);

    layers = TitleRegisterTake(REG_TM).x;
    entry = rd16(title_intro_band);
    if (above != 0) {
        u8 without;

        if (above > MOST_LINES) {
            without = rd8(REGISTER_VALUE + layers) & (u8)~PICTURE_LAYERS;
            copy = TitleCopyTake();
            wr8(COPY_BYTE_0 + copy, MOST_LINES);
            wr8(COPY_BYTE_1 + copy, without);
            queue_entry(copy, entry);
            entry = (u16)(entry + 2);
            above = (u8)(above - MOST_LINES);
        }
        without = rd8(REGISTER_VALUE + layers) & (u8)~PICTURE_LAYERS;
        wr8(REGISTER_VALUE + layers, without);
        copy = TitleCopyTake();
        wr8(COPY_BYTE_1 + copy, without);
        wr8(COPY_BYTE_0 + copy, above);
        queue_entry(copy, entry);
        entry = (u16)(entry + 2);
        if (last >= 0xDF && shown != 0) {
            shown--;
        }
    } else {
        set8(REGISTER_VALUE + layers, PICTURE_LAYERS);
    }

    if (shown != 0) {
        u8 with;

        if (shown > MOST_LINES) {
            with = rd8(REGISTER_VALUE + layers) | PICTURE_LAYERS;
            copy = TitleCopyTake();
            wr8(COPY_BYTE_1 + copy, with);
            wr8(COPY_BYTE_0 + copy, MOST_LINES);
            queue_entry(copy, entry);
            entry = (u16)(entry + 2);
            shown = (u8)(shown - MOST_LINES);
        }
        with = rd8(REGISTER_VALUE + layers) | PICTURE_LAYERS;
        copy = TitleCopyTake();
        wr8(COPY_BYTE_1 + copy, with);
        wr8(COPY_BYTE_0 + copy, shown);
        queue_entry(copy, entry);
        entry = (u16)(entry + 2);
    }

    /* the rest of the screen, and the table's end */
    copy = TitleCopyTake();
    wr8(COPY_BYTE_0 + copy, 1);
    wr8(COPY_BYTE_1 + copy, rd8(REGISTER_VALUE + layers));
    wr8(COPY_BYTE_2 + copy, 0);
    wr8(COPY_BYTES + copy, 3);
    wr16(COPY_TO + copy, entry);
    TitleCopyQueue(copy);
    (void)TitleRegisterQueue(layers);

    if (rd16(title_intro_band_transfer) == 0) {
        u16 transfer = TitleTransferTake(TRANSFER_BY_LINE);

        wr16(title_intro_band_transfer, transfer);
        wr16(TRANSFER_FROM + transfer, rd16(title_intro_band));
        wr8(TRANSFER_MODE + transfer, 0);
        wr8(TRANSFER_PORT + transfer, REG_TM);
        wr8(TRANSFER_BANK + transfer, 0x7F);
        (void)TitleTransferAsk(transfer);
    }
    return top;
}

/*
 * @routine E0:D2FC TitleIntroBandOpen
 * WHAT IT DOES: Starts the prologue's text and opens the picture's band to 64 lines.
 * HOW: Sets the picture's scroll, starts the text's thread and keeps its number, then makes the band two
 * lines higher every three frames.
 * WAITS: for frames, through TitleIntroWait.
 * Entry: X, which is not used. Exit: A's low byte 0 if the intro was broken off; X as the wait left it, or
 * the height it stopped at.
 */
struct r_a16_x16 TitleIntroBandOpen(u16 unused)
{
    enum { OPEN = 0x40 };
    u16 copy = TitleRegisterTake(REG_BG1VOFS).x;
    u16 height = 2;
    u16 a;
    struct r_a16_x16 last;

    (void)unused;
    wr8(REGISTER_VALUE + copy, VER(0x2F, 0x3F));
    a = TitleRegisterQueue(copy);
    wr8(title_intro_text, LO(TitleThreadStart(W(HI(a), 0x7E), VER(0x5EA0, 0x5EB1)).a));
    do {
        (void)TitleIntroBandSet(height, BAND_CENTRE);
        last = TitleIntroWait(3);
        if (LO(last.a) == 0) {
            return last;
        }
        height = (u16)(height + 2);
    } while (height <= OPEN);
    last.x = height;
    return last;
}

/*
 * @routine E0:D348 TitleIntroScroll
 * WHAT IT DOES: Moves the picture slowly to its last place in the band.
 * HOW: One line every eight frames on layer 1's scroll, a word, until it is -16 (US) or -8 (Japan).
 * WAITS: for frames, through TitleIntroWait.
 * Entry: nothing. Exit: A 0 if the intro was broken off, else not; X the scroll's record, or as the wait left
 * it.
 */
struct r_a16_x16 TitleIntroScroll(void)
{
    enum { LAST_PLACE = VER(0xFFF0, 0xFFF8) };
    struct r_a16_x16 last;

    do {
        u16 copy = TitleRegisterTake(REG_BG1VOFS).x;
        u16 scroll = (u16)(rd16(REGISTER_VALUE + copy) - 1);

        wr16(REGISTER_VALUE + copy, scroll);
        (void)TitleRegisterQueue(copy);
        if (scroll == LAST_PLACE) {
            last.a = scroll ^ 0x0080;
            last.x = copy;
            return last;
        }
        last = TitleIntroWait(8);
    } while (LO(last.a) != 0);
    last.a = 0;
    return last;
}

/*
 * @routine E0:D377 TitleIntroBandWiden
 * WHAT IT DOES: Opens the picture's band from 64 lines to nearly the whole screen.
 * HOW: One line more every three frames, until the band starts at line 16 (US) or 8 (Japan).
 * WAITS: for frames, through TitleIntroWait.
 * Entry: X, which is not used. Exit: A's low byte 0 if the intro was broken off, else 1 with the band's first
 * line in X.
 */
struct r_a16_x16 TitleIntroBandWiden(u16 unused)
{
    enum { FIRST_LINE = VER(0x10, 0x08) };
    u16 height = 0x40;
    struct r_a16_x16 last;

    (void)unused;
    do {
        u16 top;

        height = (u16)(height + 1);
        top = TitleIntroBandSet(height, BAND_CENTRE);
        if (top == FIRST_LINE) {
            last.a = 1;
            last.x = top;
            return last;
        }
        last = TitleIntroWait(3);
    } while (LO(last.a) != 0);
    return last;
}
