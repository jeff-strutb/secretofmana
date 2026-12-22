/* burst.c: compares two bursts of pictures, for what moves by itself: a dot of the port is right when the original shows its colour there in one
 * of its pictures.
 *   burst PORT_PREFIX BOX_PREFIX N    pictures PREFIX_0.ppm to PREFIX_N-1.ppm; prints the fewest wrong dots of a port picture, of the middle one and of the worst, and where in the first of these
 */
#include <stdio.h>
#include <stdlib.h>

enum { W = 256, H = 224, MOST = 32 };
static unsigned char port[MOST][W * H * 3], box[MOST][W * H * 3];

static int load(const char *prefix, int n, unsigned char *to)
{
    char path[1024];
    int w, h;
    FILE *f;

    snprintf(path, sizeof path, "%s_%d.ppm", prefix, n);
    if (!(f = fopen(path, "rb")))
        return 0;
    if (fscanf(f, "P6 %d %d 255", &w, &h) != 2 || w != W || h != H || fgetc(f) != '\n' || fread(to, 3, W * H, f) != W * H)
        w = 0;
    fclose(f);
    return w == W;
}

int main(int argc, char **argv)
{
    int n = argc > 3 ? atoi(argv[3]) : 0, have = 0, least = W * H + 1, x0 = 0, x1 = 0, y0 = 0, y1 = 0, light = 0;
    int all[MOST];

    for (int i = 0; i < n && i < MOST; i++)
        have += load(argv[2], i, box[i]);
    if (have < n) { printf("no original\n"); return 1; }
    for (int i = 0; i < n; i++) {
        int bad = 0, a = W, b = 0, c = H, d = 0, sum = 0;

        if (!load(argv[1], i, port[i])) { printf("no port\n"); return 1; }
        for (int dot = 0; dot < W * H; dot++) {
            const unsigned char *p = port[i] + dot * 3;
            int ok = 0;

            sum += p[0] + p[1] + p[2];
            for (int k = 0; k < n && !ok; k++) {
                const unsigned char *q = box[(i + k) % n] + dot * 3;

                ok = abs(p[0] - q[0]) <= 4 && abs(p[1] - q[1]) <= 4 && abs(p[2] - q[2]) <= 4;
            }
            if (!ok) {
                int x = dot % W, y = dot / W;

                bad++;
                if (x < a) a = x;
                if (x > b) b = x;
                if (y < c) c = y;
                if (y > d) d = y;
            }
        }
        int k = i;

        for (; k > 0 && all[k - 1] > bad; k--)
            all[k] = all[k - 1];
        all[k] = bad;
        if (bad < least) { least = bad; x0 = a; x1 = b; y0 = c; y1 = d; light = sum / (W * H * 3); }
    }
    printf("%d %d %d x %d-%d y %d-%d light %d\n", least, all[n / 2], all[n - 1], x0, x1, y0, y1, light);
    return 0;
}
