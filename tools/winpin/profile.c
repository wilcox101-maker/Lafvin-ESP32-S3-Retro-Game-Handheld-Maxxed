// Counts the x86 instructions a table runs per frame while it plays, by function, using the names from
// `symbols.py map`. profile FOLDER EXE MAPFILE FIRST_FRAME LAST_FRAME
#include "winpin.c"

#define MAXSYM 4000
static uint32_t addr[MAXSYM];
static char name[MAXSYM][120];
static uint64_t count[MAXSYM], fpu[MAXSYM];
static int syms;

static int find(uint32_t a)
{
    int lo = 0, hi = syms - 1;
    while (lo < hi) { int m = (lo + hi + 1) / 2; if (addr[m] <= a) lo = m; else hi = m - 1; }
    return lo;
}
static int by_count(const void *a, const void *b)
{
    uint64_t x = count[*(const int *)a], y = count[*(const int *)b];
    return x < y ? 1 : x > y ? -1 : 0;
}

int main(int argc, char **argv)
{
    if (argc < 6) return fprintf(stderr, "usage: profile FOLDER EXE MAPFILE FIRST_FRAME LAST_FRAME\n"), 2;
    FILE *f = fopen(argv[3], "r");
    char l[300];
    while (f && syms < MAXSYM && fgets(l, sizeof l, f))
    {
        l[strcspn(l, "\n")] = 0;
        if (!strchr(l, ' ')) continue;
        addr[syms] = strtoul(l, 0, 16);
        snprintf(name[syms++], 120, "%s", strchr(l, ' ') + 1);
    }
    if (!syms) return fprintf(stderr, "no symbols in %s\n", argv[3]), 2;
    winpin_setting("Screen mode", "1");
    winpin_setting("Old screen mode", "1");
    if (!winpin_open(argv[1], argv[2], 16 << 20)) return fprintf(stderr, "%s\n", winpin_error()), 1;
    int from = atoi(argv[4]), to = atoi(argv[5]);
    uint64_t total = 0, fp = 0;
    for (int fr = 0; fr < to; fr++)
    {
        // one player, launch, then the flippers in turn
        if (fr == 960 || fr == 965) winpin_key(0x02, fr == 960);
        if (fr == 1020 || fr == 1090) winpin_key(0x1C, fr == 1020);
        if (fr > 1150)
        {
            int p = (fr - 1150) % 45;
            if (p == 0 || p == 10) winpin_key(0x2A, p == 0);
            if (p == 22 || p == 32) winpin_key(0x36, p == 22);
        }
        // The table waits for its sounds, so they have to be drawn off as a player would: without this the game idles
        static int16_t sound[2 * (WINPIN_RATE / WINPIN_FPS + 1)];
        winpin_audio(sound, WINPIN_RATE / WINPIN_FPS);
        if (fr < from) { winpin_frame(); continue; }
        for (int t = 1; t < THREADS; t++)       // the sound threads, as winpin_step runs them
            if (W.thread[t].used)
            {
                W.thread[t].sleeping = false;
                switch_to(t);
                x86m.stop = false;
                for (int k = 0; k < 5000000 && !x86m.stop && !W.thread[t].sleeping; k++)
                {
                    if (CPU->eip == X86_RETURN) { W.thread[t].used = false; break; }
                    if (CPU->eip < X86_HLE_BASE) { count[find(CPU->eip)]++; total++; }
                    x86_run(CPU, 1);
                }
            }
        switch_to(0);
        W.vblank = false;
        x86_t *c = CPU;
        while (!W.vblank && !x86m.error && !W.ended)
        {
            if (c->eip < X86_HLE_BASE)
            {
                int i = find(c->eip);
                const uint8_t *p = x86_ptr(c->eip, 2);
                int op = p[0] == 0x2E || p[0] == 0x66 ? p[1] : p[0];
                count[i]++;
                total++;
                if ((op & 0xF8) == 0xD8) { fpu[i]++; fp++; }
            }
            x86m.stop = false;
            x86_run(c, 1);
        }
        W.ms += 1000.0 / WINPIN_FPS;
    }
    if (winpin_error()) return fprintf(stderr, "%s\n", winpin_error()), 1;
    int n = to - from;
    printf("per frame: %llu instructions, of them %llu floating point (%.1f%%)\n", (unsigned long long)(total / n), (unsigned long long)(fp / n), 100.0 * fp / total);
    static int order[MAXSYM];
    for (int i = 0; i < syms; i++) order[i] = i;
    qsort(order, syms, sizeof(int), by_count);
    double sum = 0;
    for (int k = 0; k < 20; k++)
    {
        int i = order[k];
        sum += 100.0 * count[i] / total;
        printf("%5.1f%% (running total %5.1f%%)  %s\n", 100.0 * count[i] / total, sum, name[i]);
    }
    return 0;
}
