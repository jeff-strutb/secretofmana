/* The intro: the presenter's name, the logo, the prologue over the picture, and what ends it. */
#include "som.h"

/* The program's own copy of a screen register, lent out by TitleRegisterTake and queued by TitleRegisterQueue. */
#define REGISTER_VALUE (title_record_head + 2)
enum { REG_INIDISP = 0x00, REG_TM = 0x2C, FULL_BRIGHT = 0x0F };

/* A transfer to be made in the vertical blank. */
#define TRANSFER_FROM  (title_record_head + 2)
#define TRANSFER_BANK  (title_record_head + 4)
#define TRANSFER_BYTES (title_record_head + 5)
#define TRANSFER_TO    (title_record_head + 10)
enum { TRANSFER_COLORS = 2 };

/* The two text screens, by their offsets. */
enum { SCREEN_LOGO = 0, SCREEN_PRESENTER = 0x03A0 };

/* The threads that the intro starts, by their entries in bank 7E's table. */
enum {
    THREAD_MAKERS = VER(0x5EAA, 0x5EBB),
    THREAD_SCENERY = VER(0x5F12, 0x5F23),
    THREAD_SOUND = VER(0x649C, 0x64AD)
};

/* The numbers of the threads with sprites, 20 bytes in bank 7F, 0 where there is none. */
enum { SPRITE_THREADS = 0x0318, SPRITE_THREAD_ROOM = 20 };

/* A wait or a step of the intro says in A's low byte whether the intro goes on. */
static bool broken_off(struct r_a16_x16 step)
{
    return LO(step.a) == 0;
}

/* Gives the sound program four bytes: order 1 with a song and its two settings. */
static void start_song(u8 song, u8 setting_1, u8 setting_2)
{
    wr8(sound_order, 1);
    wr8(sound_order + 1, song);
    wr8(sound_order + 2, setting_1);
    wr8(sound_order + 3, setting_2);
    SoundOrderDoor();
}

/*
 * @routine E0:CD50 TitleIntroThread
 * WHAT IT DOES: The intro's thread: gets sprites, scroll, screen and buttons ready, then runs the intro. The
 * program starts it from its table of threads.
 * HOW: One call after the other.
 * WAITS: as the intro does.
 * Entry: nothing. Exit: nothing.
 */
void TitleIntroThread(void)
{
    u16 x;

    TitleSpriteInit(0x0F01);
    TitleScreenAreaSet(0x0000, 0x0100, 0x00E0);
    TitleIntroScreenInit();
    TitleIntroNothing();
    x = TitlePadWatchAdapters();
    TitleIntroRun(x);
    TitlePadWatchAdaptersEnd();
}

/* Takes the brightness down to 0, a step each time the frames have passed. The register's copy that reached 0
   is not queued; its address is handed back. */
static u16 fade_to_dark(u16 frames)
{
    for (;;) {
        u16 copy = TitleRegisterTake(REG_INIDISP).x;

        if (rd8(REGISTER_VALUE + copy) == 0 || dec8(REGISTER_VALUE + copy) == 0) {
            return copy;
        }
        (void)TitleRegisterQueue(copy);
        (void)TitleThreadWait(frames);
    }
}

/*
 * @routine E0:D0CC TitleIntroSkipThread
 * WHAT IT DOES: The thread a button starts: shows the logo if it has not been seen yet, fades out and tells
 * the intro.
 * HOW: Without the logo it fades out a step a frame, puts the logo up, fades in a step a frame and holds it
 * for half a second. Then it fades out a step every four frames and sends an empty message. The copy of the
 * brightness register that reached 0 in the first fade is never queued, so it is lost to the pool, and so is
 * the one found at full brightness if the picture was already bright.
 * WAITS: for frames.
 * Entry: nothing. Exit: nothing.
 */
void TitleIntroSkipThread(void)
{
    struct r_a8_x16 parent;
    struct r_a16_x16 message;

    if (rd8(title_intro_logo_shown) == 0) {
        (void)fade_to_dark(1);
        TitleIntroShowScreen(SCREEN_LOGO);
        for (;;) {
            u16 copy = TitleRegisterTake(REG_INIDISP).x;
            u8 bright;

            if (rd8(REGISTER_VALUE + copy) == FULL_BRIGHT) {
                break;
            }
            bright = (u8)(rd8(REGISTER_VALUE + copy) + 1);
            wr8(REGISTER_VALUE + copy, bright);
            (void)TitleRegisterQueue(copy);
            if (bright == FULL_BRIGHT) {
                break;
            }
            (void)TitleThreadWait(1);
        }
        (void)TitleThreadWait(30);
    }
    (void)TitleRegisterQueue(fade_to_dark(4));

    parent = TitleThreadParent();
    message = TitleMessageTake(parent.x);
    (void)TitleMessageSend(W(HI(message.a), parent.a), message.x);
}

/*
 * @routine E0:D1DA TitleIntroFadeOut
 * WHAT IT DOES: Fades the screen out, a step every four frames, unless the intro is broken off.
 * HOW: Takes the brightness down through the register's copy. While the skipping thread runs it only waits.
 * If the screen is dark to begin with, the copy it borrowed is not given back.
 * WAITS: for frames, through TitleIntroWait.
 * Entry: nothing. Exit: A's low byte 1, and X the register's copy; or A's low byte 0 if the intro was
 * broken off, and X as the wait left it.
 */
struct r_a16_x16 TitleIntroFadeOut(void)
{
    for (;;) {
        struct r_a16_x16 step = TitleIntroWait(4);
        u8 bright;

        if (broken_off(step)) {
            return step;
        }
        if (rd8(title_intro_skip) != 0) {
            continue;
        }
        step = TitleRegisterTake(W(HI(step.a), REG_INIDISP));
        bright = rd8(REGISTER_VALUE + step.x);
        if (bright != 0) {
            bright--;
            wr8(REGISTER_VALUE + step.x, bright);
            step.a = TitleRegisterQueue(step.x);
        }
        if (bright == 0) {
            step.a = W(HI(step.a), 1);
            return step;
        }
    }
}

/*
 * @routine E0:D20D TitleIntroFadeIn
 * WHAT IT DOES: Fades the screen in, a step every four frames, unless the intro is broken off.
 * HOW: As TitleIntroFadeOut, the other way, up to 15.
 * WAITS: for frames, through TitleIntroWait.
 * Entry: nothing. Exit: A's low byte the brightness, and X the register's copy; or A's low byte 0 if the
 * intro was broken off, and X as the wait left it.
 */
struct r_a16_x16 TitleIntroFadeIn(void)
{
    for (;;) {
        struct r_a16_x16 step = TitleIntroWait(4);
        u8 bright;

        if (broken_off(step)) {
            return step;
        }
        if (rd8(title_intro_skip) != 0) {
            continue;
        }
        step = TitleRegisterTake(W(HI(step.a), REG_INIDISP));
        bright = rd8(REGISTER_VALUE + step.x);
        if (bright < FULL_BRIGHT) {
            bright++;
            wr8(REGISTER_VALUE + step.x, bright);
            step.a = TitleRegisterQueue(step.x);
        }
        if (bright >= FULL_BRIGHT) {
            step.a = W(HI(step.a), bright);
            return step;
        }
    }
}

/*
 * @routine E0:D23E TitleIntroOpening
 * WHAT IT DOES: The intro's first part: the presenter's name while the scenery and the sound load, then the
 * logo with its song, over which the makers' names begin.
 * HOW: Starts the scenery's thread, fades the name in, waits until the sound program is there, starts song
 * $2D, and waits for the scenery's news and answers it. After 270 frames it fades out, puts the logo up,
 * starts song $2C, fades in and starts the thread with the names. Each step may be the last.
 * WAITS: for frames, the sound program and the scenery, through TitleIntroWait.
 * Entry: A, whose high byte goes on. Exit: A's low byte 0 if the intro was broken off, else the number of the
 * thread with the names; X as the last routine called leaves it.
 */
struct r_a16_x16 TitleIntroOpening(u16 a)
{
    struct r_a16_x16 step = TitleThreadStart(W(HI(a), 0x7E), THREAD_SCENERY);
    u8 scenery;

    wr8(title_intro_scenery, LO(step.a));
    TitleIntroShowScreen(SCREEN_PRESENTER);
    step = TitleIntroFadeIn();
    if (broken_off(step)) {
        return step;
    }
    while (rd8(title_intro_sound_ready) == 0) {
        step = TitleIntroWait(1);
        if (broken_off(step)) {
            return step;
        }
    }
    start_song(0x2D, 0x0B, 0x0F);
    step = TitleIntroWait(0x7FFF);
    if (broken_off(step)) {
        return step;
    }
    (void)TitleMessageGive(step.a, step.x);
    step = TitleMessageTake(step.x);
    scenery = rd8(title_intro_scenery);
    (void)TitleMessageSend(W(HI(step.a), scenery), step.x);
    step = TitleIntroWait(270);
    if (broken_off(step)) {
        return step;
    }
    step = TitleIntroFadeOut();
    if (broken_off(step)) {
        return step;
    }
    TitleIntroShowScreen(SCREEN_LOGO);
    step = TitleIntroWait(30);
    if (broken_off(step)) {
        return step;
    }
    start_song(0x2C, 0x0F, 0x0F);
    step = TitleIntroFadeIn();
    if (broken_off(step)) {
        return step;
    }
    wr8(title_intro_logo_shown, 1);
    step = TitleThreadStart(W(HI(step.a), 0x7E), THREAD_MAKERS);
    wr8(title_intro_text, LO(step.a));
    return step;
}

/*
 * @routine E0:D3AA TitleIntroStopPicture
 * WHAT IT DOES: Takes the picture's band and all sprites away.
 * HOW: Ends the transfer line by line, switches layer 1 off, and ends each of the 20 threads in the list of
 * those with sprites, empty places too.
 * WAITS: no.
 * Entry: nothing. Exit: A, of which only the high byte means anything, as the last routine called leaves it;
 * X the address after the list.
 */
struct r_a16_x16 TitleIntroStopPicture(void)
{
    struct r_a16_x16 last;
    u16 copy, place;

    TitleTransferGive(rd16(title_intro_band_transfer));
    wr8(title_intro_band_transfer, 0);
    wr8(title_intro_band_transfer + 1, 0);
    copy = TitleRegisterTake(REG_TM).x;
    clear8(REGISTER_VALUE + copy, 0x01);
    last.a = TitleRegisterQueue(copy);
    for (place = SPRITE_THREADS; place < SPRITE_THREADS + SPRITE_THREAD_ROOM; place++) {
        u8 thread = rd8(title_record_head + place);

        last = TitleThreadEnd(W(HI(last.a), thread), place);
        wr8(title_record_head + place, 0);
    }
    last.a = W(HI(last.a), 0);
    last.x = place;
    return last;
}

/*
 * @routine E0:D3EA TitleIntroThreadEnd
 * WHAT IT DOES: What the intro's thread does when it is ended: ends all it had started.
 * HOW: The picture and the sprites if the band is there, then the threads with the text and the scenery. The
 * table of threads names it.
 * WAITS: no.
 * Entry: A, whose high byte goes on. Exit: nothing.
 */
void TitleIntroThreadEnd(u16 a)
{
    struct r_a16_x16 last;
    u8 thread;

    last.a = a;
    last.x = rd16(title_intro_band_transfer);
    if (last.x != 0) {
        last = TitleIntroStopPicture();
    }
    thread = rd8(title_intro_text);
    last = TitleThreadEnd(W(HI(last.a), thread), last.x);
    thread = rd8(title_intro_scenery);
    (void)TitleThreadEnd(W(HI(last.a), thread), last.x);
}

/*
 * @routine E0:D40D TitleIntroClosing
 * WHAT IT DOES: The intro's last part: fades out, lets the scenery's thread end and clears up, so that the
 * intro can start again.
 * HOW: After the fade it sends the scenery an empty message, forgets both threads, takes the picture away and
 * waits three seconds.
 * WAITS: for frames, through TitleIntroWait.
 * Entry: nothing. Exit: A's low byte 0 if the intro was broken off; X as the last wait left it.
 */
struct r_a16_x16 TitleIntroClosing(void)
{
    struct r_a16_x16 step = TitleIntroFadeOut();
    u8 scenery;

    if (broken_off(step)) {
        return step;
    }
    step = TitleIntroWait(4);
    if (broken_off(step)) {
        return step;
    }
    step = TitleMessageTake(step.x);
    scenery = rd8(title_intro_scenery);
    (void)TitleMessageSend(W(HI(step.a), scenery), step.x);
    wr8(title_intro_text, 0);
    wr8(title_intro_scenery, 0);
    (void)TitleIntroStopPicture();
    return TitleIntroWait(180);
}

/* The intro over and over, until it is broken off. Hands back what the last step did. */
static struct r_a16_x16 play_intro(u16 a)
{
    struct r_a16_x16 step;

    do {
        int round, group;

        step = TitleIntroOpening(a);
        if (broken_off(step)) {
            return step;
        }
        step = TitleIntroWait(1380);
        if (broken_off(step)) {
            return step;
        }
        step = TitleIntroBandOpen(step.x);
        if (broken_off(step)) {
            return step;
        }
        step = TitleIntroWait(240);
        if (broken_off(step)) {
            return step;
        }
        step = TitleIntroScroll();
        if (broken_off(step)) {
            return step;
        }
        step = TitleIntroWait(VER(198, 150));
        if (broken_off(step)) {
            return step;
        }
        step = TitleIntroBandWiden(step.x);
        if (broken_off(step)) {
            return step;
        }
        for (round = 0; round < 2; round++) {
            for (group = 0; group < 3; group++) {
                TitleIntroStartSprites();
                step = TitleIntroWait(300);
                if (broken_off(step)) {
                    return step;
                }
            }
            step = TitleIntroWait(300);
            if (broken_off(step)) {
                return step;
            }
        }
        step = TitleIntroClosing();
        a = step.a;
    } while (!broken_off(step));
    return step;
}

/*
 * @routine E0:D473 TitleIntroRun
 * WHAT IT DOES: Plays the intro over and over until a button is pressed, then clears up.
 * HOW: Starts the thread that loads the sound program, stops for good on a 50 Hz console, and goes through
 * the parts: opening, prologue over the picture's band, the scroll, the wider band, and six groups of ten
 * sprites. Afterwards it fades out, waits until the sound program is loaded if it is not yet, and ends the
 * threads that are still there. The sound's thread is ended twice, the second time under number 0, if it
 * was ready.
 * WAITS: for frames, a button and the sound program, through TitleIntroWait.
 * Entry: X, which is not used. Exit: nothing.
 */
void TitleIntroRun(u16 unused)
{
    struct r_a16_x16 last = TitleThreadStart(0x007E, THREAD_SOUND);
    u8 thread;

    (void)unused;
    wr8(title_intro_sound, LO(last.a));
    wr8(title_intro_sound_ready, 0);
    TitleIntroCheckConsole();
    last = play_intro(last.a);

    if (rd8(title_intro_sound_ready) != 0) {
        thread = rd8(title_intro_sound);
        (void)TitleThreadEnd(W(HI(last.a), thread), last.x);
        wr8(title_intro_sound, 0);
    }
    last = TitleIntroFadeOut();
    while (rd8(title_intro_sound_ready) == 0) {
        last = TitleIntroWait(1);
    }
    thread = rd8(title_intro_sound);
    last = TitleThreadEnd(W(HI(last.a), thread), last.x);
    thread = rd8(title_intro_scenery);
    if (thread != 0) {
        last = TitleThreadEnd(W(HI(last.a), thread), last.x);
        thread = rd8(title_intro_text);
        (void)TitleThreadEnd(W(HI(last.a), thread), last.x);
    }
    (void)TitleIntroStopPicture();
}

/*
 * @routine E0:D54C TitleIntroSoundThread
 * WHAT IT DOES: The thread that loads the sound program, tells the intro when it is there, and then keeps
 * four colors of the text's palette moving. The intro starts it from the table of threads.
 * HOW: Order $F0 goes to the sound program's first entry, which returns when all is loaded. The intro gets an
 * empty message. Once the text's palette is there, colors 8 to 11 of it are sent every six frames; only the
 * Japanese version has TitlePaletteTurnUp turn them round first, so in the US version they stand still.
 * WAITS: for the sound program, then for ever, frame by frame.
 * Entry: nothing. Exit: none.
 */
void TitleIntroSoundThread(void)
{
    enum { MOVING_FIRST = 8, MOVING_BYTES = 8 };
    struct r_a8_x16 parent;
    u16 message;

    wr16(sound_order, 0x00F0);
    SoundStartDoor();
    parent = TitleThreadParent();
    message = TitleMessageTake(parent.x).x;
    (void)TitleMessageSend(parent.a, message);

    while (rd16(title_intro_palette) == 0) {
        (void)TitleThreadWait(1);
    }
    for (;;) {
        u16 transfer;
#if JP
        TitlePaletteTurnUp(0x0B08, rd16(title_intro_palette));
#endif
        transfer = TitleTransferTake(TRANSFER_COLORS);
        wr16(TRANSFER_FROM + transfer, (u16)(rd16(title_intro_palette) + MOVING_FIRST * 2));
        wr16(TRANSFER_BYTES + transfer, MOVING_BYTES);
        wr8(TRANSFER_TO + transfer, MOVING_FIRST);
        wr8(TRANSFER_BANK + transfer, 0x7F);
        (void)TitleTransferAsk(transfer);
        (void)TitleThreadWait(6);
    }
}

/*
 * @routine E0:D5B1 TitleIntroSoundThreadTail
 * WHAT IT DOES: Nothing: the end of TitleIntroSoundThread, which its endless loop never reaches.
 * HOW: The original pulls the saved registers here and returns.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleIntroSoundThreadTail(void)
{
}

/*
 * @routine E0:D5B5 TitleIntroSoundThreadEnd
 * WHAT IT DOES: What the sound's thread does when it is ended: nothing.
 * HOW: Returns. The table of threads names it.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void TitleIntroSoundThreadEnd(void)
{
}
