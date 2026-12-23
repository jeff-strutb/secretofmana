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

/* The pictures of the "New Game +" that are not ours, as they lie behind the two versions in game.dat (art.c), from the patch of the hack
   they come from, "SoM Turbo.231108.zps". `rom` and `american`: the American cartridge and what som_convert made of it. */
uint8_t *som_art(const uint8_t *rom, const uint8_t *american, const char *patch, size_t patch_size, size_t *count, char *why, size_t room);

#endif
