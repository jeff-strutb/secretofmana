/* Event orders for the screen, the colours, the sound and the text window. */
#include "som.h"

/* A byte or a word of the order that is being done. */
static u8 order_byte(u8 at)
{
    return rd8(rd24(event_pointer) + at);
}

static u16 order_word(u8 at)
{
    return rd16(rd24(event_pointer) + at);
}

static void pass_two(void)
{
    inc16(event_pointer);
    inc16(event_pointer);
}

/*
 * @routine C1:EA99 EventOrderMapPiecesAll
 * WHAT IT DOES: Event order $0A: puts the changing pieces of the map in order again, after flags have
 * changed.
 * HOW: The far routine with the carry set does the whole map.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderMapPiecesAll(void)
{
    inc16(event_pointer);
    MapPiecesRefreshFar(true);
}

/*
 * @routine C1:F10E EventOrderMapPiece
 * WHAT IT DOES: Event order $41: puts one piece into the map.
 * HOW: Two bytes of the order go to $0000 and $0001. The word behind them has a number of two times
 * seven bits, high part first, and one bit more, which is the top bit of its second byte; put together
 * without the gap, that bit on top, it goes to $0012. The far routine is entered with the carry clear.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderMapPiece(void)
{
    wr8(scratch_a, rd8(scratch_f));
    wr8(scratch_b, order_byte(2));
    wr16(scratch_c, order_word(3));
    wr16(event_pointer, (u16)(rd16(event_pointer) + 5));
    u16 piece = rd16(scratch_c);
    wr16(work_c, (u16)((HI(piece) & 0x80) << 7 | (LO(piece) & 0x7F) << 7 | (HI(piece) & 0x7F)));
    MapPiecesRefreshFar(false);
}

/* The colours start to move: how, and the colour that is reached at the end. */
static void start_colours(u8 how)
{
    ScreenColoursKeep();
    wr8(colour_shift_mode, how);
    wr16(colour_shift_end, order_word(2));
    wr16(colour_shift_now, 0);
    wr16(event_pointer, (u16)(rd16(event_pointer) + 4));
}

/*
 * @routine C1:ED35 EventOrderEffect
 * WHAT IT DOES: Event order $2D: effects of the screen.
 * HOW: By the byte behind it. 0 starts a white flicker, 1 lets it end. 2 shakes the screen down and up,
 * 3 across, 4 stops the shaking. 5, 6 and $80 to $8F move the colours towards the word that follows, in
 * $20, $60 or the low four bits as the way of doing it. 7 marks a movement of colours for its end. 8
 * brings the led hero to the middle of the screen and waits for it. Everything else does nothing.
 * WAITS: no; the wait is a state of the event.
 * Entry: y handed through. Exit: nothing.
 */
void EventOrderEffect(u8 y)
{
    enum { FLICKER = 4, TO_MIDDLE = 8, SHAKE_DOWN = 0xE0, SHAKE_ACROSS = 0x60, WAITS_FOR_MIDDLE = 0x86 };

    u8 effect = rd8(scratch_f);
    if (effect >= 0x80 && effect < 0x90) {
        start_colours(effect & 0x0F);
        return;
    }
    switch (effect) {
    case 0:
        wr8(flicker_step, 0);
        wr8(ground_cosines + 88, rd8(screen_brightness));
        set8(screen_effects, FLICKER);
        break;
    case 1:
        wr8(flicker_step, 1);
        break;
    case 2:
        wr8(screen_shake, SHAKE_DOWN);
        break;
    case 3:
        wr8(screen_shake, SHAKE_ACROSS);
        break;
    case 4:
        wr8(screen_shake, 0);
        break;
    case 5:
        start_colours(0x20);
        return;
    case 6:
        start_colours(0x60);
        return;
    case 7: {
        u8 how = rd8(colour_shift_mode);
        if (how != 0) {
            wr8(colour_shift_mode, how | 0x80);
            pass_two();
            return;
        }
        break;
    }
    case 8:
        set8(screen_effects, TO_MIDDLE);
        wr8(event_state, WAITS_FOR_MIDDLE);
        pass_two();
        return;
    default:
        break;
    }
    pass_two();
    EventRun(y);
}

/*
 * @routine C1:EFB8 EventOrderBackColour
 * WHAT IT DOES: Event order $33: sets colour 0, which is seen where nothing is drawn.
 * HOW: The word behind the order goes into the first place of the palettes.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderBackColour(void)
{
    u8 high = order_byte(2);
    u16 next = (u16)(rd16(event_pointer) + 3);
    wr16(event_pointer, next);
    wr16(screen_palettes, W(high, rd8(scratch_f)));
    EventRun(LO(next));
}

/*
 * @routine C1:F0EC EventOrderSound
 * WHAT IT DOES: Event order $40: an order for the sound program.
 * HOW: The four bytes behind it are handed on.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderSound(void)
{
    wr8(sound_order, rd8(scratch_f));
    wr8(sound_order + 1, order_byte(2));
    wr16(sound_order + 2, order_word(3));
    wr16(event_pointer, (u16)(rd16(event_pointer) + 5));
    SoundOrderDoor();
}

/*
 * @routine C1:F27A EventOrderText
 * WHAT IT DOES: Everything from $50 on in an event is text: hands it to the text reader.
 * HOW: Gives the reader the pointer and the top two bits of $B8, starts it with $48, and sets the state
 * that waits for its end.
 * WAITS: no; the wait is a state of the event.
 * Entry: nothing. Exit: nothing.
 */
void EventOrderText(void)
{
    enum { WAITS_FOR_TEXT = 0x81 };

    wr8(text_pointer, rd8(event_pointer));
    wr8(text_pointer + 1, rd8(event_pointer + 1));
    wr8(text_pointer + 2, rd8(event_pointer + 2));
    wr8(text_mode, rd8(map_header_marks) >> 6);
    wr8(event_text_runs, 1);
    wr8(event_state, WAITS_FOR_TEXT);
}

/*
 * @routine C1:F29C ScreenWindowColoursFar
 * WHAT IT DOES: Puts the colours of the text window in place and clears bit 4 of $E2.
 * HOW: A far door to the routine that follows.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenWindowColoursFar(void)
{
    clear8(screen_effects, 0x10);
    ScreenWindowColours();
}

/*
 * @routine C1:F2AC ScreenWindowColours
 * WHAT IT DOES: Keeps the first seven colours behind colour 0 and copies 40 bytes from C1:F3C9.
 * HOW: The seven words from $0602 go to $DE02; the bytes go to $05D0.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void ScreenWindowColours(void)
{
    enum { TABLE = 0x01F3C9, TABLE_PLACE = 0x7E05D0, TABLE_BYTES = 0x28 };

    for (u32 colour = 0; colour < 14; colour += 2) {
        wr16(map_colours + 2 + colour, rd16(screen_palettes + 2 + colour));
    }
    move_up(TABLE_PLACE, TABLE, TABLE_BYTES);
}
