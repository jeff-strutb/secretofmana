/* effect_wanderers.h: up to 24 small sprites that drift over the screen in a changing wind (the staff roll's). */
#ifndef SOM_SPRITE_EFFECT_WANDERERS_H
#define SOM_SPRITE_EFFECT_WANDERERS_H

/* Gets them ready; none is under way yet. */
void EffectWanderersOpen(void);

/* One frame. Called at the start of a frame's sprites, while event flag $F7 is not 0: its low four bits say how
   often one is sent out, 0 for never. They take the first 24 sprites; the game's own then begin behind them. */
void EffectWanderersUpdate(void);

#endif
