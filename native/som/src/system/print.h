/* print.h: numbers that tell whether something is still the same: the quick save's. */
#ifndef SOM_PRINT_H
#define SOM_PRINT_H

#include "system/types.h"

u32 print_of(const void *bytes, size_t size);
u32 program_print(void);        /* of the program's own code: another build has another one */

#endif
