/* som_convert.h: the game's data, game.dat, from the cartridge's ROM. The converter as the Builder and tools/convert.py call it. */
#ifndef SOM_CONVERT_CALL_H
#define SOM_CONVERT_CALL_H

#include <stddef.h>
#include <stdint.h>

enum { SOM_ROM_BYTES = 0x200000 };

/* `rom`: the 2 MB of the pinned dump, Secret of Mana (USA) or, with `jp`, Seiken Densetsu 2 (Japan). Gives game.dat, to be freed by
   the caller, or NULL and the reason in `why`. `note` (may be NULL) hears of bytes that no format reads. One at a time: the converter
   keeps its state in static memory. */
uint8_t *som_convert(const uint8_t *rom, int jp, size_t *count, char *why, size_t room, void (*note)(const char *text));

/* The pictures of the "New Game +", made of the game's own, as they lie behind the two versions in game.dat (art.c). `american`: what
   som_convert made of that cartridge, and its size; `japanese`: the same of the other one, or NULL. */
uint8_t *som_art(const uint8_t *american, size_t size, const uint8_t *japanese, size_t *count, char *why, size_t room);

#endif
