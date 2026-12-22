/* The packed picture as a whole: line by line of squares, in step with the thread that wants it. */
#include "som.h"

/* A message between threads. */
#define MESSAGE_KIND  (title_record_head + 3)
#define MESSAGE_VALUE (title_record_head + 4)

/*
 * @routine E0:9FA4 TitlePictureAskLine
 * WHAT IT DOES: Tells the thread that wants the picture which line of squares comes next, and hears whether
 * to go on as before.
 * HOW: Sends a message of kind 3 with the line's number and takes the answer. If its kind (with the byte
 * after it) is not 0, the colors are made and sent again and the picture's tiles are handed out afresh,
 * passing over the 64 of each line that is done. The hardware multiplies the line's double by 32.
 * WAITS: for the answer.
 * Entry: the line's number, the number of the other thread. Exit: nothing.
 */
void TitlePictureAskLine(u16 line, u16 thread)
{
    enum { LINE_COMES = 3, HALF_LINE_TILES = 32 };
    u16 message = TitleMessageTake(thread).x;
    u16 a = 0;

    wr16(MESSAGE_KIND + message, LINE_COMES);
    wr16(MESSAGE_VALUE + message, line);
    (void)TitleMessageSend(thread, message);

    message = TitleMessageWait().x;
    if (rd16(MESSAGE_KIND + message) != 0) {
        (void)TitleScenerySendColors();
        wr16(WRMPYA, W(LO(line * 2), HALF_LINE_TILES));
        a = rd16(RDMPYL);
        TitleSceneryRenewTiles(a);
    }
    (void)TitleMessageGive(a, message);
}

/*
 * @routine E0:A009 TitlePictureUnpack
 * WHAT IT DOES: Unpacks the whole picture and sends its tiles.
 * HOW: 12 lines of 16 squares, in Japan 13. Before each line the thread that wants the picture is told. The
 * first number of the light starts from the high byte of the thread's word, which the caller has filled
 * from the picture's table; the two of the colors start from 0.
 * WAITS: for the other thread's answer before each line.
 * Entry: the other thread's number in the low byte and the first light in the high byte, the place in bank
 * 7F of the reader of the packed bits. Exit: X as the last tile's sending leaves it.
 */
u16 TitlePictureUnpack(u16 thread, u16 reader)
{
    enum { LINES = VER(12, 13), SQUARES = 16 };
    u16 line, x = 0;
    int square;

    wr16(title_picture_reader, reader);
    wr16(title_picture_light, HI(thread));
    wr16(title_picture_blue, 0);
    wr16(title_picture_red, 0);
    for (line = 0; line < LINES; line++) {
        TitlePictureAskLine(line, thread);
        for (square = 0; square < SQUARES; square++) {
            TitleSquareUnpack();
            x = TitleSquareDraw();
        }
    }
    return x;
}
