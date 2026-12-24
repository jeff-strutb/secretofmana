/* main.c: the converter as a command, for tools/convert.py: convert us|jp ROM OUTPUT, or for the pictures of the
   "New Game +" convert art US_DATA OUTPUT [JP_DATA], with what the first form made of the ROMs. */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "som_convert.h"

static void note(const char *text) { puts(text); }

/* A whole file; ends the program if it is not there. */
static uint8_t *read_file(const char *name, size_t *size)
{
    FILE *file = fopen(name, "rb");
    uint8_t *data = NULL;
    long end = -1;

    if (file != NULL && fseek(file, 0, SEEK_END) == 0 && (end = ftell(file)) > 0 && fseek(file, 0, SEEK_SET) == 0)
        data = malloc((size_t)end);
    if (data == NULL || fread(data, 1, (size_t)end, file) != (size_t)end) {
        fprintf(stderr, "%s cannot be read\n", name);
        exit(1);
    }
    fclose(file);
    *size = (size_t)end;
    return data;
}

/* The first form. */
static uint8_t *convert(const char *version, const char *name, size_t *size, char *why, size_t room)
{
    uint8_t *rom = read_file(name, size), *made = NULL;

    if (*size == SOM_ROM_BYTES)
        made = som_convert(rom, strcmp(version, "jp") == 0, size, why, room, note);
    else
        snprintf(why, room, "%s is not 2 MB", name);
    free(rom);
    return made;
}

static uint8_t *make_art(const char *american_name, const char *japanese_name, size_t *size, char *why, size_t room)
{
    uint8_t *american = read_file(american_name, size);
    uint8_t *japanese = japanese_name != NULL ? read_file(japanese_name, &(size_t){ 0 }) : NULL;
    uint8_t *made = som_art(american, *size, japanese, size, why, room);

    free(american);
    free(japanese);
    return made;
}

int main(int count, char **words)
{
    char why[400];
    size_t size;
    const bool art = (count == 4 || count == 5) && strcmp(words[1], "art") == 0;

    if (!art && (count != 4 || (strcmp(words[1], "us") && strcmp(words[1], "jp")))) {
        fputs("convert us|jp ROM OUTPUT\nconvert art US_DATA OUTPUT [JP_DATA]\n", stderr);
        return 2;
    }

    uint8_t *made = art ? make_art(words[2], count == 5 ? words[4] : NULL, &size, why, sizeof why)
                        : convert(words[1], words[2], &size, why, sizeof why);
    if (made == NULL) {
        fprintf(stderr, "%s\n", why);
        return 1;
    }

    FILE *file = fopen(words[3], "wb");
    if (file == NULL || fwrite(made, 1, size, file) != size || fclose(file) != 0) {
        fprintf(stderr, "%s cannot be written\n", words[3]);
        return 1;
    }
    free(made);
    return 0;
}
