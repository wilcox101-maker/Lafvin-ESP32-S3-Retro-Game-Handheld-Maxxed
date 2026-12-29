// Two emulators in one process, joined by a simulated radio. Time is simulated: each kit has its own
// clock, the one that is behind runs next, and packets arrive after a chosen delay or not at all.
// Usage: sim cable|fast|pads|text LIBRARY ROM SECONDS LATENCY_US(-interval for Bluetooth) JITTER_US LOSS_PERCENT LOAD_PERCENT DELAY SEED [PAUSE]
// run_tests.py builds this and runs the whole table.
#define _GNU_SOURCE
#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ucontext.h>
#include <unistd.h>

#include "rg_linkcore.h"
#ifdef SIM_GB
#include "gnuboy.h"
#include "hw.h"
#else
#include "nofrendo.h"
#include "nes/nes.h"
#endif

#define FRAME_US 16742.0
typedef struct packet { double at; int len; uint8_t data[LINK_MAX_PACKET]; struct packet *next; } packet_t;
typedef struct
{
    int id;
    ucontext_t context;
    double t, rate, due, last_at;
    bool finished, woken;
    packet_t *inbox;
    link_t link;
    void *lib;
    long frames, late;
    char *stack;
    uint32_t pad_sent[1 << 16];
} kit_t;

static kit_t kits[2], *me;
static ucontext_t scheduler;
static double latency, jitter, loss, load, seconds, pause_us;
static const char *mode, *rom_path;
static int delay;
static uint64_t rng;
static long lost, carried;

static double rnd(void)
{
    rng ^= rng << 13, rng ^= rng >> 7, rng ^= rng << 17;
    return (rng >> 11) / 9007199254740992.0;
}

static void radio_send(void *ctx, const void *data, int len)
{
    kit_t *from = ctx, *to = &kits[!from->id];
    int copies = rnd() < 0.01 ? 2 : 1; // a lost acknowledgement makes the radio send again
    carried++;
    if (latency < 0)
    {
        // Bluetooth LE: packets go at fixed moments, and the radio repeats a lost one at the next
        double at = ceil((from->t + 1000) / -latency) * -latency + 1500;
        while (rnd() * 100 < loss) lost++, at -= latency;
        if (at < from->last_at) at = from->last_at + 1; // never out of order
        from->last_at = at;
        packet_t *p = calloc(1, sizeof(*p)), **end = &to->inbox;
        p->at = at, p->len = len;
        memcpy(p->data, data, len);
        while (*end) end = &(*end)->next;
        *end = p;
        return;
    }
    if (rnd() * 100 < loss) { lost++; return; }
    while (copies--)
    {
        packet_t *p = calloc(1, sizeof(*p)), **at = &to->inbox;
        p->at = from->t + latency - jitter * log(1 - rnd()); // jitter: mean of a long-tailed spread
        p->len = len;
        memcpy(p->data, data, len);
        while (*at && (*at)->at <= p->at) at = &(*at)->next;
        p->next = *at, *at = p;
    }
}

static void deliver(kit_t *k)
{
    while (k->inbox && k->inbox->at <= k->t)
    {
        packet_t *p = k->inbox;
        k->inbox = p->next;
        link_receive(&k->link, p->data, p->len);
        k->woken = true;
        free(p);
    }
}

static void spend(double us)
{
    kit_t *k = me;
    k->t += us > 0.01 ? us : 0.01; // always move on
    if (k->t > kits[!k->id].t && !kits[!k->id].finished)
        swapcontext(&k->context, &scheduler);
    deliver(k);
}

static uint32_t radio_now(void *ctx) { return (uint32_t)(int64_t)((kit_t *)ctx)->t; }

static void radio_wait(void *ctx, uint32_t us)
{
    kit_t *k = ctx;
    double end = k->t + us;
    k->woken = false;
    while (k->t < end && !k->woken)
        spend(fmin(end - k->t, 50));
}

// The firmware waits for the sound buffer here, so a late frame is caught up with later ones
static void pace(kit_t *k)
{
    k->frames++;
    k->due += FRAME_US * k->rate;
    if (k->t > k->due) k->late++;
    if (k->t > k->due + 2 * FRAME_US) k->due = k->t; // the sound ran dry
    while (k->t < k->due) radio_wait(k, 1 + fmin(k->due - k->t, 1000));
}

__attribute__((unused)) static uint32_t hash_bytes(uint32_t h, const void *data, int len)
{
    const uint8_t *p = data;
    while (len--) h = (h ^ *p++) * 16777619u;
    return h;
}

static void *sym(const char *name)
{
    void *p = dlsym(me->lib, name);
    if (!p) { fprintf(stderr, "%s missing\n", name); exit(2); }
    return p;
}

static void connect_kits(link_kind_t kind, uint32_t game)
{
    kit_t *k = me;
    link_io_t io = {k, radio_send, radio_now, radio_wait};
    link_init(&k->link, &io, kind, game, 1000 + 77 * k->id * k->id + (k->id ? 0 : 500), delay);
    while (link_poll(&k->link) == LINK_SEARCHING) radio_wait(k, 10000);
    if (k->link.state != LINK_CONNECTED) { printf("no connection, state %d\n", k->link.state); exit(1); }
    k->due = k->t;
}

static double maybe_pause(double done)
{
    if (pause_us && me->id == 1 && me->t > seconds * 5e5) { done = pause_us; pause_us = 0; radio_wait(me, 0);
        double end = me->t + done; while (me->t < end) { link_poll(&me->link); radio_wait(me, 16000); } }
    return done;
}

static int texts_ok[2], texts_bad;
__attribute__((unused)) static void run_text(void)
{
    kit_t *k = me;
    char line[LINK_MAX_TEXT + 1];
    int next = 0;
    connect_kits(LINK_KIND_TEXT, k->id); // the game does not matter here
    while (k->t < seconds * 1e6)
    {
        link_poll(&k->link);
        snprintf(line, sizeof(line), "message %d from %d %.*s", next, k->id, next % 100, "....................................................................................................");
        if (link_text_send(&k->link, line)) next++;
        const char *got = link_text_get(&k->link);
        if (got)
        {
            int n = texts_ok[k->id];
            snprintf(line, sizeof(line), "message %d from %d %.*s", n, !k->id, n % 100, "....................................................................................................");
            if (strcmp(got, line)) texts_bad++;
            texts_ok[k->id]++;
        }
        radio_wait(k, 16000);
    }
    k->finished = true;
}

#ifdef SIM_GB
static void cb_start(byte out, unsigned clock) { link_cable_start(&me->link, out, clock, 35112); }
static int cb_finish(void) { return link_cable_finish(&me->link, 2000000); }
static void cb_listen(byte out) { link_cable_listen(&me->link, out); }
static bool cb_incoming(unsigned clock, byte *in)
{
    spend(FRAME_US / 154 * load);
    return link_cable_incoming(&me->link, clock, in);
}
static void cb_reply(byte out, unsigned clock) { link_cable_reply(&me->link, clock, out); }
static const gb_link_t cable = {cb_start, cb_finish, cb_listen, cb_incoming, cb_reply};
static void on_video(void *b) { (void)b; }
static void on_audio(void *b, size_t n) { (void)b, (void)n; }

static long received[2]; static int bad[2];

static void run_kit(void)
{
    kit_t *k = me;
    __typeof__(&gnuboy_init) init = sym("gnuboy_init");
    __typeof__(&gnuboy_load_rom_file) load_rom = sym("gnuboy_load_rom_file");
    __typeof__(&gnuboy_reset) reset = sym("gnuboy_reset");
    __typeof__(&gnuboy_run) run = sym("gnuboy_run");
    __typeof__(&gnuboy_set_pad) pad = sym("gnuboy_set_pad");
    __typeof__(&gnuboy_set_link) plug = sym("gnuboy_set_link");
    gb_t *gb = sym("GB");
    static uint16_t screen[2][160 * 144];
    static int16_t sound[2][8192];

    init(32000, GB_AUDIO_STEREO_S16, GB_PIXEL_565_LE, on_video, on_audio);
    ((__typeof__(&gnuboy_set_framebuffer))sym("gnuboy_set_framebuffer"))(screen[k->id]);
    ((__typeof__(&gnuboy_set_soundbuffer))sym("gnuboy_set_soundbuffer"))(sound[k->id], 4096);
    if (load_rom(rom_path) < 0) exit(2);
    reset(true);
    k->t += k->id * 4321; // switched on at different moments
    connect_kits(LINK_KIND_CABLE, 0);
    plug(&cable);

    uint8_t expect = k->id ? 0x11 : 0x77; // kit 1 clocks, kit 0 listens
    int read = 0;
    while (k->t < seconds * 1e6)
    {
        maybe_pause(0);
        if (link_poll(&k->link) != LINK_CONNECTED) break;
        pad(k->id == 1 && k->frames >= 60 && k->frames < 90 ? (mode[0] == 'f' ? GB_PAD_SELECT : GB_PAD_START) : 0);
        run(k->frames % 3 != 0);
        if (kits[!k->id].finished) break; // the cable is out: what came in now is not checked
        // Check what the program itself received: C000-CFFF is the first work RAM bank
        int total = ((byte *)gb->ioregs)[0x84] | ((byte *)gb->ioregs)[0x85] << 8;
        while ((uint16_t)read != total)
        {
            uint8_t want = k->id ? 0x77 : 0x11, got = ((byte *)gb->rambanks)[read & 0xFFF];
            if (read == 0) expect = want;
            if (got != expect && bad[k->id]++ < 5)
                printf("kit %d byte %d: got %02X, expected %02X\n", k->id, read, got, expect);
            expect = expect * 5 + 3;
            read++;
            received[k->id]++;
        }
        pace(k);
    }
    link_close(&k->link);
    k->finished = true;
}
static int report(void)
{
    link_t *m = &kits[1].link;
    double fps = kits[1].frames / (kits[1].t / 1e6);
    printf("bytes %ld/%ld bad %d/%d | kit fps %.1f/%.1f | per byte wait avg %.1f ms worst %.1f | resent %u | lost %ld of %ld\n",
           received[1], received[0], bad[1], bad[0], fps, kits[0].frames / (kits[0].t / 1e6),
           m->stats.stalls ? m->stats.stall_us / 1e3 / m->stats.stalls : 0, m->stats.worst_stall_us / 1e3,
           m->stats.resent, lost, carried);
    return bad[0] || bad[1] || received[1] < 100 || labs(received[1] - received[0]) > 20; // kit 1 may stop inside a frame
}
#else
static int64_t mismatch_frame = -1;
static uint32_t history[2][1 << 16];

static void run_kit(void)
{
    kit_t *k = me;
    if (mode[0] == 't') { run_text(); return; }
    __typeof__(&nes_init) init = sym("nes_init");
    __typeof__(&nes_loadfile) load_rom = sym("nes_loadfile");
    __typeof__(&nes_emulate) emulate = sym("nes_emulate");
    __typeof__(&nes_setvidbuf) vid = sym("nes_setvidbuf");
    __typeof__(&input_connect) plug = sym("input_connect");
    __typeof__(&input_update) update = sym("input_update");
    static uint8_t screen[2][NES_SCREEN_PITCH * NES_SCREEN_HEIGHT];
    nes_t *nes = init(SYS_DETECT, 32000, true, NULL);
    if (!nes || load_rom(rom_path) < 0) exit(2);
    k->t += k->id * 4321;
    connect_kits(LINK_KIND_PADS, nes->cart->checksum);
    plug(1, NES_JOYPAD);
    uint32_t seed = 99 + k->id, pad = 0;

    while (k->t < seconds * 1e6 && k->frames < 65000)
    {
        uint16_t both[2];
        maybe_pause(0);
        if (link_poll(&k->link) != LINK_CONNECTED) break;
        if (k->frames % 7 == 0) seed = seed * 1103515245 + 12345, pad = seed >> 16 & 0xFF;
        k->pad_sent[k->frames] = pad;
        link_pads_push(&k->link, pad);
        while (!link_pads_pull(&k->link, both, 500000))
            if (k->link.state != LINK_CONNECTED) goto over;
        long f = k->frames;
        if (f >= k->link.delay && both[k->link.player] != k->pad_sent[f - k->link.delay]) { puts("own pad came back wrong"); exit(1); }
        update(0, both[0]), update(1, both[1]);
        vid(screen[k->id]);
#ifdef SKIP_DRAWING
        emulate(rnd() < 0.6); // what the app does alone; see link.md for why not when linked
#else
        emulate(true);
#endif
        uint32_t h = hash_bytes(2166136261u, nes->mem->ram, 0x800);
        h = hash_bytes(h, &nes->cpu->pc_reg, sizeof(nes->cpu->pc_reg));
        history[k->id][f] = h;
#ifdef BREAK_SYNC
        if (k->id && f == 600) nes->mem->ram[0x50] ^= 1; // proves that a difference is noticed
#endif
        link_pads_hash(&k->link, h);
        if (k->link.desync && mismatch_frame < 0) mismatch_frame = f;
        spend(FRAME_US * load);
        pace(k);
    }
over:
    link_close(&k->link);
    k->finished = true;
}
static int report(void)
{
    if (mode[0] == 't')
    {
        printf("texts %d/%d wrong %d | resent %u | lost %ld of %ld\n", texts_ok[0], texts_ok[1], texts_bad,
               kits[0].link.stats.resent + kits[1].link.stats.resent, lost, carried);
        return texts_bad || texts_ok[0] < 50 || texts_ok[1] < 50;
    }
    long same = 0, n = kits[0].frames < kits[1].frames ? kits[0].frames : kits[1].frames;
    while (same < n && history[0][same] == history[1][same]) same++;
    long changes = 0;
    for (long f = 1; f < n; f++) changes += history[0][f] != history[0][f - 1];
    link_t *a = &kits[0].link, *b = &kits[1].link;
    printf("frames %ld same %ld changing %ld | fps %.1f/%.1f | delay %d frames | waits %u/%u avg %.1f ms worst %.1f | late %ld/%ld | resent %u | lost %ld of %ld | difference noticed at %ld\n",
           n, same, changes, kits[0].frames / (kits[0].t / 1e6), kits[1].frames / (kits[1].t / 1e6), a->delay,
           a->stats.stalls, b->stats.stalls,
           a->stats.stalls + b->stats.stalls ? (a->stats.stall_us + b->stats.stall_us) / 1e3 / (a->stats.stalls + b->stats.stalls) : 0,
           fmax(a->stats.worst_stall_us, b->stats.worst_stall_us) / 1e3, kits[0].late, kits[1].late,
           a->stats.resent + b->stats.resent, lost, carried, (long)mismatch_frame);
    return same != n || n < 100 || changes < n / 2 || mismatch_frame >= 0;
}
#endif

int main(int argc, char **argv)
{
    if (argc < 11) return 2;
    mode = argv[1], rom_path = argv[3], seconds = atof(argv[4]);
    latency = atof(argv[5]), jitter = atof(argv[6]), loss = atof(argv[7]), load = atof(argv[8]) / 100;
    delay = atoi(argv[9]), rng = 88172645463325252ull + 1000003ull * atoi(argv[10]);
    if (argc > 11) pause_us = atof(argv[11]) * 1e6;

    for (int i = 0; i < 2; i++)
    {
        // Two copies of the library file, or both kits would share one set of globals
        char path[64], cmd[600];
        snprintf(path, sizeof(path), "/tmp/linksim-%d-%d.so", (int)getpid(), i);
        snprintf(cmd, sizeof(cmd), "cp '%s' %s", argv[2], path);
        if (system(cmd)) return 2;
        kits[i].id = i;
        kits[i].rate = i ? 1.0001 : 0.9999; // crystals differ
        kits[i].lib = dlopen(path, RTLD_NOW | RTLD_LOCAL);
        unlink(path);
        if (!kits[i].lib) { puts(dlerror()); return 2; }
        kits[i].stack = malloc(1 << 20);
        getcontext(&kits[i].context);
        kits[i].context.uc_stack.ss_sp = kits[i].stack;
        kits[i].context.uc_stack.ss_size = 1 << 20;
        kits[i].context.uc_link = &scheduler;
        makecontext(&kits[i].context, run_kit, 0);
    }
    while (!kits[0].finished || !kits[1].finished)
    {
        me = kits[0].finished ? &kits[1] : kits[1].finished ? &kits[0] : kits[0].t <= kits[1].t ? &kits[0] : &kits[1];
        swapcontext(&scheduler, &me->context);
    }
    return report();
}
