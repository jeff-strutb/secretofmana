/* routines.c: finds a routine that the data names, in the lists of those who own them (routines_<part>.inc). */
#include "actor/routines.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* All of them declared as what their list calls them. */
#define ROUTINE(name) void name(Actor *a);
#define TEST(name) bool name(Actor *a);
#define CHOICE(name) const u8 *name(Actor *a);
#include "actor/routines_all.inc"
#undef ROUTINE
#undef TEST
#undef CHOICE

typedef struct NamedRoutine { const char *name; ActorRoutine routine; } NamedRoutine;
typedef struct NamedTest { const char *name; ActorTest test; } NamedTest;
typedef struct NamedChoice { const char *name; ActorChoice choice; } NamedChoice;

static const NamedRoutine routines[] = {
#define ROUTINE(name) { #name, name },
#define TEST(name)
#define CHOICE(name)
#include "actor/routines_all.inc"
#undef ROUTINE
#undef TEST
#undef CHOICE
};

static const NamedTest tests[] = {
#define ROUTINE(name)
#define TEST(name) { #name, name },
#define CHOICE(name)
#include "actor/routines_all.inc"
#undef ROUTINE
#undef TEST
#undef CHOICE
};

static const NamedChoice choices[] = {
#define ROUTINE(name)
#define TEST(name)
#define CHOICE(name) { #name, name },
#include "actor/routines_all.inc"
#undef ROUTINE
#undef TEST
#undef CHOICE
};

static _Noreturn void stop(const char *name, const char *kind)
{
    fprintf(stderr, "som: the data names %s, which is not among the actors' routines of the kind %s\n", name, kind);
    exit(EXIT_FAILURE);
}

ActorRoutine actor_routine(const char *name)
{
    if (name == NULL)
        return NULL;
    for (int i = 0; i < COUNT(routines); i++)
        if (strcmp(routines[i].name, name) == 0)
            return routines[i].routine;
    stop(name, "ROUTINE");
}

ActorTest actor_test(const char *name)
{
    if (name == NULL)
        return NULL;
    for (int i = 0; i < COUNT(tests); i++)
        if (strcmp(tests[i].name, name) == 0)
            return tests[i].test;
    stop(name, "TEST");
}

ActorChoice actor_choice(const char *name)
{
    if (name == NULL)
        return NULL;
    for (int i = 0; i < COUNT(choices); i++)
        if (strcmp(choices[i].name, name) == 0)
            return choices[i].choice;
    stop(name, "CHOICE");
}
