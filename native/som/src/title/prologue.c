/*
 * The threads that write the prologue and the makers' names into the intro's text layer, and the lines of the screen on
 * which the text's three colours, 4 to 6 of the palette, fade.
 */
#include "title/intro.h"

#include "video/video.h"

enum { TEXT_COLOUR = 4 };
enum { FULL = FADE_STEPS - 1 };

/* the text layer's rows */
enum { STRIP_ROW = 2, MAKERS_ROW = 17, FIRST_ROW = 18, NEW_ROW = 26 };

/* Lines of the screen. The prologue's text comes out of the dark over the 8 lines from COMES on and goes back into it over
   the 8 from LEAVES on; on the lines beside these it is hidden. */
enum {
    STRIP_LINE = 15, STRIP_LINES = 8,
    ROLL_LINE = 151, ROLL_LINES = 56,
    COMES_HIDDEN = 143, COMES = 151,
    LEAVES = 199, LEAVES_HIDDEN = 207, LEAVES_END = 215,
    MAKERS_LINE = 135, MAKERS_LINES = 8
};

static bool fading;             /* the colours go line by line */

/* The text that rolls up. */
static struct {
    const u8 *text;
    int line;                   /* how many lines have come up */
    int strip;                  /* the step of its fading the strip near the top shows */
} prologue;

static u16 faded(int colour, int step) { return title_tables()->fade[colour][step]; }

static void colour_lines(int first, int count, int step)
{
    for (int line = first; line < first + count; line++)
        for (int colour = 0; colour < FADE_COLOURS; colour++)
            video_line_colour(line, TEXT_COLOUR + colour, faded(colour, step));
}

/*
 * @routine E0:88CF TitleTextColorTableGive
 * WHAT IT DOES: The text's colours are the same on all lines again.
 * HOW: They stay as the lowest lines had them. Two of them differ a little from those the letters were loaded with, so
 * the presenter's name does not look quite the same when the intro starts again; it is so in the original too.
 */
static void TitleTextColorTableGive(void)
{
    video_line_colours_clear();
    for (int colour = 0; colour < FADE_COLOURS; colour++) {
        u16 full = faded(colour, FULL);

        video_colours(TEXT_COLOUR + colour, 1, &full);
    }
}

/* Cuts the text out of the main screen on some lines, all but the first column, or lets it be seen there. */
static void hide_lines(int first, int count, bool hidden)
{
    video_lines_same(LINE_WINDOW_1_RIGHT, first, count, hidden ? 0 : 255);
}

/* Shows the text on some lines as light that is added to the picture. */
static void add_lines(int first, int count, bool added)
{
    video_lines_same(LINE_SUB, first, count, added ? SHOW_2 : 0);
}

static void roll_to(int y)
{
    video_lines_same(LINE_SCROLL_Y_2, ROLL_LINE, ROLL_LINES, y);
}

/*
 * @routine E0:8B15 TitlePrologueStripColors
 * WHAT IT DOES: Gives the strip near the top of the prologue's screen one step of its fading.
 */
static void TitlePrologueStripColors(int step)
{
    prologue.strip = step;
    colour_lines(STRIP_LINE, STRIP_LINES, step);
}

/* The lines on which the text comes out of the dark, and those on which it goes back. */
static void colour_ramps(void)
{
    for (int i = 0; i < RAMP_LINES; i++) {
        for (int colour = 0; colour < FADE_COLOURS; colour++) {
            u16 value = title_tables()->ramp[colour][i];

            video_line_colour(COMES + i, TEXT_COLOUR + colour, value);
            video_line_colour(LEAVES + RAMP_LINES - 1 - i, TEXT_COLOUR + colour, value);
        }
    }
}

/*
 * @routine E0:88E7 TitlePrologueTablesStart
 * @routine E0:886E TitlePrologueColorTable
 * WHAT IT DOES: Sets the screen up for the prologue: its text rolls in the lower part, growing out of the dark and going
 * back into it, and a strip of eight lines near the top fades on its own.
 * HOW: Where the text is to fade it is cut out of the main screen and its light added to the picture instead. The window
 * that cuts is turned inside out: it covers all but the columns up to its right edge.
 */
static void TitlePrologueTablesStart(void)
{
    fading = true;
    video_lines_same(LINE_SCROLL_Y_2, 0, LINES, 0);

    colour_lines(0, LINES, FULL);
    TitlePrologueStripColors(0);
    colour_ramps();

    add_lines(0, LINES, false);
    add_lines(STRIP_LINE, STRIP_LINES, true);
    add_lines(COMES, RAMP_LINES, true);
    add_lines(LEAVES, LEAVES_HIDDEN - LEAVES, true);
    hide_lines(0, LINES, false);
    hide_lines(STRIP_LINE, STRIP_LINES, true);
    hide_lines(COMES_HIDDEN, COMES + RAMP_LINES - COMES_HIDDEN, true);
    hide_lines(LEAVES, LEAVES_END - LEAVES, true);

    picture.window[0].left = 0;
    picture.window[0].right = 255;
    picture.window_use[1] = (WindowUse){ .first = true, .first_outside = true };
    picture.window_main = SHOW_2;
    picture.clip = NOWHERE;
    picture.prevent = NOWHERE;
    picture.add_sub_screen = true;
    picture.subtract = false;
    picture.half = false;
    picture.sum_layers = SHOW_1 | SHOW_SPRITES | SHOW_BACK;
}

/*
 * @routine E0:8CA6 TitlePrologueTablesStop
 * WHAT IT DOES: Undoes what TitlePrologueTablesStart set up, if it did.
 */
static void TitlePrologueTablesStop(void)
{
    if (!fading)
        return;
    fading = false;
    video_lines_clear(LINE_SCROLL_Y_2);
    video_lines_clear(LINE_SUB);
    video_lines_clear(LINE_WINDOW_1_RIGHT);
    TitleTextColorTableGive();

    picture.window_use[1] = (WindowUse){ 0 };
    picture.window_main = 0;
    picture.prevent = EVERYWHERE;
    picture.add_sub_screen = false;
    picture.sum_layers = 0;
}

/*
 * @routine E0:8AB5 TitleMakersTablesStart
 * @routine E0:8A54 TitleMakersColorTable
 * WHAT IT DOES: Sets up the colours for the makers' names: eight lines of the screen fade by themselves.
 */
static void TitleMakersTablesStart(void)
{
    fading = true;
    colour_lines(0, LINES, FULL);
    colour_lines(MAKERS_LINE, MAKERS_LINES, 0);
}

/*
 * @routine E0:8B5D TitleMakersLineColors
 * WHAT IT DOES: Gives the line with a maker's name one step of its fading.
 */
static void TitleMakersLineColors(int step)
{
    colour_lines(MAKERS_LINE, MAKERS_LINES, step);
}

/*
 * @routine E0:8DAC TitleMakersTablesStop
 */
static void TitleMakersTablesStop(void)
{
    if (!fading)
        return;
    fading = false;
    TitleTextColorTableGive();
}

/* Moves the text up by 8 dots while the strip fades in over 32 steps of two frames: a dot every fourth step. */
static Progress fade_strip(TitleThread *t)
{
    enum { BEGIN, FADE };
    static Step step;
    static int steps;

    if (step_at(&step) == BEGIN) {
        steps = 0;
        step_to(&step, FADE);
    }
    while (steps < FADE_STEPS) {
        if (TitleThreadWait(t, 2) == WAITING)
            return WAITING;
        TitlePrologueStripColors(steps++);
        roll_to(steps / 4 - 8);
    }
    return step_end(&step);
}

/* Moves it up by 8 dots, one every eight frames. */
static Progress roll_line(TitleThread *t)
{
    enum { BEGIN, ROLL };
    static Step step;
    static int y;

    if (step_at(&step) == BEGIN) {
        y = -8;
        step_to(&step, ROLL);
    }
    while (y != 0) {
        if (TitleThreadWait(t, 8) == WAITING)
            return WAITING;
        roll_to(++y);
    }
    return step_end(&step);
}

/*
 * @routine E0:8BA5 TitlePrologueScrollLine
 * WHAT IT DOES: Moves the prologue's text up by one line. From line 38 on the strip near the top fades in with it once and
 * then stands without the fading, switched over to the main screen.
 * HOW: The row of text the strip shows is made blank before. Only the Japanese text has so many lines, 41; the other has
 * 36. The original would fade the strip out again at line 43, which neither text reaches.
 */
static Progress TitlePrologueScrollLine(TitleThread *t)
{
    enum { BEGIN, FADE_IN_WAIT, FADE_IN, ROLL_WAIT, ROLL };
    enum { LINE_FADE_IN = 38 };
    static Step step;

    for (;;) {
        switch (step_at(&step)) {
        case BEGIN:
            step_to(&step, ROLL_WAIT);
            if (++prologue.line >= LINE_FADE_IN) {
                if (prologue.strip != FULL) {
                    TitleTextBlankLine(STRIP_ROW);
                    TitleTextSend();
                    step_to(&step, FADE_IN_WAIT);
                } else {
                    hide_lines(STRIP_LINE, STRIP_LINES, false);
                    add_lines(STRIP_LINE, STRIP_LINES, false);
                }
            }
            break;
        case FADE_IN_WAIT:
            if (TitleThreadWait(t, 1) == WAITING)
                return WAITING;
            roll_to(-8);
            step_to(&step, FADE_IN);
            break;
        case FADE_IN:
            if (fade_strip(t) == WAITING)
                return WAITING;
            return step_end(&step);
        case ROLL_WAIT:
            if (TitleThreadWait(t, 1) == WAITING)
                return WAITING;
            roll_to(-8);
            step_to(&step, ROLL);
            break;
        case ROLL:
            if (roll_line(t) == WAITING)
                return WAITING;
            return step_end(&step);
        }
    }
}

/* The prologue's text a row up, and its next line below, where it cannot be seen yet. */
static void next_line(void)
{
    TitleTextRowsUp(FIRST_ROW, NEW_ROW - FIRST_ROW);
    prologue.text = TitleTextWriteLine(prologue.text, NEW_ROW);
    TitleTextSend();
}

/*
 * @routine E0:8D1A TitlePrologueThread
 * WHAT IT DOES: The thread that rolls the prologue over the intro's picture. It asks the intro before it begins, and says
 * so when it is done.
 */
static Progress TitlePrologueThread(TitleThread *t)
{
    enum { BEGIN, ASK, ROLL };

    for (;;) {
        switch (step_at(&t->step)) {
        case BEGIN:
            fading = false;
            prologue.line = 0;
            TitleMessageSend(t, t->parent, TITLE_TEXT_READY);
            step_to(&t->step, ASK);
            break;
        case ASK:
            if (TitleMessageWait(t) == WAITING)
                return WAITING;
            TitlePrologueTablesStart();
            prologue.text = data_at(SET_TITLE_PROLOGUE, 0);
            next_line();
            step_to(&t->step, ROLL);
            break;
        case ROLL:
            if (TitlePrologueScrollLine(t) == WAITING)
                return WAITING;
            if (prologue.text != NULL) {
                next_line();
                break;
            }
            TitlePrologueTablesStop();
            TitleMessageSend(t, t->parent, TITLE_TEXT_DONE);
            return step_end(&t->step);
        }
    }
}

/*
 * @routine E0:8DA0 TitlePrologueThreadEnd
 */
static Progress TitlePrologueThreadEnd(TitleThread *t)
{
    (void)t;
    TitlePrologueTablesStop();
    return DONE;
}
const TitlePlan title_prologue_plan = { TitlePrologueThread, TitlePrologueThreadEnd, 0x78 };

/*
 * @routine E0:8DCD TitleMakersThread
 * WHAT IT DOES: The thread that shows the names of the game's makers, one line after the other in the same place: each
 * fades in over 31 frames, stays, and fades out.
 */
static Progress TitleMakersThread(TitleThread *t)
{
    enum { BEGIN, ASK, FIRST_WAIT, NEXT, FADE_IN, STAY, FADE_OUT, LAST_WAIT };
    static const u8 *text;
    static int fade;

    for (;;) {
        switch (step_at(&t->step)) {
        case BEGIN:
            fading = false;
            TitleMessageSend(t, t->parent, TITLE_TEXT_READY);
            step_to(&t->step, ASK);
            break;
        case ASK:
            if (TitleMessageWait(t) == WAITING)
                return WAITING;
            step_to(&t->step, FIRST_WAIT);
            break;
        case FIRST_WAIT:
            if (TitleThreadWait(t, 60) == WAITING)
                return WAITING;
            TitleMakersTablesStart();
            text = data_at(SET_TITLE_MAKERS, 0);
            step_to(&t->step, NEXT);
            break;
        case NEXT:
            text = TitleTextWriteLine(text, MAKERS_ROW);
            if (text == NULL)
                TitleTextBlankLine(MAKERS_ROW);
            TitleTextSend();
            fade = 0;
            step_to(&t->step, text != NULL ? FADE_IN : LAST_WAIT);
            break;
        case FADE_IN:
            if (TitleThreadWait(t, 1) == WAITING)
                return WAITING;
            TitleMakersLineColors(++fade);
            if (fade == FULL)
                step_to(&t->step, STAY);
            break;
        case STAY:
            if (TitleThreadWait(t, JP ? 180 : 240) == WAITING)
                return WAITING;
            step_to(&t->step, FADE_OUT);
            break;
        case FADE_OUT:
            if (TitleThreadWait(t, 1) == WAITING)
                return WAITING;
            TitleMakersLineColors(--fade);
            if (fade == 0)
                step_to(&t->step, NEXT);
            break;
        case LAST_WAIT:
            if (TitleThreadWait(t, 1) == WAITING)
                return WAITING;
            TitleMakersTablesStop();
            TitleMessageSend(t, t->parent, TITLE_TEXT_DONE);
            return step_end(&t->step);
        }
    }
}

/*
 * @routine E0:8E94 TitleMakersThreadEnd
 */
static Progress TitleMakersThreadEnd(TitleThread *t)
{
    (void)t;
    TitleMakersTablesStop();
    return DONE;
}
const TitlePlan title_makers_plan = { TitleMakersThread, TitleMakersThreadEnd, 0x78 };
