/* screen_fades.h: the screen's fades and flicker, the way of the picture to the led hero, a colour over the picture. */
#ifndef SOM_SCREEN_FADES_H
#define SOM_SCREEN_FADES_H

/* g.screen_effects: what is under way. The orders of events and objects set these with the counts that go with them. */
enum {
    SCREEN_FADES = 0x01,        /* g.screen_brightness goes to g.fade_goal, a step each g.fade_pace frames, the first after g.fade_count */
    SCREEN_FLICKERS = 0x04,     /* white in every other frame, for g.flicker_step frames, or until it is set to 1 when it was 0 */
    SCREEN_TO_HERO = 0x08,      /* scrolls two dots a frame until the led hero is in the middle */
    SCREEN_TINT_ENDS = 0x10     /* the colour over the picture goes after g.colour_end_count times four frames */
};

void ScreenFadeOut(void);               /* to dark, a step every four frames */
void ScreenFadeOutFast(void);           /* the same, every two frames */
/* From one brightness to another, 0 to 15: the first step after `first` frames, then one each `pace` frames. */
void ScreenFadeFromTo(int from, int to, int first, int pace);

void ScreenEffectsStep(void);           /* one frame of all that is under way */

#endif
