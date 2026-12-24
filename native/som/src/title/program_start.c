/* How the title program starts, what it does in every frame, and what follows it. */
#include "title/program.h"

#include "menu/ring_open.h"
#include "menu/text.h"
#include "menu/text_start.h"
#include "save/save.h"
#include "video/video.h"

/*
 * @routine E0:BFDA TitleRegisterSetStart
 * WHAT IT DOES: Everything off, no sums of colours, no windows, brightness 0.
 */
static void start_picture(void)
{
    video_screen(SCREEN_TITLE);
    picture.mode = 1;
    picture.text_in_front = true;
    picture.dark = false;
    picture.direct_colours = false;
    picture.brightness = 0;
    picture.main = 0;
    picture.sub = 0;
    picture.mosaic = 1;
    picture.mosaic_layers = 0;
    for (int i = 0; i < COUNT(picture.window); i++)
        picture.window[i].left = picture.window[i].right = 0;
    for (int i = 0; i < COUNT(picture.window_use); i++)
        picture.window_use[i] = (WindowUse){ 0 };
    picture.window_main = 0;
    picture.window_sub = 0;
    video_sums(0);
    picture.add_sub_screen = false;
    picture.clip = NOWHERE;
    picture.prevent = EVERYWHERE;
    picture.fixed_colour = 0;
    picture.painting.open = 0;
}

/*
 * @routine E0:AD75 TitleProgramInit
 * WHAT IT DOES: Sets the program up and starts its first thread.
 */
static void TitleProgramInit(const TitlePlan *plan)
{
    start_picture();
    TitleRandomSeed(save_title_seed());
    TitleThreadInit();
    TitlePadInit();
    TitlePaletteInit();
    TitleSpriteInit(0);         /* none is shown until the first thread sets them up */
    TitleThreadStart(NULL, plan);
}

/*
 * @routine E0:A266 TitleInterrupt
 * WHAT IT DOES: One frame of the program. DONE when the last thread is over.
 * HOW: In the first frame the threads only start; from then on the timers and the pads come before them.
 */
static Progress run_program(const TitlePlan *plan)
{
    enum { BEGIN, RUNS };
    static KEEP_HERE Step step;

    switch (step_at(&step)) {
    case BEGIN:
        TitleProgramInit(plan);
        step_to(&step, RUNS);
        break;
    case RUNS:
        TitleTimersCount();
        TitlePadReadAll();
        TitleThreadBury();
        break;
    }
    if (!TitleThreadRunAll())
        return step_end(&step);
    TitleSpriteSend();
    return WAITING;
}

/*
 * @routine E0:AF0B TitleProgramIntro
 */
Progress TitleProgramIntro(void)
{
    if (run_program(&title_intro_plan) == WAITING)
        return WAITING;
    TextInit();
    RingStartGame();
    flow_next(MenuTitleChoice);
    return DONE;
}

/*
 * @routine E0:AF28 TitleProgramSky
 * WHAT IT DOES: The sky. Its threads never end, so the intro, which the original would go on with, does not follow.
 */
Progress TitleProgramSky(void)
{
    return run_program(&title_sky_plan);
}
