/* cli.c: a build without a window, the same on every system:
 *
 *   --cli --game us|jp --target mac|ios|windows|linux|android --rom FILE --dest DIR
 *
 * --target is this system by default, --game the one the ROM is of. An earlier build of this
 * builder's is replaced. */
#include <stdlib.h>
#include <string.h>
#include "rb_int.h"

#define MAX_OF(a, b) ((a) > (b) ? (a) : (b))

static void said(void *ctx, double f, const char *s)
{
    (void)ctx;
    printf("%3d%%  %s\n", (int)(f * 100), s ? s : "");
    fflush(stdout);
}

int rb_cli(int argc, char **argv)
{
    int t[RB_TARGETS], n = rb_targets(t), i, ours = 0;
    volatile int cancel = 0;
    char err[1024], out[2048];
    rb_job job;
    rb_check c;
    setvbuf(stdout, NULL, _IONBF, 0);               /* (what is said and what went wrong, in their order) */
    memset(&job, 0, sizeof job);
    job.game = -1;
    job.target = t[0];
    for (i = 1; i < argc; i++) {
        const char *k = argv[i], *v = i + 1 < argc ? argv[i + 1] : "";
        if (!strcmp(k, "--cli"))
            continue;
        if (!strcmp(k, "--game")) job.game = rb_game_arg(v);
        else if (!strcmp(k, "--target")) job.target = rb_target_arg(v);
        else if (!strcmp(k, "--rom")) job.rom = v;
        else if (!strcmp(k, "--dest")) job.dest_dir = v;
        else {
            fprintf(stderr, "unknown argument %s\n", k);
            return 2;
        }
        i++;
    }
    if (job.game < 0 && job.rom && job.rom[0])
        job.game = MAX_OF(rb_game_of(job.rom), RB_US);      /* (neither's: the check says so) */
    if (job.game < 0 || job.target < 0 || !job.rom || !job.rom[0] || !job.dest_dir || !job.dest_dir[0]) {
        fprintf(stderr, RB_PRODUCT " " RB_VERSION "\n--cli [--game us|jp] --target");
        for (i = 0; i < n; i++)
            fprintf(stderr, "%s%s", i ? "|" : " ", t[i] == RB_MACOS ? "mac" : t[i] == RB_IOS ? "ios" : t[i] == RB_WINDOWS ? "windows"
                                                 : t[i] == RB_LINUX ? "linux" : "android");
        fprintf(stderr, " --rom FILE --dest DIR\n");
        return 2;
    }
    rb_check_rom(job.rom, job.game, &c);
    printf("%s: %s  %s%s%s\n", job.rom, c.md5, c.ok ? "matches" : "does not match", c.note[0] ? "  " : "", c.note);
    if (!c.ok) {
        fprintf(stderr, "expected %s, MD5 %s\n", rb_rom_name(job.game), rb_rom_md5(job.game));
        return 2;
    }
    rb_output_path(&job, out, sizeof out);
    if (rb_output_exists(&job, &ours) && !ours) {
        fprintf(stderr, "%s already exists and was not made by this builder\n", out);
        return 1;
    }
    printf("Building %s for %s\n", rb_game_name(job.game), rb_target_name(job.target));
    if (!rb_build(&job, said, NULL, &cancel, err, sizeof err)) {
        fprintf(stderr, "%s could not be built: %s\n", rb_game_name(job.game), err);
        return 1;
    }
    printf("Built %s\n", out);
    if (job.target == RB_IOS)
        printf(rb_ios_signing(job.game, err, sizeof err) ? "Signed by %s\n" : "Not signed: sign it when you install it\n", err);
    if (job.target == RB_ANDROID) {
        rb_android_key_path(out, sizeof out);
        printf("Signed with your key, %s: keep it, for Android takes an update only with the same one\n", out);
    }
    return 0;
}
