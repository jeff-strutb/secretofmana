/* The values of a boss that the data can set by a number (boss_fields.h): BOSS_FIELD(NAME). Where each lies in the original's
   record only tools/formats/ knows. A 16.16 number gets its dots; the part of a dot stays. */
BOSS_FIELD(IN_PLAY)                /* state */
BOSS_FIELD(PLACE_X)                /* the dots of boss.place_x */
BOSS_FIELD(PLACE_Y)                /* the dots of boss.place_y */
BOSS_FIELD(SPEED_X)                /* the dots of boss.speed_x */
BOSS_FIELD(ALTITUDE)               /* the dots of boss.altitude */
BOSS_FIELD(FLAGS)
BOSS_FIELD(STEP)
BOSS_FIELD(STEP_FLAGS)
BOSS_FIELD(MODE)
BOSS_FIELD(MOOD)
BOSS_FIELD(ANIMATION_RUNS)
BOSS_FIELD(FEET)
BOSS_FIELD(SHADOW_SIZE)
BOSS_FIELD(NEAREST_HERO)           /* 4: all three, for a spell */
BOSS_FIELD(HOLDER_SIGNAL)          /* holder_own(a)->signal */
BOSS_FIELD(FAMILY_AND_ELEMENTS)    /* family in the low byte, elements in the high one */
