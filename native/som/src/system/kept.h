/*
 * kept.h: the state of the game, for running ahead.
 *
 * After each update the engine steps the game a little further with the same buttons held, draws that, and puts everything back
 * before the next update (nativeshvc, docs/api.md section 1.1). So it must know all that an update changes. Every variable that is not
 * constant is therefore marked, inside functions too:
 *
 *     static KEEP Step step;
 *
 * The marked ones lie together, and the engine is given the whole of them at once. One that is forgotten goes on from where a step
 * ahead left it, and the game goes wrong some time later: tools/check_kept.py finds it in the build.
 *
 * Not marked is only what no step ahead touches: the sound driver, which is on the audio thread; the pause menu, the bindings and the
 * settings; the game's data; and what is set up once when the program starts. check_kept.py has the list.
 *
 * The quick save (save/quick_save.h) is the same memory in a file. Two things follow:
 *
 *   - What belongs to this run of the program and not to the game that is played is marked KEEP_HERE and lies apart: the controls, the
 *     window, the file of the saved games, and the title, which nobody saves in.
 *   - A pointer means nothing in the next run, so each one in what is marked KEEP is named below its variable, and goes into the file
 *     as a place in the program or in the game's data. check_kept.py finds those that are not:
 *
 *         static KEEP Actor *casting;
 *         KEPT_LINK(casting);                     a pointer, or an array of them
 *         KEPT_LINKS(hops, sprite);               the same in each element of an array
 *         KEPT_VIEWS(g.actors, boss.own);         room that holds pointers or numbers, by who uses it: what points into the game's state
 *                                                 or its data is a pointer
 */
#ifndef SOM_KEPT_H
#define SOM_KEPT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined(__APPLE__)
#define KEPT_IN(name) section("__DATA," name)
#else
#define KEPT_IN(name) section(name)
#endif
/* `used`: each stays as it is written here, for another machine asks for it by name (net/names.h). */
#define KEEP __attribute__((KEPT_IN("som_kept"), used))
#define KEEP_HERE __attribute__((KEPT_IN("som_here")))

typedef struct KeptLinks {
    void *first;
    uint32_t each;              /* bytes of pointers in an element */
    uint32_t times, apart;      /* the elements, and the bytes from one to the next */
    uint32_t views;             /* 1: KEPT_VIEWS */
} __attribute__((aligned(32))) KeptLinks;

#if defined(__has_feature)
#if __has_feature(address_sanitizer)
#define KEPT_ALONE __attribute__((no_sanitize("address")))      /* the checks of addresses put room behind a variable, and these are read as an array */
#endif
#endif
#ifndef KEPT_ALONE
#define KEPT_ALONE
#endif

/* A linker that leaves out what nobody names must not leave out the entries. */
#if defined(__has_attribute) && !defined(__APPLE__) && !defined(_WIN32)
#if __has_attribute(retain)
#define KEPT_STAYS used, retain
#endif
#endif
#ifndef KEPT_STAYS
#define KEPT_STAYS used
#endif

#define KEPT_NAME_OF(line) kept_links_##line
#define KEPT_NAME(line) KEPT_NAME_OF(line)
#define KEPT_ENTRY(...) \
    static const KeptLinks KEPT_NAME(__LINE__) KEPT_ALONE __attribute__((KEPT_IN("som_link"), KEPT_STAYS)) = { __VA_ARGS__ }
#define KEPT_LINK(variable) KEPT_ENTRY(&(variable), sizeof(variable), 1, 0, 0)
#define KEPT_LINKS(array, member) \
    KEPT_ENTRY(&(array)[0].member, sizeof((array)[0].member), sizeof(array) / sizeof((array)[0]), sizeof((array)[0]), 0)
#define KEPT_VIEWS(array, member) \
    KEPT_ENTRY(&(array)[0].member, sizeof((array)[0].member), sizeof(array) / sizeof((array)[0]), sizeof((array)[0]), 1)

/* Gives the engine all of it: once, when the game starts. */
void kept_open(void);

/* A pointer into the program or the game's data as a number that holds in the next run, and back. false: it is none. */
typedef uint64_t __attribute__((may_alias)) LinkWord;
typedef bool (*LinkTurn)(LinkWord *word);
bool link_pack(LinkWord *word);
bool link_unpack(LinkWord *word);

/* What is marked KEEP, for a file: its size there, and the way into it and back, each pointer turned by link_pack() or link_unpack(), or for another
   machine as net/state.c does. false: a pointer leads nowhere, and with kept_load() nothing has changed. kept_load() works in `from`. */
size_t kept_size(void);
bool kept_save(uint8_t *to, LinkTurn pack);
bool kept_load(uint8_t *from, LinkTurn unpack);

/* The variables themselves, as they lie in this run. */
void *kept_memory(size_t *bytes);
bool kept_holds(const void *at);

#endif
