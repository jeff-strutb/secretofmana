/* shop_talk.c: the shopkeeper's texts and the answers to them. */
#include "menu/shop.h"

#include "data/data.h"
#include "input/controls.h"
#include "menu/ring.h"
#include "menu/ring_exchange.h"
#include "menu/ring_wait.h"
#include "menu/text.h"

static KEEP bool ring_moves;            /* an entry of the ring blinks while the question stands */

/*
 * @routine C0:7E80 ShopFrame
 * WHAT IT DOES: Lets a frame pass while a text or a question stands, and reads the buttons. The ring is drawn on only while
 * an entry of it blinks.
 */
static Progress ShopFrame(void)
{
    enum { WAIT, FRAME, MOVE };
    static KEEP Step step;

    switch (step_at(&step)) {
    case WAIT:
        step_to(&step, FRAME);
        return RingWait();
    case FRAME:
        RingFrame();
        if (flow_leaving())
            return WAITING;
        step_to(&step, MOVE);
        break;
    }
    if (ring_moves && RingMove() == WAITING)
        return WAITING;
    return step_end(&step);
}

/*
 * @routine C0:7ED5 ShopRingText
 * WHAT IT DOES: Has the ring's own text written again, and waits until it is.
 */
static Progress ShopRingText(void)
{
    enum { BEGIN, RUN };
    static KEEP Step step;

    if (step_at(&step) == BEGIN) {
        ring.caption_wanted = true;
        step_to(&step, RUN);
    }
    return RingWaitTextEnd() == WAITING ? WAITING : step_end(&step);
}

/*
 * @routine C0:7E95 ShopShowText
 * @routine C0:7B81 ShopSay
 * @routine C0:7EDE ShopTalkReturn
 * WHAT IT DOES: Shows a text of the shopkeeper and waits until a button is pressed for it.
 * HOW: The buttons must all be up once before a press counts. Then the ring's own text comes back, unless the shopkeeper's
 * is to stay.
 */
Progress ShopShowText(ShopText text)
{
    enum { BEGIN, WRITE, WRITTEN, HELD, UP, RING_TEXT };
    enum { ANY_BUTTON = BUTTON_A | BUTTON_B | BUTTON_X | BUTTON_Y | BUTTON_UP | BUTTON_DOWN | BUTTON_LEFT | BUTTON_RIGHT };
    static KEEP Step step;

    for (;;) {
        switch (step_at(&step)) {
        case BEGIN:
            if (ring.talk == RING_TALK_NONE)
                ring.talk = RING_TALK_TELLS;
            RingStartText(data_at(SET_SHOP_TEXTS, data.shop_texts[text]));
            TextMessageFrame(false);
            step_to(&step, WRITE);
            break;

        case WRITE:
            if (RingWaitTextEnd() == WAITING)
                return WAITING;
            step_to(&step, WRITTEN);
            break;

        case WRITTEN:
            if (RingWaitTextEnd() == WAITING)
                return WAITING;
            step_to(&step, HELD);
            break;

        case HELD:
            if (ShopFrame() == WAITING)
                return WAITING;
            ring.talk_waits = !(ring.pad & ANY_BUTTON);
            step_to(&step, ring.talk_waits ? UP : WRITTEN);
            break;

        case UP:
            if (ShopFrame() == WAITING)
                return WAITING;
            if (!(ring.pad & ANY_BUTTON))
                break;
            ring.talk_waits = false;
            if (ring.talk == RING_TALK_TELLS)
                ring.talk = RING_TALK_NONE;
            if (ring.text_stays)
                return step_end(&step);
            step_to(&step, RING_TEXT);
            break;

        case RING_TEXT:
            return ShopRingText() == WAITING ? WAITING : step_end(&step);
        }
    }
}

/*
 * @routine C0:7E30 ShopAsk
 * WHAT IT DOES: Asks whether the chosen thing is really meant, and waits for yes or no.
 * HOW: The entry blinks while the question stands. Only B alone is yes and only Y alone is no; A, X, L and R do not
 * matter. After a no the ring's text is written again.
 */
Progress ShopAsk(bool *yes)
{
    enum { BEGIN, QUESTION, ANSWER, RING_TEXT, STOP, LAST_FRAME };
    enum { ANSWERS = 0xFF00 };
    static KEEP Step step;
    static KEEP bool agreed;

    for (;;) {
        switch (step_at(&step)) {
        case BEGIN:
            ring_moves = true;
            ring.talk = RING_TALK_ASKS;
            RingPickEntry();
            ring.text_stays = true;
            step_to(&step, QUESTION);
            break;

        case QUESTION:
            if (ShopShowText(SHOP_TEXT_ASK) == WAITING)
                return WAITING;
            ring.text_stays = false;
            step_to(&step, ANSWER);
            break;

        case ANSWER:
            if ((ring.pad & ANSWERS) == BUTTON_B) {
                agreed = true;
                step_to(&step, STOP);
            } else if ((ring.pad & ANSWERS) == BUTTON_Y) {
                agreed = false;
                ring.gear_changed = true;
                step_to(&step, RING_TEXT);
            } else {
                ring.talk_waits = true;
                if (ShopFrame() == WAITING)
                    return WAITING;
            }
            break;

        case RING_TEXT:
            if (ShopRingText() == WAITING)
                return WAITING;
            step_to(&step, STOP);
            break;

        case STOP:
            ring.talk = RING_TALK_NONE;
            ring.talk_waits = false;
            RingStopBlinking();
            step_to(&step, LAST_FRAME);
            break;

        case LAST_FRAME:
            if (ShopFrame() == WAITING)
                return WAITING;
            ring_moves = false;
            *yes = agreed;
            return step_end(&step);
        }
    }
}
