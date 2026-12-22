/* som.h: everything a routine's file needs. */
#ifndef SOM_H
#define SOM_H
#include "machine.h"
#include "hw.h"
#include "ram.h"
#include "rom.h"
#include "routines.h"

/* One test in the original looks past the top of the stack, at a byte of work RAM
   that lies the higher the fewer calls are open. Those who call for an object's
   turn say here which byte that is; ActorScriptWalkOn has the whole of it. */
extern u16 walk_test_place;
#endif
