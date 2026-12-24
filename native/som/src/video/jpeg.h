/* jpeg.h: reads a baseline JPEG of three parts, the brightness and the two of colour, as the title's painting is (painting.h). */
#ifndef SOM_JPEG_H
#define SOM_JPEG_H

#include "system/types.h"

enum { JPEG_PARTS = 3 };

typedef struct Jpeg {
    int width, height;
    struct {
        u8 *dots;               /* `across` a row; behind the picture's own ones there can be more, up to a whole block */
        int across, rows;
        float wide, high;       /* how many dots of this part the picture is: a part of colour often has half as many */
    } part[JPEG_PARTS];
} Jpeg;

/* False: it is none of these, or there is no memory; nothing is to be freed then. */
bool jpeg_read(Jpeg *j, const u8 *file, u32 bytes);
void jpeg_free(Jpeg *j);

#endif
