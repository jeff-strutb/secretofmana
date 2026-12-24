/* The intro: the presenter's name, the logo, the prologue over the picture, and what ends it. */
#include "title/intro.h"

#include "audio/orders.h"
#include "title/scenery.h"
#include "video/video.h"
#include "system/language.h"

enum { FULL_BRIGHT = 15 };

KEEP_HERE TitleIntro title_intro;

/* Makes the picture a step darker every so many frames. DONE at the step to black, which is left to the caller. */
static Progress darken(TitleThread *t, int frames)
{
    enum { DARKER, REST };
    static KEEP_HERE Step step;

    for (;;) {
        if (step_at(&step) == DARKER) {
            if (picture.brightness <= 1)
                return step_end(&step);
            picture.brightness--;
            step_to(&step, REST);
        }
        if (TitleThreadWait(t, frames) == WAITING)
            return WAITING;
        step_to(&step, DARKER);
    }
}

/* Makes it brighter, a step a frame. */
static Progress lighten(TitleThread *t)
{
    enum { BRIGHTER, REST };
    static KEEP_HERE Step step;

    for (;;) {
        if (step_at(&step) == BRIGHTER) {
            if (picture.brightness < FULL_BRIGHT)
                picture.brightness++;
            if (picture.brightness == FULL_BRIGHT)
                return step_end(&step);
            step_to(&step, REST);
        }
        if (TitleThreadWait(t, 1) == WAITING)
            return WAITING;
        step_to(&step, BRIGHTER);
    }
}

/*
 * @routine E0:D0CC TitleIntroSkipThread
 * WHAT IT DOES: The thread a button starts: shows the logo for half a second if it has not been seen yet, fades out and
 * tells the intro.
 * HOW: A slip of the original, kept: the fading out before the logo never sends its last step, so that the screens change
 * at the lowest brightness and not in the dark.
 */
static Progress TitleIntroSkipThread(TitleThread *t)
{
    enum { BEGIN, OLD_SCREEN, LOGO, HOLD, FADE_OUT };

    for (;;) {
        switch (step_at(&t->step)) {
        case BEGIN:
            step_to(&t->step, title_intro.logo_shown ? FADE_OUT : OLD_SCREEN);
            break;
        case OLD_SCREEN:
            if (darken(t, 1) == WAITING)
                return WAITING;
            TitleIntroShowScreen(INTRO_LOGO);
            step_to(&t->step, LOGO);
            break;
        case LOGO:
            if (lighten(t) == WAITING)
                return WAITING;
            step_to(&t->step, HOLD);
            break;
        case HOLD:
            if (TitleThreadWait(t, 30) == WAITING)
                return WAITING;
            step_to(&t->step, FADE_OUT);
            break;
        case FADE_OUT:
            if (darken(t, 4) == WAITING)
                return WAITING;
            picture.brightness = 0;
            TitleMessageSend(t, t->parent, TITLE_EMPTY);
            return step_end(&t->step);
        }
    }
}
const TitlePlan title_skip_plan = { TitleIntroSkipThread, NULL, 0x74 };

/*
 * @routine E0:D1DA TitleIntroFadeOut
 * WHAT IT DOES: Fades the screen out, a step every four frames. While the skipping thread runs it only waits.
 */
static Progress TitleIntroFadeOut(TitleThread *t)
{
    for (;;) {
        if (TitleIntroWait(t, 4) == WAITING)
            return WAITING;
        if (title_intro.broken_off)
            return DONE;
        if (title_intro.skip != NULL)
            continue;
        if (picture.brightness != 0)
            picture.brightness--;
        if (picture.brightness == 0)
            return DONE;
    }
}

/*
 * @routine E0:D20D TitleIntroFadeIn
 * WHAT IT DOES: The other way, up to full brightness.
 */
static Progress TitleIntroFadeIn(TitleThread *t)
{
    for (;;) {
        if (TitleIntroWait(t, 4) == WAITING)
            return WAITING;
        if (title_intro.broken_off)
            return DONE;
        if (title_intro.skip != NULL)
            continue;
        if (picture.brightness < FULL_BRIGHT)
            picture.brightness++;
        if (picture.brightness >= FULL_BRIGHT)
            return DONE;
    }
}

/*
 * @routine E0:D23E TitleIntroOpening
 * WHAT IT DOES: The intro's first part: the presenter's name while the scenery and the sound load, then the logo with its
 * song, over which the makers' names begin.
 */
static Progress TitleIntroOpening(TitleThread *t)
{
    enum { BEGIN, NAME_COMES, SOUND_LOADS, SCENERY_LOADS, NAME_STAYS, NAME_GOES, PAUSE, LOGO_COMES };
    static KEEP_HERE Step step;

    for (;;) {
        switch (step_at(&step)) {
        case BEGIN:
            title_intro.scenery_loaded = false;
            title_intro.scenery = TitleThreadStart(t, &title_scenery_plan);
            TitleIntroShowScreen(INTRO_PRESENTER);
            step_to(&step, NAME_COMES);
            break;
        case NAME_COMES:
            if (TitleIntroFadeIn(t) == WAITING)
                return WAITING;
            if (title_intro.broken_off)
                return step_end(&step);
            step_to(&step, SOUND_LOADS);
            break;
        case SOUND_LOADS:
            if (!title_intro.sound_ready) {
                if (TitleIntroWait(t, 1) == WAITING)
                    return WAITING;
                if (title_intro.broken_off)
                    return step_end(&step);
                break;
            }
            SoundPlaySong(0x2D, 0, 11, 0, 15);
            step_to(&step, SCENERY_LOADS);
            break;
        case SCENERY_LOADS:
            if (!title_intro.scenery_loaded) {
                if (TitleIntroWait(t, 1) == WAITING)
                    return WAITING;
                if (title_intro.broken_off)
                    return step_end(&step);
                break;
            }
            title_intro.scenery_loaded = false;
            TitleMessageSend(t, title_intro.scenery, TITLE_EMPTY);
            step_to(&step, NAME_STAYS);
            break;
        case NAME_STAYS:
            if (TitleIntroWait(t, 270) == WAITING)
                return WAITING;
            if (title_intro.broken_off)
                return step_end(&step);
            step_to(&step, NAME_GOES);
            break;
        case NAME_GOES:
            if (TitleIntroFadeOut(t) == WAITING)
                return WAITING;
            if (title_intro.broken_off)
                return step_end(&step);
            TitleIntroShowScreen(INTRO_LOGO);
            step_to(&step, PAUSE);
            break;
        case PAUSE:
            if (TitleIntroWait(t, 30) == WAITING)
                return WAITING;
            if (title_intro.broken_off)
                return step_end(&step);
            SoundPlaySong(0x2C, 0, 15, 0, 15);
            step_to(&step, LOGO_COMES);
            break;
        case LOGO_COMES:
            if (TitleIntroFadeIn(t) == WAITING)
                return WAITING;
            if (title_intro.broken_off)
                return step_end(&step);
            title_intro.logo_shown = true;
            title_intro.text = TitleThreadStart(t, &title_makers_plan);
            return step_end(&step);
        }
    }
}

/*
 * @routine E0:D3AA TitleIntroStopPicture
 * WHAT IT DOES: Takes the picture's band and all flyers away.
 */
static void TitleIntroStopPicture(void)
{
    video_lines_clear(LINE_MAIN);
    picture.main &= (u8)~(SHOW_1 | SHOW_SPRITES);
    picture.painting.open = 0;
    for (int i = 0; i < INTRO_FLYERS; i++) {
        TitleThreadEnd(title_intro.flyers[i]);
        title_intro.flyers[i] = NULL;
    }
}

/*
 * @routine E0:D40D TitleIntroClosing
 * WHAT IT DOES: The intro's last part: fades out, lets the scenery's thread end and clears up, so that the intro can start
 * again after three seconds.
 */
static Progress TitleIntroClosing(TitleThread *t)
{
    enum { FADE, REST, DARK };
    static KEEP_HERE Step step;

    for (;;) {
        switch (step_at(&step)) {
        case FADE:
            if (TitleIntroFadeOut(t) == WAITING)
                return WAITING;
            if (title_intro.broken_off)
                return step_end(&step);
            step_to(&step, REST);
            break;
        case REST:
            if (TitleIntroWait(t, 4) == WAITING)
                return WAITING;
            if (title_intro.broken_off)
                return step_end(&step);
            TitleMessageSend(t, title_intro.scenery, TITLE_EMPTY);
            title_intro.text = NULL;
            title_intro.scenery = NULL;
            TitleIntroStopPicture();
            step_to(&step, DARK);
            break;
        case DARK:
            if (TitleIntroWait(t, 180) == WAITING)
                return WAITING;
            return step_end(&step);
        }
    }
}

/* The parts of the intro, one after the other: a routine, or a wait, before which ten flyers may start. */
typedef struct IntroPart {
    TitleRoutine play;
    int wait;
    int wait_full;              /* another wait where the whole picture is there, for it scrolls longer; 0: the same */
    bool flyers;
} IntroPart;

static const IntroPart parts[] = {
    { .play = TitleIntroOpening },
    { .wait = 1380 },
    { .play = TitleIntroBandOpen },
    { .wait = 240 },
    { .play = TitleIntroScroll },
    { .wait = 198, .wait_full = 150 },
    { .play = TitleIntroBandWiden },
    { .wait = 300, .flyers = true },
    { .wait = 300, .flyers = true },
    { .wait = 300, .flyers = true },
    { .wait = 300 },
    { .wait = 300, .flyers = true },
    { .wait = 300, .flyers = true },
    { .wait = 300, .flyers = true },
    { .wait = 300 },
    { .play = TitleIntroClosing },
};

/* The intro over and over, until it is broken off. */
static Progress play_intro(TitleThread *t)
{
    enum { BEGIN, GOES_ON };
    static KEEP_HERE Step step;
    static KEEP_HERE int part;

    if (step_at(&step) == BEGIN) {
        part = 0;
        step_to(&step, GOES_ON);
    }
    for (;;) {
        const IntroPart *now = &parts[part];
        int wait = now->wait_full != 0 && TitleSceneryIsWhole() ? now->wait_full : now->wait;

        if ((now->play != NULL ? now->play(t) : TitleIntroWait(t, wait)) == WAITING)
            return WAITING;
        if (title_intro.broken_off)
            return step_end(&step);
        part = part + 1 < COUNT(parts) ? part + 1 : 0;
        if (parts[part].flyers)
            TitleIntroStartSprites(t);
    }
}

/*
 * @routine E0:D54C TitleIntroSoundThread
 * WHAT IT DOES: The thread that starts the sound afresh, tells the intro, and then sends four colours of the text's palette
 * every six frames, until it is ended.
 * HOW: Only the Japanese version turns them round first, so in the other they stand still.
 */
static Progress TitleIntroSoundThread(TitleThread *t)
{
    enum { BEGIN, SEND, REST };
    enum { TEXT_PALETTE = 0, MOVING_FIRST = 8, MOVING = 4 };

    for (;;) {
        switch (step_at(&t->step)) {
        case BEGIN:
            SoundStart();
            TitleMessageSend(t, t->parent, TITLE_EMPTY);
            step_to(&t->step, SEND);
            break;
        case SEND:
            if (japanese)
                TitlePaletteTurnUp(TEXT_PALETTE, MOVING_FIRST, MOVING_FIRST + MOVING - 1);
            TitlePaletteSendPart(TEXT_PALETTE, MOVING_FIRST, MOVING);
            step_to(&t->step, REST);
            break;
        case REST:
            if (TitleThreadWait(t, 6) == WAITING)
                return WAITING;
            step_to(&t->step, SEND);
            break;
        }
    }
}
static const TitlePlan sound_plan = { TitleIntroSoundThread, NULL, 0x72 };

/*
 * @routine E0:CD50 TitleIntroThread
 * @routine E0:D473 TitleIntroRun
 * WHAT IT DOES: The intro's thread: gets sprites and screen ready, starts the sound, plays the intro over and over until a
 * button is pressed, then fades out and ends the threads that are still there.
 * HOW: The original also waits here for the sound to be loaded; it is, since no button is heard before.
 */
static Progress TitleIntroThread(TitleThread *t)
{
    enum { BEGIN, PLAY, FADE_OUT };

    for (;;) {
        switch (step_at(&t->step)) {
        case BEGIN:
            title_intro = (TitleIntro){ 0 };
            TitleSpriteInit(0x0F);
            TitleIntroScreenInit();
            title_intro.sound = TitleThreadStart(t, &sound_plan);
            step_to(&t->step, PLAY);
            break;
        case PLAY:
            if (play_intro(t) == WAITING)
                return WAITING;
            TitleThreadEnd(title_intro.sound);
            step_to(&t->step, FADE_OUT);
            break;
        case FADE_OUT:
            if (TitleIntroFadeOut(t) == WAITING)
                return WAITING;
            TitleThreadEnd(title_intro.scenery);
            TitleThreadEnd(title_intro.text);
            TitleIntroStopPicture();
            return step_end(&t->step);
        }
    }
}
const TitlePlan title_intro_plan = { TitleIntroThread, NULL, 0x70 };
