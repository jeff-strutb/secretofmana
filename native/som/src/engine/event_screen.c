/* event_screen.c: event orders for the map's picture, the colours, the sound and the text window; and the events' text in each frame. */
#include "engine/event_orders.h"

#include "audio/sound.h"
#include "engine/map_picture.h"
#include "engine/screen_colours.h"
#include "engine/screen_fades.h"
#include "menu/battle_messages.h"
#include "menu/text.h"
#include "system/flow.h"

static u16 word_at(const u8 *at)
{
    return (u16)(at[0] | at[1] << 8);
}

/*
 * @routine C1:EA99 EventOrderMapPiecesAll
 * WHAT IT DOES: Event order $0A: puts the changing pieces of the map in order again, after flags have changed.
 */
EventGoes EventOrderMapPiecesAll(const u8 *order)
{
    enum { BEGIN, DRAWS };
    static KEEP Step step;

    (void)order;
    if (step_at(&step) == BEGIN) {
        EventPass(1);
        step_to(&step, DRAWS);
    }
    if (MapPiecesRefresh() == WAITING) {
        return EVENT_STAYS;
    }
    step_end(&step);
    return EVENT_RESTS;
}

/*
 * @routine C1:F10E EventOrderMapPiece
 * WHAT IT DOES: Event order $41: puts one piece into the map.
 * HOW: Behind the order stand the piece's number in ten bits, the row in seven, and the column in seven with the layer in bit 7.
 */
EventGoes EventOrderMapPiece(const u8 *order)
{
    enum { BEGIN, DRAWS, NUMBER = 0x03FF, FIELD = 0x7F, SECOND = 0x80 };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        EventPass(5);
        step_to(&step, DRAWS);
    }
    if (MapPieceRefresh(word_at(&order[1]) & NUMBER, (order[4] & SECOND) != 0, order[4] & FIELD, order[3] & FIELD) == WAITING) {
        return EVENT_STAYS;
    }
    step_end(&step);
    return EVENT_RESTS;
}

/* The colours start to move towards the word behind the effect. */
static EventGoes start_colours(const u8 *order, bool on, bool sprites_too)
{
    ScreenColoursBegin(on, sprites_too, word_at(&order[2]));
    EventPass(4);
    return EVENT_RESTS;
}

/*
 * @routine C1:ED35 EventOrderEffect
 * WHAT IT DOES: Event order $2D: effects of the screen, by the byte behind it.
 * HOW: 0 starts a white flicker, 1 lets it end. 2 shakes the screen down and up, 3 across, 4 stops the shaking. 5 and 6 move the colours
 * towards the word that follows, 6 those of the sprites too; $80 to $8F do as 5, but $80 only makes the palettes ready. 7 lets
 * the colours come back. 8 brings the led hero to the middle of the screen and waits for it. Everything else does nothing.
 */
EventGoes EventOrderEffect(const u8 *order)
{
    enum {
        FLICKER_STARTS, FLICKER_ENDS, SHAKES_DOWN, SHAKES_ACROSS, SHAKES_NOT, COLOURS, COLOURS_OF_ALL, COLOURS_BACK, TO_HERO,
        OTHER_COLOURS = 0x80, OTHER_COLOURS_END = 0x90
    };
    enum { SHAKE_DOWN = 0xE0, SHAKE_ACROSS = 0x60 };        /* by six dots, without end */
    u8 effect = order[1];

    if (effect >= OTHER_COLOURS && effect < OTHER_COLOURS_END) {
        return start_colours(order, effect != OTHER_COLOURS, false);
    }
    switch (effect) {
    case FLICKER_STARTS:
        g.flicker_step = 0;
        g.screen_effects |= SCREEN_FLICKERS;
        break;
    case FLICKER_ENDS:
        g.flicker_step = 1;
        break;
    case SHAKES_DOWN:
        g.screen_shake = SHAKE_DOWN;
        break;
    case SHAKES_ACROSS:
        g.screen_shake = SHAKE_ACROSS;
        break;
    case SHAKES_NOT:
        g.screen_shake = 0;
        break;
    case COLOURS:
        return start_colours(order, true, false);
    case COLOURS_OF_ALL:
        return start_colours(order, true, true);
    case COLOURS_BACK:
        if (g.colour_shift.on) {
            g.colour_shift.goes_back = true;
            EventPass(2);
            return EVENT_RESTS;
        }
        break;
    case TO_HERO:
        g.screen_effects |= SCREEN_TO_HERO;
        g.event_state = EVENT_WAITS_SCROLL;
        EventPass(2);
        return EVENT_RESTS;
    default:
        break;
    }
    EventPass(2);
    return EVENT_GOES_ON;
}

/*
 * @routine C1:EFB8 EventOrderBackColour
 * WHAT IT DOES: Event order $33: sets colour 0, which is seen where nothing is drawn.
 */
EventGoes EventOrderBackColour(const u8 *order)
{
    EventPass(3);
    g.screen_palettes[0] = word_at(&order[1]);
    return EVENT_GOES_ON;
}

/*
 * @routine C1:F0EC EventOrderSound
 * WHAT IT DOES: Event order $40: the four bytes behind it are an order for the sound.
 */
EventGoes EventOrderSound(const u8 *order)
{
    EventPass(5);
    sound_send(order[1], order[2], order[3], order[4]);
    return EVENT_RESTS;
}

/*
 * @routine C1:F27A EventOrderText
 * WHAT IT DOES: Everything from $50 on in an event is text: hands it to the text machine and waits for its end.
 */
EventGoes EventOrderText(const u8 *order)
{
    enum { TEXT_KIND_AT = 6 };

    g.text_pointer = order;
    g.text_mode = g.map_header_marks >> TEXT_KIND_AT;
    EventWaitForText();
    return EVENT_RESTS;
}

/*
 * @routine C2:C786 EventTextStep
 * WHAT IT DOES: One frame of the running event's text; when no event runs, of the messages of the fight.
 */
void EventTextStep(void)
{
    if (!EventTextRuns()) {
        if (g.event_state == EVENT_NONE) {
            TextQueueShowNext();
        }
        return;
    }
    TextTalkFrame();
    if (!g.text_status.runs) {
        EventTextOver();
    }
}

/*
 * @routine C1:F29C ScreenWindowColoursFar
 * @routine C1:F2AC ScreenWindowColours
 * WHAT IT DOES: Notes the first seven colours behind colour 0 as the map's own, for the lines behind a text window, and drops an end of a
 * colour over the picture that is under way.
 */
void ScreenWindowColours(void)
{
    enum { COLOURS = 7 };

    g.screen_effects &= (u8)~SCREEN_TINT_ENDS;
    for (int colour = 1; colour <= COLOURS; colour++) {
        g.map_colours[colour] = g.screen_palettes[colour];
    }
}
