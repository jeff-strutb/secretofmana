/* play.c: see play.h. */
#include "play.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LINES = 20000, WORDS = 24, DEPTH = 8, HEROES = 3, ACTORS = 12 };
static struct { char word[WORDS][32]; int words, line, may; } script[LINES];
static int lines, at;
static struct { int first, left; } loops[DEPTH];
static int depth;
static long in_command;
static int every;
static FILE *log_file;
long play_frame;

static const char *const names[16] = { [4] = "R", "L", "X", "A", "RIGHT", "LEFT", "DOWN", "UP", "START", "SELECT", "Y", "B" };

static void fail(const char *what)
{
    fprintf(stderr, "play: frame %ld, line %d (%s %s %s %s): %s\n", play_frame, script[at].line, script[at].word[0], script[at].word[1],
            script[at].word[2], script[at].word[3], what);
    fflush(log_file);
    side_shot("failed");
    exit(3);
}

/* strsep(), which Windows does not have. */
static char *next_word(char **rest, const char *between)
{
    char *word = *rest, *end;

    if (word == NULL)
        return NULL;
    end = word + strcspn(word, between);
    *rest = *end ? end + 1 : NULL;
    *end = 0;
    return word;
}

static unsigned buttons(const char *list)
{
    char copy[32], *one, *rest = copy;
    unsigned all = 0;

    strcpy(copy, list);
    while ((one = next_word(&rest, "+")) != NULL) {
        int i = 0;

        while (i < 16 && (!names[i] || strcmp(names[i], one)))
            i++;
        if (i == 16)
            fail("no such button");
        all |= 1u << i;
    }
    return all;
}

static long number(const char *text) { return strtol(text, NULL, 0); }

/* name or name.index */
static long value(const char *text)
{
    char name[32];
    char *dot;

    strcpy(name, text);
    dot = strchr(name, '.');
    if (dot)
        *dot++ = 0;
    return side_get(name, dot ? (int)strtol(dot, NULL, 0) : 0);
}

static int fits(int first)
{
    long have = value(script[at].word[first]), want = number(script[at].word[first + 2]);

    switch (script[at].word[first + 1][0]) {
    case '=': return have == want;
    case '!': return have != want;
    case '<': return have < want;
    case '>': return have > want;
    }
    fail("no such comparison");
    return 0;
}

void play_open(const char *path, const char *log)
{
    char text[256];
    FILE *f = fopen(path, "r");
    int line = 0;

    if (!f || !(log_file = fopen(log, "w"))) {
        fprintf(stderr, "play: cannot open %s or %s\n", path, log);
        exit(2);
    }
    while (fgets(text, sizeof text, f) && lines < LINES) {
        char *hash = strchr(text, '#'), *word, *rest = text;

        line++;
        if (hash)
            *hash = 0;
        script[lines].words = script[lines].may = 0;
        script[lines].line = line;
        while ((word = next_word(&rest, " \t\r\n")) != NULL)
            if (!strcmp(word, "may") && !script[lines].words)
                script[lines].may = 1;
            else if (*word && script[lines].words < WORDS)
                snprintf(script[lines].word[script[lines].words++], 32, "%s", word);
        if (script[lines].words)
            lines++;
    }
    fclose(f);
    fprintf(log_file, "frame,map,door,event,leave,bright,turn,count,led,money,rnd");
    for (int i = 0; i < ACTORS; i++)
        fprintf(log_file, ",s%d,x%d,y%d,d%d,hp%d", i, i, i, i, i);
    fprintf(log_file, "\n");
}

static void write_log(void)
{
    fprintf(log_file, "%ld,%ld,%ld,%ld,%ld,%ld,%ld,%ld,%ld,%ld,%ld", play_frame, side_get("map", 0), side_get("door", 0), side_get("event", 0),
            side_get("leave", 0), side_get("bright", 0), side_get("turn", 0), side_get("count", 0), side_get("led", 0), side_get("money", 0),
            side_get("rnd", 0));
    for (int i = 0; i < ACTORS; i++)
        fprintf(log_file, ",%ld,%ld,%ld,%ld,%ld", side_get("s", i), side_get("x", i), side_get("y", i), side_get("d", i), side_get("hp", i));
    fprintf(log_file, "\n");
}

/* what `again` puts back */
static long flags_first[256], heroes_first[HEROES], money_first;

static void keep_first(void)
{
    for (int i = 0; i < 256; i++)
        flags_first[i] = side_get("flag", i);
    for (int i = 0; i < HEROES; i++)
        heroes_first[i] = side_get("s", i);
    money_first = side_get("money", 0);
}

static void next(void) { at++; in_command = 0; }

static long limit(int word) { return script[at].words > word ? number(script[at].word[word]) : 3600; }

unsigned play_step(void)
{
    write_log();
    if (every && play_frame % every == 0) {
        char name[32];

        snprintf(name, sizeof name, "f%06ld", play_frame);
        side_shot(name);
    }
    play_frame++;
    if (play_frame == 1 && side_kept()) {
        while (at < lines && strcmp(script[at++].word[0], "ready"))
            ;
        keep_first();
    }
    for (;;) {
        const char *what = script[at].word[0];
        char (*w)[32] = script[at].word;
        long n = in_command++;

        if (at >= lines) {
            fflush(log_file);
            fprintf(stderr, "play: done after %ld frames\n", play_frame);
            exit(0);
        }
        if (!strcmp(what, "wait")) {
            if (n < number(w[1]))
                return 0;
        } else if (!strcmp(what, "hold")) {
            if (n < number(w[2]))
                return buttons(w[1]);
        } else if (!strcmp(what, "press")) {
            long time = script[at].words > 2 ? number(w[2]) : 4;

            if (n < 2 * time)
                return n < time ? buttons(w[1]) : 0;
        } else if (!strcmp(what, "until")) {
            if (!fits(1)) {
                if (n < limit(4))
                    return 0;
                if (!script[at].may)
                    fail("waited in vain");
            }
        } else if (!strcmp(what, "mash") || !strcmp(what, "go")) {
            if (!fits(2)) {
                if (n < limit(5))
                    return what[0] == 'g' || n % 16 < 8 ? buttons(w[1]) : 0;
                if (!script[at].may)
                    fail("waited in vain");
            }
        } else if (!strcmp(what, "monkey") || !strcmp(what, "roam")) {
            static unsigned chance = 1, held, left;

            if (n == 0) {
                chance = (unsigned)number(w[2]) * 2654435761u | 1;
                left = 0;
            }
            if (n < number(w[1])) {
                if (left-- == 0) {      /* a way to go, and now and then a button; the ring and the menus more seldom */
                    chance ^= chance << 13; chance ^= chance >> 17; chance ^= chance << 5;
                    held = chance & 0x0F00;
                    if (chance >> 12 & 1) held |= 0x8000;               /* B */
                    if ((chance >> 13 & 7) == 0) held |= 0x0080;        /* A */
                    if ((chance >> 16 & 15) == 0) held |= 0x4000;       /* Y */
                    if ((chance >> 20 & 15) == 0) held |= 0x0040;       /* X */
                    if ((chance >> 24 & 15) == 0) held |= 0x2000;       /* Select */
                    if ((chance >> 28 & 15) == 0) held |= 0x0030;       /* L and R */
                    left = chance >> 7 & 31;
                    if (what[0] == 'r') {                               /* far in one direction, and the menus seldom */
                        held = 0x0100u << (chance >> 8 & 3) | (chance >> 12 & 3 ? 0 : 0x8000) | (chance >> 16 & 31 ? 0 : 0x4000);
                        left = 32 + (chance >> 21 & 127);
                    }
                }
                return held;
            }
        } else if (!strcmp(what, "put")) {
            char *dot = strchr(w[1], '.');

            fprintf(stderr, "frame %ld put %s %s\n", play_frame, w[1], w[2]);
            if (dot)
                *dot = 0;
            side_put(w[1], dot ? (int)strtol(dot + 1, NULL, 0) : 0, number(w[2]));
            if (dot)
                *dot = '.';
        } else if (!strcmp(what, "orders")) {
            unsigned char orders[WORDS * 16];
            int bytes = 0;

            for (int i = 1; i < script[at].words; i++)
                for (const char *digit = w[i]; digit[0] && digit[1]; digit += 2) {
                    const char two[3] = { digit[0], digit[1], 0 };

                    orders[bytes++] = (unsigned char)strtol(two, NULL, 16);
                }
            side_orders(orders, bytes);
        } else if (!strcmp(what, "tell")) {
            unsigned long flags = 0;
            long money = side_get("money", 0);

            for (int i = 0; i < 256; i++)
                flags = flags * 31 + (unsigned long)side_get("flag", i);
            printf("tell %s map %ld door %ld event %ld leave %ld bright %ld money %ld flags %08lx |", w[1], side_get("map", 0), side_get("door", 0),
                   side_get("event", 0), side_get("leave", 0), side_get("bright", 0), money, flags & 0xFFFFFFFF);
            for (int i = 0; i < ACTORS; i++)
                if (side_get("s", i) == 1)
                    printf(" %d:%ld,%ld", i, side_get("x", i), side_get("y", i));
            printf("\n");
            fflush(stdout);
        } else if (!strcmp(what, "show")) {
            fprintf(stderr, "frame %ld %s %ld\n", play_frame, w[1], value(w[1]));
        } else if (!strcmp(what, "shot")) {
            side_shot(w[1]);
        } else if (!strcmp(what, "touch")) {
            if (n < 2 * number(w[2])) {
                side_touch(0, n < number(w[2]) ? w[1] : NULL);
                return 0;
            }
        } else if (!strcmp(what, "rest")) {
            side_touch(1, w[1]);
        } else if (!strcmp(what, "lift")) {
            side_touch(1, NULL);
        } else if (!strcmp(what, "language")) {
            side_language(!strcmp(w[1], "japanese"));
        } else if (!strcmp(what, "quick")) {
            if (!strcmp(w[1], "save"))
                side_quick_save(w[2]);
            else if (!strcmp(w[1], "load"))
                side_quick_load();
            else
                side_quick_hold(!strcmp(w[1], "hold"));
        } else if (!strcmp(what, "net")) {
            side_net(w[1]);
        } else if (!strcmp(what, "again")) {
            side_put("quit", 0, 0);
            for (int i = 0; i < 256; i++)
                side_put("flag", i, flags_first[i]);
            for (int i = 0; i < HEROES; i++)
                side_put("s", i, heroes_first[i]);
            side_put("money", 0, money_first);
        } else if (!strcmp(what, "ready")) {
            keep_first();
            side_keep();
        } else if (!strcmp(what, "every")) {
            every = atoi(w[1]);
        } else if (!strcmp(what, "repeat")) {
            if (depth == DEPTH)
                fail("too deep");
            loops[depth].first = at;
            loops[depth++].left = atoi(w[1]);
        } else if (!strcmp(what, "end")) {
            if (depth && --loops[depth - 1].left > 0)
                at = loops[depth - 1].first;
            else if (depth)
                depth--;
        } else {
            fail("no such command");
        }
        next();
    }
}
