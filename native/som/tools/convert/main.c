/* main.c: the converter as a command, for tools/convert.py: convert us|jp ROM OUTPUT, or for the pictures of the
   "New Game +" convert art ROM OUTPUT US_DATA PATCH, with what the first form made of the American ROM. */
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

int main(int count, char **words)
{
    char why[400];
    size_t size, patch_size;
    uint8_t *made;
    const bool art = count == 6 && strcmp(words[1], "art") == 0;

    if (!art && (count != 4 || (strcmp(words[1], "us") && strcmp(words[1], "jp")))) {
        fputs("convert us|jp ROM OUTPUT\nconvert art ROM OUTPUT US_DATA PATCH\n", stderr);
        return 2;
    }

    uint8_t *rom = read_file(words[2], &size);
    if (size != SOM_ROM_BYTES) {
        fprintf(stderr, "%s is not 2 MB\n", words[2]);
        return 1;
    }
    if (art) {
        uint8_t *american = read_file(words[4], &size);
        uint8_t *patch = read_file(words[5], &patch_size);

        made = som_art(rom, american, (const char *)patch, patch_size, &size, why, sizeof why);
        free(american);
        free(patch);
    } else {
        made = som_convert(rom, strcmp(words[1], "jp") == 0, &size, why, sizeof why, note);
    }
    free(rom);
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
