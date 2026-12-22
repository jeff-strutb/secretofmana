/* Waiting in the intro: every wait takes in what the other threads and the buttons have to say. */
#include "som.h"

/* A message between threads. */
#define MESSAGE_SENDER (title_record_head + 2)
#define MESSAGE_KIND   (title_record_head + 3)
#define MESSAGE_VALUE  (title_record_head + 4)
enum { KIND_GO_ON = 1 };

/* The numbers of the threads with sprites, 20 bytes in bank 7F, 0 where there is none. */
enum { SPRITE_THREADS = 0x0318, SPRITE_THREAD_ROOM = 20 };

/* What the wait says in A's low byte. */
enum { BROKEN_OFF = 0 };

/*
 * @routine E0:CFE2 TitleIntroSceneryMessage
 * WHAT IT DOES: Takes in a message of the scenery's thread.
 * HOW: Kinds 1, 2 and 4 are news for the one who waits (the thread sends 2 when all is loaded and 4 at its
 * end). Any other is answered with an empty message, marked to go on if its value was 4.
 * WAITS: no.
 * Entry: the message. Exit: the kind in the low byte if it is news, else 0.
 */
u16 TitleIntroSceneryMessage(u16 message)
{
    u8 kind = rd8(MESSAGE_KIND + message);
    u8 value = rd8(MESSAGE_VALUE + message);
    u16 a = TitleMessageGive(W(HI(stack_now()), value), message);
    struct r_a16_x16 answer;
    u8 thread;

    if (kind == 1 || kind == 2 || kind == 4) {
        return W(HI(a), kind);
    }
    answer = TitleMessageTake(message);
    if (value == 4) {
        wr8(MESSAGE_KIND + answer.x, KIND_GO_ON);
    }
    thread = rd8(title_intro_scenery);
    a = TitleMessageSend(W(HI(answer.a), thread), answer.x).a;
    return W(HI(a), 0);
}

/*
 * @routine E0:D023 TitleIntroSpriteMessage
 * WHAT IT DOES: Takes a thread that has said it is done off the list of threads with sprites.
 * HOW: Gives the message back and clears the sender's number where it first stands in the list.
 * WAITS: no.
 * Entry: the message. Exit: nothing.
 */
void TitleIntroSpriteMessage(u16 message)
{
    u8 sender = rd8(MESSAGE_SENDER + message);
    u16 place;

    (void)TitleMessageGive(sender, message);
    for (place = SPRITE_THREADS; place < SPRITE_THREADS + SPRITE_THREAD_ROOM; place++) {
        if (sender == rd8(title_record_head + place)) {
            wr8(title_record_head + place, 0);
            return;
        }
    }
}

/*
 * @routine E0:D051 TitleIntroStartSprites
 * WHAT IT DOES: Starts ten threads that each move a sprite across the screen.
 * HOW: Each one's number goes into the next free place of the list. The search is not kept inside the list's
 * 20 places.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleIntroStartSprites(void)
{
    enum { STARTED = 10, THREAD = VER(0x5F1C, 0x5F2D) };
    u16 place = SPRITE_THREADS;
    int i;

    for (i = 0; i < STARTED; i++) {
        u8 thread = LO(TitleThreadStart(0x007E, THREAD).a);

        while (rd8(title_record_head + place) != 0) {
            place = (u16)(place + 1);
        }
        wr8(title_record_head + place, thread);
        place = (u16)(place + 1);
    }
}

/*
 * @routine E0:D081 TitleIntroTextMessage
 * WHAT IT DOES: Takes in a message of the thread that writes the prologue or the names of the makers.
 * HOW: Kind 1 asks for the text layer: the answer carries its buffer's address. Any other kind says that the
 * thread is done, and its number is forgotten.
 * WAITS: no.
 * Entry: the message. Exit: nothing.
 */
void TitleIntroTextMessage(u16 message)
{
    u8 kind = rd8(MESSAGE_KIND + message);

    (void)TitleMessageGive(kind, message);
    if (kind == 1) {
        u16 answer = TitleMessageTake(message).x;
        u16 buffer = rd16(title_intro_buffer);
        u8 thread;

        wr16(MESSAGE_VALUE + answer, buffer);
        thread = rd8(title_intro_text);
        (void)TitleMessageSend(W(HI(buffer), thread), answer);
    } else {
        wr8(title_intro_text, 0);
    }
}

/*
 * @routine E0:D0AE TitleIntroSoundMessage
 * WHAT IT DOES: Takes in the message that the sound program is loaded; from now on buttons count.
 * HOW: Gives the message back, takes all five pads for this thread and sets which of their buttons are heard,
 * then raises the flag the intro waits for.
 * WAITS: no.
 * Entry: A, whose high byte goes on; the message. Exit: nothing.
 */
void TitleIntroSoundMessage(u16 a, u16 message)
{
    enum { ALL_PADS = 5, BUTTONS = 0xF0F0 };

    a = TitleMessageGive(a, message);
    a = TitlePadTake(W(HI(a), ALL_PADS), message);
    TitlePadWantPressed(W(HI(a), ALL_PADS), BUTTONS);
    wr8(title_intro_sound_ready, 1);
}

/*
 * @routine E0:D14C TitleIntroSkip
 * WHAT IT DOES: Breaks the intro off after a button: starts the thread that brings the logo up and fades out.
 * HOW: Only once; if that thread is there already nothing is done. If the sound program is loaded it first
 * gets order $80 with $20. The pads are given back, so that no further button is heard.
 * WAITS: no.
 * Entry: A, whose high byte goes on; X. Exit: A, of which only the high byte means anything, and X, as the
 * last routine called leaves them.
 */
struct r_a16_x16 TitleIntroSkip(u16 a, u16 x)
{
    enum { ALL_PADS = 5, THREAD = VER(0x6492, 0x64A3) };
    u8 thread = rd8(title_intro_skip);
    struct r_a16_x16 last;

    if (thread != 0) {
        last.a = W(HI(a), thread);
        last.x = x;
        return last;
    }
    if (rd8(title_intro_sound_ready) != 0) {
        wr8(sound_order, 0x80);
        wr8(sound_order + 1, 0x20);
        SoundOrderDoor();
    }
    last = TitleThreadStart(0x007E, THREAD);
    wr8(title_intro_skip, LO(last.a));
    return TitlePadGive(W(HI(last.a), ALL_PADS), last.x);
}

/*
 * @routine E0:D17F TitleIntroWait
 * WHAT IT DOES: Waits a number of frames, taking in all messages that come, and says how the wait ended.
 * HOW: The first wait has the time limit, those after a message only see what else is there. The sender
 * decides who takes a message: the text's thread, the skipping thread, the sound's, the scenery's, or else a
 * sprite's. A button starts the skipping thread, and the end of that thread ends the wait with 0; its message
 * is not given back.
 * WAITS: for the frames to pass, a message or a button.
 * Entry: the frames, 0 for only what is there now. Exit: A's low byte 0 if the intro is broken off, 1 when
 * the time is up, or the kind of the scenery's news; X 0, or the message of the skipping thread, or as
 * TitleIntroSkip leaves it.
 */
struct r_a16_x16 TitleIntroWait(u16 frames)
{
    struct r_a16_x16 got = TitleWaitOrButton(frames);

    for (;;) {
        if (got.x == 0) {
            if (LO(got.a) != 0) {
                return got;
            }
            got = TitleIntroSkip(got.a, got.x);
            if (rd8(title_intro_skip) == 0) {
                got.a = W(HI(got.a), BROKEN_OFF);
                return got;
            }
        } else {
            u8 sender = rd8(MESSAGE_SENDER + got.x);

            if (sender == rd8(title_intro_text)) {
                TitleIntroTextMessage(got.x);
            } else if (sender == rd8(title_intro_skip)) {
                wr8(title_intro_skip, 0);
                got.a = W(HI(got.a), BROKEN_OFF);
                return got;
            } else if (sender == rd8(title_intro_sound)) {
                TitleIntroSoundMessage(W(HI(got.a), sender), got.x);
            } else if (sender == rd8(title_intro_scenery)) {
                u16 news = TitleIntroSceneryMessage(got.x);

                if (LO(news) != 0) {
                    got.a = news;
                    got.x = 0;
                    return got;
                }
            } else {
                TitleIntroSpriteMessage(got.x);
            }
        }
        got = TitleWaitOrButton(0);
    }
}
