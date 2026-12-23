/*
 * routines.h: the routines the data names. A record, a setup script or an enemy's script holds a routine's number;
 * data_routine_name() gives its name, and one of these three the function, by the kind that is wanted there:
 *
 *     a->boss.move_routine = actor_routine(data_routine_name(number));
 *
 * Each owner lists his in src/actor/routines_<part>.inc, one a line: ROUTINE(name) for an ActorRoutine, TEST(name)
 * for an ActorTest, CHOICE(name) for an ActorChoice. routines.c declares them from these lists, so a function that is
 * not of the kind its line says does not compile. The files hold nothing else but `#if japanese` and comments.
 *
 * NULL, the name of number 0, gives NULL: no routine. A name that is in no list, or in that of another kind, ends the
 * run with a message.
 */
#ifndef SOM_ACTOR_ROUTINES_H
#define SOM_ACTOR_ROUTINES_H

#include "system/state.h"
#include "system/language.h"

ActorRoutine actor_routine(const char *name);
ActorTest actor_test(const char *name);
ActorChoice actor_choice(const char *name);

#endif
