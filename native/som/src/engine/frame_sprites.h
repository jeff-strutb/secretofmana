/* frame_sprites.h: the sprites of a frame, g.sprites: beginning them and hiding what is left over. */
#ifndef SOM_FRAME_SPRITES_H
#define SOM_FRAME_SPRITES_H

/* g.sprite_next is 0 again. While event flag $F7 is not 0 EffectWanderersUpdate() takes the first ones. */
void SpriteBeginFrame(void);

/* Hides those from g.sprite_next on that the frame before had in use, and one behind them; what lies further on, such as a
   menu's or a light's, stays. */
void SpriteHideLeftOver(void);

#endif
