/* squeeze.h: makes a piece of memory smaller for the network, and brings it back. */
#ifndef SOM_NET_SQUEEZE_H
#define SOM_NET_SQUEEZE_H

#include "system/types.h"

size_t squeeze_most(size_t bytes);                                      /* the room squeeze() needs for so many bytes */
size_t squeeze(const u8 *from, size_t bytes, u8 *to);                   /* exit: the bytes written */
bool unsqueeze(const u8 *from, size_t bytes, u8 *to, size_t whole);     /* false: it is not `whole` bytes that were squeezed; `from` can be anything */

#endif
