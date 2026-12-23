/*
 * animation_commands.h: the animations of the big enemies (SET_ACTOR_ANIMATIONS), for actor_animation.c and
 * animation_commands.c. An animation is a row of pictures and commands. A picture: a link to SET_ACTOR_PICTURES, always even,
 * and a byte, how many frames it is shown, 0 for ever. A command: its odd byte and what belongs to it. "Places" are two
 * s8, across and down, turned over with the actor's picture.
 */
#ifndef SOM_ACTOR_ANIMATION_COMMANDS_H
#define SOM_ACTOR_ANIMATION_COMMANDS_H

#include "system/state.h"

typedef enum AnimationCommand {
    ANIMATION_TURN_ACROSS = 0x01,       /* the picture turned over the other way than now */
    ANIMATION_TURN_DOWN = 0x03,
    ANIMATION_PLAIN_ACROSS = 0x05,
    ANIMATION_MIRROR_ACROSS = 0x07,
    ANIMATION_PLAIN_DOWN = 0x09,
    ANIMATION_MIRROR_DOWN = 0x0B,
    ANIMATION_MOVE = 0x0D,              /* a place: moves the actor there, unless it is barred */
    ANIMATION_NOTHING = 0x0F,
    ANIMATION_GO_TO = 0x11,             /* a link to SET_ACTOR_ANIMATIONS */
    ANIMATION_SET_NUMBER = 0x13,        /* u16 BossField (boss_fields.h), u16 value: ActorSetField */
    ANIMATION_CHANGE = 0x15,            /* u16: the number of another animation */
    ANIMATION_SOUND = 0x17,             /* u16: its number is the low byte */
                                        /* 0x19 named the bank of the pictures: the converter leaves it out */
    ANIMATION_REPEAT = 0x1B,
    ANIMATION_HERO_POSE = 0x1D,         /* u8: pose for the character it is after */
    ANIMATION_PLACE_HERO = 0x1F,        /* a place, for that character */
    ANIMATION_HERO_PUSH = 0x21,         /* two bytes */
    ANIMATION_HERO_SPEED = 0x23,        /* three bytes: his speeds across and down, and a fifth of that upwards */
    ANIMATION_ADD_ACTOR = 0x25,         /* u16 animation and a place: another actor that plays it there */
    ANIMATION_CLEAR_LAYER = 0x27,
    ANIMATION_FLICKER_ON = 0x29,
    ANIMATION_FLICKER_OFF = 0x2B,
    ANIMATION_EVENT = 0x2D,             /* u16: the event's number */
    ANIMATION_SET_LINE = 0x2F,          /* u16: a->screen_y, for one with LOOK_OWN_LINE */
    ANIMATION_SHIFT_PICTURE = 0x31,     /* s8 across and down: the picture moved against its place */
    ANIMATION_ADD_ACTOR_AS = 0x33,      /* u16 animation, u16 look (LOOK_ bits) and a place */
    ANIMATION_PULL_HEROES = 0x35,       /* this and the next only in a "New Game +" (plus/bosses.h) */
    ANIMATION_WATERSPOUT = 0x37
} AnimationCommand;

/* Carries out one command; `at` is what belongs to it. Where the animation goes on. */
const u8 *ActorAnimationCommand(Actor *a, AnimationCommand command, const u8 *at);

#endif
