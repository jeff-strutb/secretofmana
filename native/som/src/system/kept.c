/* kept.c: where the marked variables (kept.h) begin and end: the linker says it, under a name of its own on each kind of system. */
#include "system/types.h"

#include "nshvc/nshvc.h"

#if defined(__APPLE__)
extern u8 kept_begin[] __asm__("section$start$__DATA$som_kept");
extern u8 kept_end[] __asm__("section$end$__DATA$som_kept");
#else
extern u8 kept_begin[] __asm__("__start_som_kept") __attribute__((visibility("hidden")));
extern u8 kept_end[] __asm__("__stop_som_kept") __attribute__((visibility("hidden")));
#endif

void kept_open(void)
{
    nshvc_ahead_keep(kept_begin, (size_t)(kept_end - kept_begin), "the game's state");
}
