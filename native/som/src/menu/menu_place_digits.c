/* menu_place_digits.c: a help for the game's makers: the boy's place on the map, in digits while a ring is open. */
#include "menu/ring_look.h"

#include "data/data.h"
#include "menu/ring_wait.h"
#include "video/video.h"

/*
 * @routine D0:DE82 MenuSendDigit
 * WHAT IT DOES: Makes the sprite tile of one digit: the ground has colour 1, the digit colour 15.
 */
static void MenuSendDigit(int tile, int digit)
{
    u8 made[32];

    for (int row = 0; row < 8; row++) {
        u8 dots = data.place_digit_pictures[digit * 8 + row];
        made[row * 2] = 0xFF;
        made[row * 2 + 1] = dots;
        made[row * 2 + 16] = dots;
        made[row * 2 + 17] = dots;
    }
    video_tiles(TILES_SPRITES, tile, made, 1);
}

/*
 * @routine D0:DE29 MenuShowPlace
 * @routine D0:DEE1 MenuPlaceDigits
 * WHAT IT DOES: Shows where on the map the boy stands, if the flag asks for it.
 * HOW: The last of the sprites is made of four digits: above the column, below the line, each two hexadecimal digits
 * counted in squares of 16 dots. The menu goes on in the frame after.
 */
Progress MenuShowPlace(void)
{
    enum { BEGIN, SHOWN };
    static KEEP Step step;

    enum { TILE = 0x150, LOOK = 0x3350 };

    if (step_at(&step) == SHOWN) {
        RingCaptionFrame();
        return step_end(&step);
    }
    if (g.event_flags[FLAG_SHOW_PLACE_FLAG] == 0)
        return DONE;
    g.sprites[SPRITES - 1] = (Sprite){ .x = 16, .y = 176, .look = LOOK };

    int column = g.actors[BOY].x >> 4;
    int line = g.actors[BOY].y >> 4;
    MenuSendDigit(TILE, column >> 4 & 0x0F);
    MenuSendDigit(TILE + 1, column & 0x0F);
    MenuSendDigit(TILE + 16, line >> 4 & 0x0F);
    MenuSendDigit(TILE + 17, line & 0x0F);
    step_to(&step, SHOWN);
    return RingWait();
}
