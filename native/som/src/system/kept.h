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
 */
#ifndef SOM_KEPT_H
#define SOM_KEPT_H

#if defined(__APPLE__)
#define KEEP __attribute__((section("__DATA,som_kept")))
#else
#define KEEP __attribute__((section("som_kept")))
#endif

/* Gives the engine all of it: once, when the game starts. */
void kept_open(void);

#endif
