/* main.c: the converter as a command, for tools/convert.py: convert us|jp ROM OUTPUT. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "som_convert.h"

static void note(const char *text) { puts(text); }

int main(int count, char **words)
{
    static uint8_t rom[SOM_ROM_BYTES + 1];
    char why[400];
    size_t size;

    if (count != 4 || (strcmp(words[1], "us") && strcmp(words[1], "jp"))) {
        fputs("convert us|jp ROM OUTPUT\n", stderr);
        return 2;
    }

    FILE *file = fopen(words[2], "rb");
    if (file == NULL || fread(rom, 1, sizeof rom, file) != SOM_ROM_BYTES) {
        fprintf(stderr, "%s is not there or not 2 MB\n", words[2]);
        return 1;
    }
    fclose(file);

    uint8_t *made = som_convert(rom, strcmp(words[1], "jp") == 0, &size, why, sizeof why, note);
    if (made == NULL) {
        fprintf(stderr, "%s\n", why);
        return 1;
    }
    file = fopen(words[3], "wb");
    if (file == NULL || fwrite(made, 1, size, file) != size || fclose(file) != 0) {
        fprintf(stderr, "%s cannot be written\n", words[3]);
        return 1;
    }
    free(made);
    return 0;
}
