/* Waiting in the intro: every wait takes in what the other threads and the buttons have to say. */
#include "title/intro.h"

#include "audio/orders.h"
#include "input/controls.h"

/*
 * @routine E0:CFE2 TitleIntroSceneryMessage
 * WHAT IT DOES: Takes in a message of the scenery's thread.
 * HOW: In the original its news ends the wait it meets. There the picture takes many seconds to unpack, here it is there
 * at once and would end a wait far too early: that its colours are loaded is noted, and that the picture is done needs no
 * note, for the intro answers it at its closing in any case.
 */
static void TitleIntroSceneryMessage(TitleWord word)
{
    if (word == TITLE_SCENERY_LOADED)
        title_intro.scenery_loaded = true;
}

/*
 * @routine E0:D023 TitleIntroSpriteMessage
 * WHAT IT DOES: Takes a flyer that has said it is done off the list.
 */
static void TitleIntroSpriteMessage(const TitleThread *from)
{
    for (int i = 0; i < INTRO_FLYERS; i++) {
        if (title_intro.flyers[i] == from) {
            title_intro.flyers[i] = NULL;
            return;
        }
    }
}

/*
 * @routine E0:D051 TitleIntroStartSprites
 * WHAT IT DOES: Starts ten flyers.
 * HOW: Each goes to the next free place of the list, also one for which no thread was free: it leaves its place empty.
 * The places suffice: a flyer is over within 560 frames, so when ten more start only the ten before can still be there.
 */
void TitleIntroStartSprites(TitleThread *t)
{
    enum { STARTED = 10 };
    int place = 0;

    for (int i = 0; i < STARTED; i++) {
        TitleThread *flyer = TitleThreadStart(t, &title_flyer_plan);

        while (title_intro.flyers[place] != NULL)
            place++;
        title_intro.flyers[place++] = flyer;
    }
}

/*
 * @routine E0:D081 TitleIntroTextMessage
 * WHAT IT DOES: Takes in a message of the thread that writes the prologue or the names of the makers: lets it begin, or
 * forgets it when it is done.
 */
static void TitleIntroTextMessage(TitleThread *t, TitleWord word)
{
    if (word == TITLE_TEXT_READY)
        TitleMessageSend(t, title_intro.text, TITLE_EMPTY);
    else
        title_intro.text = NULL;
}

/*
 * @routine E0:D0AE TitleIntroSoundMessage
 * WHAT IT DOES: The sound is loaded; from now on every button but the directions counts.
 */
static void TitleIntroSoundMessage(TitleThread *t)
{
    TitlePadTake(t, BUTTON_A | BUTTON_B | BUTTON_X | BUTTON_Y | BUTTON_L | BUTTON_R | BUTTON_START | BUTTON_SELECT);
    title_intro.sound_ready = true;
}

/*
 * @routine E0:D14C TitleIntroSkip
 * WHAT IT DOES: Breaks the intro off after a button: fades the music out and starts the thread that shows the logo and
 * fades the picture out. No further button is heard.
 */
static void TitleIntroSkip(TitleThread *t)
{
    if (title_intro.skip != NULL)
        return;
    SoundFadeMusic(2, 0);
    title_intro.skip = TitleThreadStart(t, &title_skip_plan);
    TitlePadGive(t);
}

/* A message of any thread but the skipping one. */
static void take_in(TitleThread *t, const TitleMessage *message)
{
    if (message->from == title_intro.text)
        TitleIntroTextMessage(t, message->word);
    else if (message->from == title_intro.sound)
        TitleIntroSoundMessage(t);
    else if (message->from == title_intro.scenery)
        TitleIntroSceneryMessage(message->word);
    else
        TitleIntroSpriteMessage(message->from);
}

/*
 * @routine E0:D17F TitleIntroWait
 * WHAT IT DOES: Waits a number of frames, taking in all messages that come. The end of the skipping thread ends the wait
 * and breaks the intro off, as does a button when there is no thread left to do the skipping.
 */
Progress TitleIntroWait(TitleThread *t, int frames)
{
    enum { WHOLE, REST };
    static KEEP_HERE Step step;

    for (;;) {
        if ((step_at(&step) == WHOLE ? TitleThreadWait(t, frames) : TitleThreadWaitRest(t)) == WAITING)
            return WAITING;
        title_intro.broken_off = false;
        if (t->got.kind == TITLE_TIME_UP)
            return step_end(&step);
        if (t->got.kind == TITLE_BUTTON) {
            TitleIntroSkip(t);
            title_intro.broken_off = title_intro.skip == NULL;
        } else if (t->got.from == title_intro.skip) {
            title_intro.skip = NULL;
            title_intro.broken_off = true;
        } else {
            take_in(t, &t->got);
        }
        if (title_intro.broken_off)
            return step_end(&step);
        step_to(&step, REST);
    }
}
