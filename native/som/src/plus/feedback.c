/* feedback.c: see feedback.h. */
#include "plus/feedback.h"

#include "engine/objects.h"
#include "menu/actor_points.h"
#include "plus/plus.h"

/* The bit for what a hero holds: an enemy holds nothing. */
enum { GHOST = OBJECT_BODY_FLICKERS | OBJECT_HELD_FLICKERS, TREMBLES = 3, TREMBLES_ACROSS = 1, TREMBLES_DOWN = 2 };

static bool is_ghost(const Actor *who) { return !actor_is_hero(who) && who->look_flags & OBJECT_HELD_FLICKERS; }

static bool will_fall(const Actor *who)
{
    return who->damage >= who->hit_points && who->healing == 0 && !(who->shields & SHIELD_BARRIER);
}

void plus_blow_felt(Actor *struck, const Actor *attacker)
{
    enum { LASTS = 16 };

    if (!plus(PLUS_DAMAGE_FEEDBACK) || actor_is_hero(struck) || !actor_is_hero(attacker))
        return;
    if (will_fall(struck)) {
        if (is_ghost(struck))
            return;
        if (!(struck->look_flags & OBJECT_BODY_FLICKERS)) {
            struck->look_flags = (u8)((struck->look_flags & ~TREMBLES) | GHOST);
            struck->tremble_time = 0;
        }
    }
    StatusSoundOfBlow(struck, struck->shields & SHIELD_BARRIER ? SOUND_WALL : struck->blow_sound);
    if (!(struck->effect & EFFECT_NUMBER) && !(struck->look_flags & (OBJECT_HELD_FLICKERS | TREMBLES_DOWN))) {
        struck->look_flags |= TREMBLES_ACROSS;
        struck->tremble_time |= LASTS;
    }
}

bool plus_was_ghost(Actor *who)
{
    if (!plus(PLUS_DAMAGE_FEEDBACK) || !is_ghost(who))
        return false;
    who->look_flags &= (u8)~GHOST;
    return true;
}

bool plus_no_shadow(const Actor *who) { return plus(PLUS_DAMAGE_FEEDBACK) && is_ghost(who); }
