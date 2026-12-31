// Loader and Windows stand-in for the Ultimate Pinball tables, see winpin.h.
// Structures and call orders: Microsoft Win32, DirectDraw 2 and DirectInput 3 documentation.
// Sound calls: SEAL (Synthetic Audio Library) 1.x, audio.h.
#include "winpin.h"
#include "x86.h"
#include <ctype.h>
#include <dirent.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef ESP_PLATFORM
#include <esp_attr.h>
#else
#define EXT_RAM_BSS_ATTR
#endif

bool winpin_trace;
bool winpin_native = true;

#define PAGE 4096
#define STACK_SIZE (128 * 1024)
#define THREADS 3
#define VOICES 32
#define FILES 16
#define REALS 2                 // real files open at once (picture bank, sound bank); the swap file makes three
#define KEYQ 64

typedef struct { x86_t cpu; bool used, sleeping; } thread_t;
typedef struct { uint32_t data, len, loop_start, loop_end, rate; int format; uint64_t pos; int volume, pan; bool used, playing; } voice_t;

static struct
{
    char folder[512], error[256];
    thread_t thread[THREADS];
    int cur;
    bool ended, vblank, midframe;
    uint32_t code, code_len;       // the program's first section
    uint32_t panel_height, panel_table;   // addresses inside DrawPanel800
    uint32_t natives;
    int rate;                      // pictures a second the host asked for, 0: WINPIN_FPS
    uint32_t bits;                 // where the primary surface's pixels are
    uint8_t *shot;                 // the host's copy of the picture on screen
    uint32_t shot_size;
    uint32_t heap_start, heap_pages, used, peak;
    uint8_t *page_map;             // 1: start of a block, 2: rest of a block
    uint32_t hle_count;
    uint32_t tls[64], tls_n;
    uint32_t last_error;
    double ms;
    struct { int8_t real; uint32_t pos; } file[FILES];   // the program's handles: real is 1.. or 0 when free
    struct { FILE *f; int users; uint32_t size; char name[24]; } real[REALS];
    uint32_t block_reads;
    char *names; uint32_t names_len;                     // the folder's file names, one after another
    uint32_t file_bytes;
    voice_t voice[VOICES];
    uint32_t key_ofs[KEYQ], key_val[KEYQ], key_r, key_w, key_seq;
    uint8_t keys[256];
    winpin_screen_t screen;
    uint32_t palette[256];
    uint32_t wide[256];            // the same colours with room to add four: red at bit 20, green at 10, blue at 0
    uint32_t vt_dd, vt_surf, vt_pal, vt_clip, vt_di, vt_dev, primary, cmdline, envs;
} W;

EXT_RAM_BSS_ATTR static struct { char name[48], value[80]; uint32_t type, len; } setting[96];
static int settings;

static void werror(const char *f, ...)
{
    va_list v;
    va_start(v, f);
    if (!W.error[0]) vsnprintf(W.error, sizeof W.error, f, v);
    va_end(v);
    W.ended = true;
    x86m.stop = true;
}

static bool keep_picture = true;
static uint8_t scratch[4096 + 1024] __attribute__((aligned(4)));

#define CPU (&W.thread[W.cur].cpu)
static uint32_t A(int i) { return x86_r32(CPU->r[ESP] + 4 + i * 4); }
// A text from the program's memory, good until four more have been asked for
static const char *S(uint32_t a)
{
    static char text[4][512];
    static int turn;
    char *t = text[turn++ & 3];
    int n = 0;
    while (a && n < 511 && x86_copy_out(t + n, a + n, 1) && t[n]) n++;
    t[n] = 0;
    return t;
}
static void put_text(uint32_t a, uint32_t room, const char *t)
{
    uint32_t n = strlen(t);
    if (!room) return;
    if (n > room - 1) n = room - 1;
    x86_copy_in(a, t, n);
    x86_copy_in(a + n, 0, 1);
}

// ---- memory

enum { M_HEAP, M_SOUND, M_SURFACE, M_OTHER, M_KINDS };
static uint32_t mem_kind[M_KINDS];

static uint32_t galloc(uint32_t bytes, int kind)
{
    uint32_t n = (bytes + PAGE - 1) / PAGE, run = 0;
    for (uint32_t i = 0; i < W.heap_pages; i++)
    {
        run = W.page_map[i] ? 0 : run + 1;
        if (run == n)
        {
            uint32_t s = i + 1 - n;
            memset(W.page_map + s, 2, n);
            W.page_map[s] = 0x10 | kind;
            W.used += n * PAGE;
            mem_kind[kind] += n * PAGE;
            if (W.used > W.peak) W.peak = W.used;
            uint32_t a = W.heap_start + s * PAGE;
            x86_zero(a, n * PAGE);
            return a;
        }
    }
    return 0;
}
static void gfree(uint32_t a)
{
    uint32_t i = (a - W.heap_start) / PAGE;
    if (a < W.heap_start || i >= W.heap_pages || !(W.page_map[i] & 0x10)) return;
    int kind = W.page_map[i] & 15;
    do { W.page_map[i++] = 0; W.used -= PAGE; mem_kind[kind] -= PAGE; } while (i < W.heap_pages && W.page_map[i] == 2);
}

// ---- files: names are matched without regard to case; the folder is never written to

// The kit's card allows four open files, and a table opens its picture bank several times over, so handles on the
// same file share one real file and each keeps its own position. The folder is listed once.
static const char *find_name(const char *name)
{
    const char *base = name;
    for (const char *p = name; *p; p++) if (*p == '\\' || *p == '/' || *p == ':') base = p + 1;
    if (!W.names)
    {
        DIR *d = opendir(W.folder);
        if (!d) return 0;
        for (struct dirent *e; (e = readdir(d));)
        {
            uint32_t n = strlen(e->d_name) + 1;
            char *more = realloc(W.names, W.names_len + n + 1);
            if (!more) break;
            W.names = more;
            memcpy(W.names + W.names_len, e->d_name, n);
            W.names_len += n;
            W.names[W.names_len] = 0;
        }
        closedir(d);
        if (!W.names) return 0;
    }
    for (const char *n = W.names; *n; n += strlen(n) + 1) if (!strcasecmp(n, base)) return n;
    return 0;
}

// Without a buffer of its own: everything is read in whole 4 KB blocks into the one below, which the kit's card driver
// fetches in one go (it splits what goes to PSRAM, and the C library would read 128 bytes at a time)
static FILE *open_real(const char *found)
{
    char path[800];
    snprintf(path, sizeof path, "%s/%s", W.folder, found);
    FILE *f = fopen(path, "rb");
    if (f) setvbuf(f, 0, _IONBF, 0);
    return f;
}
static uint8_t block[4096] __attribute__((aligned(16)));
static struct { FILE *f; uint32_t at, have; } block_of;

// What the file holds from `at` on, *have bytes of it (0: none), good until the next call
static const uint8_t *file_block(FILE *f, uint32_t at, uint32_t *have)
{
    uint32_t start = at & ~(uint32_t)(sizeof block - 1);
    if (block_of.f != f || block_of.at != start)
    {
        block_of.f = f;
        block_of.at = start;
        block_of.have = fseek(f, start, SEEK_SET) ? 0 : fread(block, 1, sizeof block, f);
        W.block_reads++;
    }
    *have = block_of.have > at - start ? block_of.have - (at - start) : 0;
    return block + (at - start);
}
static void close_real(FILE *f)
{
    if (block_of.f == f) block_of.f = 0;
    fclose(f);
}

static FILE *open_file(const char *name)
{
    const char *found = find_name(name);
    return found ? open_real(found) : 0;
}

// 0: no such file or no room
static int open_shared(const char *name)
{
    const char *found = find_name(name);
    if (!found || strlen(found) >= sizeof W.real[0].name) return 0;
    int spare = -1;                 // a closed file stays open underneath until its place is wanted: tables reopen
    for (int i = 0; i < REALS; i++)
        if (W.real[i].f && !strcmp(W.real[i].name, found)) { W.real[i].users++; return i + 1; }
        else if (!W.real[i].users && (spare < 0 || !W.real[i].f)) spare = i;
    if (spare < 0) return 0;
    if (W.real[spare].f) { close_real(W.real[spare].f); W.real[spare].f = 0; }
    FILE *f = open_real(found);
    if (!f) return 0;
    fseek(f, 0, SEEK_END);
    W.real[spare].size = ftell(f);
    W.real[spare].f = f;
    W.real[spare].users = 1;
    strcpy(W.real[spare].name, found);
    return spare + 1;
}

// ---- settings (the registry)

static int find_setting(const char *n)
{
    for (int i = 0; i < settings; i++) if (!strcasecmp(setting[i].name, n)) return i;
    return -1;
}
static void put_setting(const char *n, const void *v, uint32_t len, uint32_t type)
{
    int i = find_setting(n);
    if (i < 0) { if (settings == 96) return; i = settings++; }
    if (len > sizeof setting[i].value) len = sizeof setting[i].value;
    snprintf(setting[i].name, sizeof setting[i].name, "%s", n);
    memcpy(setting[i].value, v, len);
    setting[i].len = len;
    setting[i].type = type;
}
// The tables store every setting as text, numbers included
void winpin_setting(const char *n, const char *v) { put_setting(n, v, strlen(v) + 1, 1); }

// High scores and options are settings too ("Space Ranger_Regular_Score0"). They are kept in a text file, one
// "name=value" a line, since the folder with the table is never written to.
static uint32_t settings_serial;
uint32_t winpin_settings_serial(void) { return settings_serial; }

bool winpin_settings_load(const char *file)
{
    FILE *f = fopen(file, "r");
    if (!f) return false;
    char line[160];
    while (fgets(line, sizeof line, f))
    {
        line[strcspn(line, "\r\n")] = 0;
        char *v = strchr(line, '=');
        if (!v || v == line) continue;
        *v = 0;
        winpin_setting(line, v + 1);
    }
    fclose(f);
    return true;
}

bool winpin_settings_save(const char *file)
{
    FILE *f = fopen(file, "w");
    if (!f) return false;
    for (int i = 0; i < settings; i++)
        if (setting[i].type == 1 && setting[i].len && !setting[i].value[setting[i].len - 1] && !strpbrk(setting[i].name, "=\r\n") && !strpbrk(setting[i].value, "\r\n"))
            fprintf(f, "%s=%s\n", setting[i].name, setting[i].value);
    return fclose(f) == 0;
}

// ---- Windows functions

typedef uint32_t (*hle_fn)(void);
typedef struct import { const char *name; int args; hle_fn fn; uint32_t value; } import_t;
#define HOOK -2                 // args of a native part inside a routine; value is where the program goes on

static void switch_to(int t) { W.cur = t; }

static uint32_t f_time(void) { W.ms += 0.01; return (uint32_t)W.ms + 100000; }
static uint32_t f_perf(void) { W.ms += 0.01; uint64_t t = (uint64_t)(W.ms * 1000); x86_w32(A(0), t); x86_w32(A(0) + 4, t >> 32); return 1; }
static uint32_t f_sleep(void)
{
    if (W.cur) W.thread[W.cur].sleeping = true;   // frame() goes back to the main program
    else W.ms += A(0);
    return 0;
}
static uint32_t f_exit(void) { W.ended = true; x86m.stop = true; return 0; }
static uint32_t f_valloc(void)
{
    if (A(0)) return A(0);                        // committing pages that were reserved before
    uint32_t a = galloc(A(1), M_HEAP);
    if (!a) werror("out of memory: %u bytes wanted, %u in use", (unsigned)A(1), (unsigned)W.used);
    return a;
}
static uint32_t f_vfree(void) { if (A(2) & 0x8000) gfree(A(0)); return 1; }
static uint32_t f_tlsalloc(void) { return W.tls_n < 64 ? W.tls_n++ : 0xffffffffu; }
static uint32_t f_tlsget(void) { return A(0) < 64 ? W.tls[A(0)] : 0; }
static uint32_t f_tlsset(void) { if (A(0) < 64) W.tls[A(0)] = A(1); return 1; }
static uint32_t f_cmdline(void) { return W.cmdline; }
static uint32_t f_env(void) { return W.envs; }
static uint32_t f_modname(void) { const char *t = S(W.cmdline); put_text(A(1), A(2), t); return strlen(t); }
static uint32_t f_getdir(void) { put_text(A(1), A(0), "C:\\PIN"); return 6; }
static uint32_t f_createfile(void)
{
    if (A(1) & 0x40000000)
    {
        if (winpin_trace) printf("[write to %s refused]\n", S(A(0)));
        W.last_error = 5;
        return 0xffffffffu;
    }
    for (int i = 0; i < FILES; i++)
        if (!W.file[i].real)
        {
            W.file[i].real = open_shared(S(A(0)));
            W.file[i].pos = 0;
            if (winpin_trace) printf("[open %s: %s]\n", S(A(0)), W.file[i].real ? "ok" : "missing");
            if (W.file[i].real) return 0x100 + i;
            break;
        }
    W.last_error = 2;
    return 0xffffffffu;
}
static bool H(uint32_t h) { return h - 0x100 < FILES && W.file[h - 0x100].real; }
static uint32_t f_close(void)
{
    if (H(A(0)))
    {
        int r = W.file[A(0) - 0x100].real - 1;
        W.real[r].users--;
        W.file[A(0) - 0x100].real = 0;
    }
    return 1;
}
static uint32_t f_read(void)
{
    uint32_t n = 0, want = A(2);
    if (H(A(0)) && x86_valid(A(1), want))
    {
        uint32_t *pos = &W.file[A(0) - 0x100].pos, r = W.file[A(0) - 0x100].real - 1;
        FILE *f = W.real[r].f;
        while (n < want)
        {
            uint32_t k;
            const uint8_t *p = file_block(f, *pos + n, &k);
            if (!k) break;
            if (k > want - n) k = want - n;
            x86_copy_in(A(1) + n, p, k);
            n += k;
        }
        *pos += n;
    }
    W.file_bytes += n;
    if (A(3)) x86_w32(A(3), n);
    return 1;
}
static uint32_t f_write(void)
{
    char t[256];
    uint32_t n = A(2) < sizeof t ? A(2) : sizeof t;
    if (A(0) < 0x100 && x86_copy_out(t, A(1), n)) fprintf(stderr, "%.*s", (int)n, t);
    if (A(3)) x86_w32(A(3), A(2));
    return 1;
}
static uint32_t f_seek(void)
{
    if (!H(A(0))) return 0xffffffffu;
    uint32_t *pos = &W.file[A(0) - 0x100].pos, size = W.real[W.file[A(0) - 0x100].real - 1].size;
    int64_t to = (int32_t)A(1) + (int64_t)(A(3) == 0 ? 0 : A(3) == 1 ? *pos : size);
    if (to < 0) return 0xffffffffu;
    *pos = (uint32_t)to;
    return *pos;
}
static uint32_t f_filetype(void) { return H(A(0)) ? 1 : 2; }
static uint32_t f_stdhandle(void) { return 0x10 + (A(0) & 15); }
static uint32_t f_lasterror(void) { return W.last_error; }
static uint32_t f_startupinfo(void) { x86_copy_in(A(0), 0, 68); x86_w32(A(0), 68); return 0; }
static uint32_t f_tz(void) { x86_copy_in(A(0), 0, 172); return 0; }
static uint32_t f_thread(void)
{
    for (int i = 1; i < THREADS; i++)
        if (!W.thread[i].used)
        {
            uint32_t st = galloc(32 * 1024, M_OTHER);
            x86_t *c = &W.thread[i].cpu;
            uint32_t fn = A(2), arg = A(3), id = A(5);
            x86_init(c);
            c->fs_base = CPU->fs_base;
            c->r[ESP] = st + 32 * 1024 - 16;
            x86_push(c, arg);
            x86_push(c, X86_RETURN);
            c->eip = fn;
            W.thread[i].used = true;
            W.thread[i].sleeping = false;
            if (id) x86_w32(id, i + 1);
            return 0x200 + i;
        }
    return 0;
}
static uint32_t f_metrics(void) { return A(0) == 0 ? 640 : A(0) == 1 ? 480 : A(0) == 73 ? 0 : 1; }
static uint32_t f_pressed(void) { return 0; }
static uint32_t f_defproc(void) { return 0; }
static uint32_t f_wsprintf(void)
{
    // %s, %d, %u, %x and %c, with width and zero padding
    char out[1024], spec[16];
    const char *f = S(A(1));
    int n = 0, k = 2;
    while (*f && n < 900)
    {
        if (*f != '%') { out[n++] = *f++; continue; }
        int j = 0;
        while (*f && j < 14) { spec[j++] = *f; if (isalpha((unsigned char)*f++) && spec[j - 1] != 'l') break; }
        spec[j] = 0;
        char t = spec[j - 1];
        if (t == 's') n += snprintf(out + n, 1000 - n, spec, S(A(k++)));
        else if (t == '%') out[n++] = '%';
        else n += snprintf(out + n, 1000 - n, spec, A(k++));
    }
    out[n] = 0;
    x86_copy_in(A(0), out, n + 1);
    return n;
}

static uint32_t f_regopen(void) { x86_w32(A(4), 0x300); return 0; }
static uint32_t f_regcreate(void) { x86_w32(A(7), 0x300); if (A(8)) x86_w32(A(8), 2); return 0; }
static uint32_t f_regget(void)
{
    int i = find_setting(S(A(1)));
    if (winpin_trace) printf("[setting %s: %s]\n", S(A(1)), i < 0 ? "default" : setting[i].type == 1 ? setting[i].value : "binary");
    if (i < 0) return 2;
    if (A(3)) x86_w32(A(3), setting[i].type);
    if (A(5))
    {
        uint32_t room = x86_r32(A(5));
        x86_w32(A(5), setting[i].len);
        if (A(4) && room < setting[i].len) return 234;
        if (A(4)) x86_copy_in(A(4), setting[i].value, setting[i].len);
    }
    return 0;
}
static uint32_t f_regset(void)
{
    char v[80];
    if (A(5) <= sizeof v && x86_copy_out(v, A(4), A(5))) { put_setting(S(A(1)), v, A(5), A(3)); settings_serial++; }
    return 0;
}

// ---- sound

static voice_t *V(uint32_t h) { return h - 0x400 < VOICES ? &W.voice[h - 0x400] : 0; }
static uint32_t a_create(void)
{
    for (int i = 0; i < VOICES; i++)
        if (!W.voice[i].used)
        {
            memset(&W.voice[i], 0, sizeof(voice_t));
            W.voice[i].used = true;
            W.voice[i].volume = 64;
            W.voice[i].pan = 128;
            x86_w32(A(0), 0x400 + i);
            return 0;
        }
    return 1;
}
static uint32_t a_destroy(void) { voice_t *v = V(A(0)); if (v) v->used = v->playing = false; return 0; }
static uint32_t a_data(void) { uint32_t a = galloc(x86_r32(A(0) + 8) + 4, M_SOUND); x86_w32(A(0), a); return a ? 0 : 3; }
static uint32_t a_freedata(void)
{
    uint32_t a = x86_r32(A(0)), n = x86_r32(A(0) + 8);
    for (int i = 0; i < VOICES; i++) if (W.voice[i].data >= a && W.voice[i].data < a + n) W.voice[i].playing = false;
    gfree(a);
    x86_w32(A(0), 0);
    return 0;
}
static uint32_t a_prime(void)
{
    voice_t *v = V(A(0));
    uint32_t w = A(1);
    if (!v) return 1;
    v->data = x86_r32(w);
    v->len = x86_r32(w + 8);
    v->loop_start = x86_r32(w + 12);
    v->loop_end = x86_r32(w + 16);
    v->format = x86_r32(w + 20) >> 16;
    v->pos = 0;
    v->playing = false;
    if (v->format & 1) { v->len /= 2; v->loop_start /= 2; v->loop_end /= 2; }
    if (!x86_valid(v->data, x86_r32(w + 8))) v->len = 0;
    return 0;
}
static uint32_t a_start(void) { voice_t *v = V(A(0)); if (v) v->playing = v->len > 0; return 0; }
static uint32_t a_stop(void) { voice_t *v = V(A(0)); if (v) v->playing = false; return 0; }
static uint32_t a_rate(void) { voice_t *v = V(A(0)); if (v) v->rate = A(1); return 0; }
static uint32_t a_vol(void) { voice_t *v = V(A(0)); if (v) v->volume = A(1); return 0; }
static uint32_t a_pan(void) { voice_t *v = V(A(0)); if (v) v->pan = A(1) & 255; return 0; }
static uint32_t a_pos(void) { voice_t *v = V(A(0)); x86_w32(A(1), v ? (uint32_t)(v->pos >> 32) : 0); return 0; }
static uint32_t a_getpan(void) { voice_t *v = V(A(0)); if (v) x86_w32(A(1), v->pan); return 0; }
static uint32_t a_status(void) { voice_t *v = V(A(0)); x86_w32(A(1), !v || !v->playing); return 0; }
static uint32_t a_caps(void) { x86_copy_in(A(1), 0, 48); return 0; }

void winpin_audio(int16_t *out, int n)
{
    memset(out, 0, n * 4);
    for (int k = 0; k < VOICES; k++)
    {
        voice_t *v = &W.voice[k];
        if (!v->playing) continue;
        // Positions and steps are samples in 32.32 bits, rounded up so that whole samples are reached on time
        const uint64_t step = (((uint64_t)v->rate << 32) + WINPIN_RATE - 1) / WINPIN_RATE;
        const int shift = v->format & 1, l = v->volume * (255 - v->pan), r = v->volume * v->pan;
        const bool loops = (v->format & 0x10) && v->loop_end > v->loop_start;
        int16_t piece[128];
        uint32_t from = 0, have = 0;
        for (int i = 0; i < n; i++)
        {
            uint32_t p = v->pos >> 32;
            if (loops && p >= v->loop_end) { v->pos -= (uint64_t)(v->loop_end - v->loop_start) << 32; p = v->pos >> 32; }
            if (p >= v->len) { v->playing = false; break; }
            if (p - from >= have)
            {
                from = p;
                have = sizeof piece >> shift;
                if (have > v->len - p) have = v->len - p;
                if (!x86_copy_out(piece, v->data + (p << shift), have << shift)) { v->playing = false; break; }
            }
            int s = shift ? piece[p - from] : ((int8_t *)piece)[p - from] * 256;
            int a = out[i * 2] + s * l / (64 * 256), b = out[i * 2 + 1] + s * r / (64 * 256);
            out[i * 2] = a > 32767 ? 32767 : a < -32768 ? -32768 : a;
            out[i * 2 + 1] = b > 32767 ? 32767 : b < -32768 ? -32768 : b;
            v->pos += step;
        }
    }
}

// ---- DirectDraw and DirectInput objects: { vtable, kind-specific words... }

static uint32_t object(uint32_t vt, int words)
{
    static uint32_t pool, left;
    if (vt == 0) { pool = left = 0; return 0; }
    uint32_t n = 4 + words * 4;
    if (left < n) { pool = galloc(PAGE, M_OTHER); left = PAGE; }
    uint32_t a = pool;
    pool += n;
    left -= n;
    x86_w32(a, vt);
    return a;
}
// surface words: 1 width, 2 height, 3 pitch, 4 pixels, 5 back buffer
static uint32_t surface(int w, int h)
{
    uint32_t s = object(W.vt_surf, 5), p = (w + 7) & ~7;
    x86_w32(s + 4, w); x86_w32(s + 8, h); x86_w32(s + 12, p); x86_w32(s + 16, galloc(p * h, M_SURFACE)); x86_w32(s + 20, 0);
    return s;
}
static void vblank(void) { W.vblank = true; x86m.stop = true; }

static uint32_t c_ok(void) { return 0; }
static uint32_t c_one(void) { return 1; }
static uint32_t c_bad(void) { return 0x80004001u; }
static uint32_t dd_query(void) { x86_w32(A(2), A(0)); return 0; }
static uint32_t dd_create(void) { x86_w32(A(1), object(W.vt_dd, 1)); return 0; }
static uint32_t dd_clipper(void) { x86_w32(A(2), object(W.vt_clip, 1)); return 0; }
static void mix_colours(void)                            // room for four times 8 bits, or in 800x600 eight times 7
{
    for (int i = 0; i < 256; i++)
    {
        uint32_t c = W.palette[i], wide = (c >> 16) << 20 | (c >> 8 & 255) << 10 | (c & 255);
        W.wide[i] = W.screen.width == 800 ? wide >> 1 & 0x07F1FC7F : wide;
    }
}
static void load_palette(uint32_t first, uint32_t n, uint32_t src)
{
    uint8_t all[1024], *p = all;
    bool changed = false;
    if (first + n > 256 || !x86_copy_out(all, src, n * 4)) return;
    for (uint32_t i = 0; i < n; i++, p += 4)
    {
        uint32_t colour = p[0] << 16 | p[1] << 8 | p[2];
        changed |= colour != W.palette[first + i];
        W.palette[first + i] = colour;
    }
    if (!changed) return;                                // tables also set the same colours again
    W.screen.palette_changes++;
    mix_colours();
}
static uint32_t dd_palette(void) { load_palette(0, 256, A(2)); x86_w32(A(3), object(W.vt_pal, 1)); return 0; }
static uint32_t dd_surface(void)
{
    uint32_t d = A(1), flags = x86_r32(d + 4), caps = x86_r32(d + 104), s;
    if (caps & 0x200)
    {
        s = W.primary = surface(W.screen.width, W.screen.height);
        if (flags & 0x20) x86_w32(s + 20, surface(W.screen.width, W.screen.height));
    }
    else s = surface(x86_r32(d + 12), x86_r32(d + 8));
    if (winpin_trace) printf("[surface caps %x flags %x: %ux%u]\n", (unsigned)caps, (unsigned)flags, (unsigned)x86_r32(s + 4), (unsigned)x86_r32(s + 8));
    x86_w32(A(2), s);
    return 0;
}
static uint32_t dd_mode(void)
{
    if (winpin_trace) printf("[mode %ux%ux%u]\n", (unsigned)A(1), (unsigned)A(2), (unsigned)A(3));
    W.screen.width = A(1);
    W.screen.height = A(2);
    mix_colours();
    return A(3) == 8 ? 0 : 0x80004001u;
}
static void describe(uint32_t d, uint32_t s)
{
    x86_w32(d + 4, 0x100f);        // caps, height, width, pitch, pixel format
    x86_w32(d + 8, x86_r32(s + 8));
    x86_w32(d + 12, x86_r32(s + 4));
    x86_w32(d + 16, x86_r32(s + 12));
    x86_w32(d + 36, x86_r32(s + 16));
    x86_w32(d + 72, 32); x86_w32(d + 76, 0x60); x86_w32(d + 84, 8);
    x86_w32(d + 104, s == W.primary ? 0x200 : 0x40);
}
static uint32_t dd_getmode(void) { x86_w32(A(1) + 8, W.screen.height); x86_w32(A(1) + 12, W.screen.width); x86_w32(A(1) + 16, W.screen.width); return 0; }
static uint32_t dd_freq(void) { x86_w32(A(1), WINPIN_FPS); return 0; }
static uint32_t dd_scan(void) { x86_w32(A(1), 0); return 0; }
static uint32_t dd_inblank(void)
{
    // Programs poll this for the start or the end of the refresh, so every look moves time on
    static int n;
    n++;
    x86_w32(A(1), n & 1);
    if (n & 1) vblank();
    return 0;
}
static uint32_t dd_wait(void) { if (A(1) != 4) vblank(); return 0; }       // 4: for the end of a refresh, which is over at once
static uint32_t s_lock(void) { describe(A(2), A(0)); return 0; }
static uint32_t s_desc(void) { describe(A(1), A(0)); return 0; }
static uint32_t s_attached(void) { x86_w32(A(2), x86_r32(A(0) + 20)); return 0; }
static uint32_t s_flip(void)
{
    uint32_t b = x86_r32(A(0) + 20);
    if (b) { uint32_t p = x86_r32(b + 16); x86_w32(b + 16, x86_r32(A(0) + 16)); x86_w32(A(0) + 16, p); }
    vblank();
    return 0;
}
// ---- the picture at half size, straight from where the table has it
//
// Every picture a table copies the visible part of its hidden page to the screen, 640 x 408 dots, and then draws the
// score panel below it. With a target set, that copy is not made: the rows go from the hidden page to the target at
// half size at that moment, and `window` notes where the screen's rows really are. The copy is made up for (settle) as
// soon as something needs the screen itself: a refresh without a new copy, or a drawing on top of it.

#define HALF 320
#define SPAN (800 * 600 / PAGE + 2)      // pages under a whole screen, wherever it starts
typedef struct
{
    uint16_t *to;
    int palette, shown;                  // palette_changes when the rows of the screen and of the window were drawn
    uint32_t bits;                       // where the screen was then
    uint32_t from;                       // the window it shows, 0: none
    int dy, h;
    uint8_t old_window[SPAN], old_screen[SPAN];   // pages written since its last picture
} target_t;
static target_t target[2], *drawing;
static struct { bool on, fresh; uint32_t from; int pitch, dy, h; } window;
static int plain;                        // pictures still to be made by copying, after a drawing on top of the window

void winpin_target(uint16_t *picture)
{
    drawing = 0;
    if (!picture) return;
    target_t *t = target[0].to == picture ? &target[0] : target[1].to == picture ? &target[1] : !target[0].to ? &target[0] : &target[1];
    if (t->to != picture)
    {
        memset(t, 0, sizeof *t);
        t->to = picture;
        t->palette = t->shown = -1;
    }
    drawing = t;
}

static const uint8_t *row_at(uint32_t a, uint8_t *copy)
{
    const uint8_t *p = x86_see(a, W.screen.width);
    if (p) return p;
    return x86_copy_out(copy, a, W.screen.width) ? copy : 0;
}

// How many of the table's rows make a step of the target: 2 make one, and in 800x600 5 make two. 0: no such screen
static int step_rows(void)
{
    return W.screen.width == 640 && W.screen.height == 480 ? 2 : W.screen.width == 800 && W.screen.height == 600 ? 5 : 0;
}
static int small(int rows) { return W.screen.width == 800 ? rows * 2 / 5 : rows / 2; }

// The same as half_rows for 800x600: five dots become two, each made of 3 + 3 + 2 eighths of its three, both ways
static void fifth_rows(uint16_t *to, int y, int end, uint32_t from, int pitch, const uint8_t *old)
{
    static const uint8_t part[2][5] = {{3, 3, 2, 0, 0}, {0, 0, 2, 3, 3}};
    const uint32_t *wide = W.wide, first = from / PAGE;
    uint32_t *sum = (uint32_t *)scratch;
    for (; y < end; y += 2, from += pitch * 5)
    {
        if (old)
        {
            uint32_t p = from / PAGE - first, last = (from + pitch * 4 + 799) / PAGE - first;
            while (p < last && !old[p]) p++;
            if (!old[p]) continue;
        }
        memset(sum, 0, HALF * 8);
        for (int r = 0; r < 5; r++)
        {
            const uint8_t *a = row_at(from + r * pitch, scratch + HALF * 8);
            if (!a) return;
            const uint32_t up = part[0][r], low = part[1][r];
            for (int x = 0; x < HALF; x += 2, a += 5)
            {
                uint32_t mid = wide[a[2]] * 2;
                uint32_t left = ((wide[a[0]] + wide[a[1]]) * 3 + mid) >> 3 & 0x07F1FC7F, right = ((wide[a[3]] + wide[a[4]]) * 3 + mid) >> 3 & 0x07F1FC7F;
                if (up) { sum[x] += left * up; sum[x + 1] += right * up; }
                if (low) { sum[HALF + x] += left * low; sum[HALF + x + 1] += right * low; }
            }
        }
        uint16_t *out = to + y * HALF;
        for (int x = 0; x < HALF * 2; x++)
        {
            uint32_t s = sum[x];
            out[x] = (s >> 25) * 8 + (s >> 17 & 7) + (((s >> 14 & 7) * 32 + (s >> 5 & 31)) << 8);
        }
    }
}

// Rows y to end of the target from rows at `from`; `old` says which pages from `from` on have changed, 0: all
static void half_rows(uint16_t *to, int y, int end, uint32_t from, int pitch, const uint8_t *old)
{
    const uint32_t *wide = W.wide, first = from / PAGE;
    if (W.screen.width == 800) { fifth_rows(to, y, end, from, pitch, old); return; }
    for (; y < end; y++, from += pitch * 2)
    {
        if (old)
        {
            uint32_t p = from / PAGE - first, last = (from + pitch + 639) / PAGE - first;
            while (p < last && !old[p]) p++;
            if (!old[p]) continue;
        }
        const uint8_t *a = row_at(from, scratch), *b = row_at(from + pitch, scratch + 640);
        a = row_at(from, scratch);                       // fetching the second row may have pushed the first one out
        if (!a || !b) return;
        uint32_t *out = (uint32_t *)(to + y * HALF);
        #define DOT(i) ({ uint32_t s = wide[a[i]] + wide[a[i + 1]] + wide[b[i]] + wide[b[i + 1]]; \
                          (s >> 25) * 8 + (s >> 17 & 7) + (((s >> 14 & 7) * 32 + (s >> 5 & 31)) << 8); })
        for (int x = 0; x < HALF / 2; x++, a += 4, b += 4) *out++ = DOT(0) | DOT(2) << 16;
        #undef DOT
    }
}

static void note_changes(uint32_t from, uint32_t bytes, bool screen)
{
    for (uint32_t a = from & ~(PAGE - 1), i = 0; a < from + bytes; a += PAGE, i++)
        if (x86_changed(a))
            for (int t = 0; t < 2; t++) (screen ? target[t].old_screen : target[t].old_window)[i] = 1;
}

static bool half_size(void) { return !keep_picture && (target[0].to || target[1].to) && step_rows(); }

// The table copies rows of its hidden page to the screen: true when that is taken care of here
static bool show_window(uint32_t from, int pitch, int dy, int h)
{
    if (!half_size() || plain || dy % step_rows() || h % step_rows() || h * pitch > (SPAN - 2) * PAGE || (window.on && (window.dy != dy || window.h != h))) return false;
    uint32_t bits = x86_r32(W.primary + 16);
    int row = x86_r32(W.primary + 12);
    if (!window.on)                                      // from here on a written page means a drawing on top
        for (uint32_t a = (bits + dy * row + PAGE - 1) & ~(PAGE - 1); a + PAGE <= bits + (dy + h) * row; a += PAGE)
            if (x86_changed(a)) target[0].old_screen[(a - (bits & ~(PAGE - 1))) / PAGE] = target[1].old_screen[(a - (bits & ~(PAGE - 1))) / PAGE] = 1;
    window.on = window.fresh = true;
    window.from = from; window.pitch = pitch; window.dy = dy; window.h = h;
    if (!drawing) return true;
    // A target that shows another part of the page is drawn anew, and what changed in this part is not kept for it
    for (int t = 0; t < 2; t++) if (target[t].from != from) target[t].from = 0;
    note_changes(from, h * pitch, false);
    bool all = drawing->from != from || drawing->dy != dy || drawing->h != h || drawing->shown != W.screen.palette_changes;
    half_rows(drawing->to, small(dy), small(dy + h), from, pitch, all ? 0 : drawing->old_window);
    memset(drawing->old_window, 0, SPAN);
    drawing->from = from; drawing->dy = dy; drawing->h = h; drawing->shown = W.screen.palette_changes;
    return true;
}

static void settle(void)
{
    if (!window.on) return;
    window.on = false;
    uint32_t to = x86_r32(W.primary + 16), row = x86_r32(W.primary + 12);
    for (int y = 0; y < window.h; y++)
    {
        x86_copy_out(scratch, window.from + y * window.pitch, W.screen.width);
        x86_copy_in(to + (window.dy + y) * row, scratch, W.screen.width);
    }
}

// At the refresh: what the window did not bring
static void finish_picture(void)
{
    if (!half_size()) return;
    const int row = W.screen.pitch;
    if (plain) plain--;
    if (window.on && !window.fresh) settle();
    if (window.on)
        for (uint32_t a = (W.bits + window.dy * row + PAGE - 1) & ~(PAGE - 1); a + PAGE <= W.bits + (window.dy + window.h) * row; a += PAGE)
            if (x86_changed(a)) { settle(); plain = 600; break; }
    window.fresh = false;
    if (!drawing) return;
    target_t *t = drawing;
    note_changes(W.bits, row * W.screen.height, true);
    const uint8_t *old = t->palette != W.screen.palette_changes || t->bits != W.bits ? 0 : t->old_screen;
    if (window.on)
    {
        if (t->shown != W.screen.palette_changes)        // new colours after the copy
        {
            half_rows(t->to, small(window.dy), small(window.dy + window.h), window.from, window.pitch, 0);
            t->shown = W.screen.palette_changes;
        }
        half_rows(t->to, 0, small(window.dy), W.bits, row, old);
        // `old` counts from the first page of the screen
        uint32_t below = W.bits + (window.dy + window.h) * row;
        half_rows(t->to, small(window.dy + window.h), 240, below, row, old ? old + (below / PAGE - W.bits / PAGE) : 0);
    }
    else
    {
        half_rows(t->to, 0, 240, W.bits, row, t->from ? 0 : old);
        t->from = 0;
    }
    memset(t->old_screen, 0, SPAN);
    t->palette = W.screen.palette_changes;
    t->bits = W.bits;
}

static uint32_t blit(uint32_t to, int dx, int dy, uint32_t from, int sx, int sy, int w, int h)
{
    int dw = x86_r32(to + 4), dh = x86_r32(to + 8), dp = x86_r32(to + 12), sw = x86_r32(from + 4), sh = x86_r32(from + 8), sp = x86_r32(from + 12);
    if (dx < 0 || dy < 0 || sx < 0 || sy < 0 || w <= 0 || h <= 0 || dx + w > dw || dy + h > dh || sx + w > sw || sy + h > sh) return 0x88760096u;
    uint32_t d = x86_r32(to + 16), s = x86_r32(from + 16);
    uint8_t *row = scratch;
    if (w > (int)sizeof scratch || !x86_valid(d, dp * dh) || !x86_valid(s, sp * sh)) return 0x80004005u;
    if (to == W.primary && from != to && w == W.screen.width && !dx && show_window(s + sy * sp + sx, sp, dy, h)) return 0;
    if (to == W.primary || from == W.primary) settle();
    for (int y = 0; y < h; y++)
    {
        int j = to == from && dy > sy ? h - 1 - y : y;     // a surface copied onto itself, downwards
        x86_copy_out(row, s + (sy + j) * sp + sx, w);
        x86_copy_in(d + (dy + j) * dp + dx, row, w);
    }
    return 0;
}
static uint32_t s_blt(void)
{
    uint32_t to = A(0), dr = A(1), from = A(2), sr = A(3), fl = A(4), fx = A(5);
    int dx = dr ? x86_r32(dr) : 0, dy = dr ? x86_r32(dr + 4) : 0;
    int w = (dr ? x86_r32(dr + 8) : x86_r32(to + 4)) - dx, h = (dr ? x86_r32(dr + 12) : x86_r32(to + 8)) - dy;
    if (fl & 0x400)
    {
        int p = x86_r32(to + 12), v = x86_r32(fx + 80);
        if (dx < 0 || dy < 0 || w <= 0 || h <= 0 || dx + w > (int)x86_r32(to + 4) || dy + h > (int)x86_r32(to + 8)) return 0x88760096u;
        uint8_t *row = scratch;
        if (w > (int)sizeof scratch) return 0x80004005u;
        memset(row, v, w);
        for (int y = 0; y < h; y++) x86_copy_in(x86_r32(to + 16) + (dy + y) * p + dx, row, w);
        return 0;
    }
    return from ? blit(to, dx, dy, from, sr ? x86_r32(sr) : 0, sr ? x86_r32(sr + 4) : 0, w, h) : 0;
}
static uint32_t s_bltfast(void)
{
    uint32_t sr = A(4), from = A(3);
    int x = sr ? x86_r32(sr) : 0, y = sr ? x86_r32(sr + 4) : 0;
    return blit(A(0), A(1), A(2), from, x, y, (sr ? x86_r32(sr + 8) : x86_r32(from + 4)) - x, (sr ? x86_r32(sr + 12) : x86_r32(from + 8)) - y);
}
static uint32_t p_set(void) { load_palette(A(2), A(3), A(4)); return 0; }
static uint32_t p_get(void)
{
    uint8_t all[1024], *p = all;
    if (A(2) + A(3) <= 256)
    {
        for (uint32_t i = 0; i < A(3); i++, p += 4) { uint32_t v = W.palette[A(2) + i]; p[0] = v >> 16; p[1] = v >> 8; p[2] = v; p[3] = 0; }
        x86_copy_in(A(4), all, A(3) * 4);
    }
    return 0;
}

static uint32_t di_create(void) { x86_w32(A(2), object(W.vt_di, 1)); return 0; }
static uint32_t di_device(void)
{
    uint32_t d = object(W.vt_dev, 1);
    x86_w32(d + 4, x86_r32(A(1)) == 0x6F1D2B61);  // GUID_SysKeyboard
    x86_w32(A(2), d);
    return 0;
}
static uint32_t dev_state(void)
{
    if (!x86_copy_in(A(2), 0, A(1))) return 0x80070057u;
    if (x86_r32(A(0) + 4)) x86_copy_in(A(2), W.keys, A(1) < 256 ? A(1) : 256);
    return 0;
}
static uint32_t dev_data(void)
{
    uint32_t room = x86_r32(A(3)), n = 0;
    if (x86_r32(A(0) + 4))
        while (n < room && W.key_r != W.key_w)
        {
            if (A(2))
            {
                uint32_t p = A(2) + n * A(1), i = W.key_r % KEYQ;
                x86_w32(p, W.key_ofs[i]); x86_w32(p + 4, W.key_val[i]); x86_w32(p + 8, f_time()); x86_w32(p + 12, ++W.key_seq);
            }
            W.key_r++;
            n++;
        }
    x86_w32(A(3), n);
    return 0;
}
void winpin_key(int k, bool down)
{
    k &= 255;
    if (!!W.keys[k] == down || W.key_w - W.key_r == KEYQ) return;
    W.keys[k] = down ? 0x80 : 0;
    W.key_ofs[W.key_w % KEYQ] = k;
    W.key_val[W.key_w % KEYQ] = down ? 0x80 : 0;
    W.key_w++;
}

#define F0(n, a) {n, a, 0, 0}
#define FV(n, a, v) {n, a, 0, v}
static const import_t win[] = {
    {"timeGetTime", 0, f_time, 0}, {"QueryPerformanceCounter", 1, f_perf, 0}, {"Sleep", 1, f_sleep, 0},
    {"ExitProcess", 1, f_exit, 0}, {"ExitThread", 1, f_exit, 0},
    {"VirtualAlloc", 4, f_valloc, 0}, {"VirtualFree", 3, f_vfree, 0},
    {"TlsAlloc", 0, f_tlsalloc, 0}, {"TlsGetValue", 1, f_tlsget, 0}, {"TlsSetValue", 2, f_tlsset, 0}, FV("TlsFree", 1, 1),
    {"GetCommandLineA", 0, f_cmdline, 0}, {"GetEnvironmentStrings", 0, f_env, 0}, {"GetModuleFileNameA", 3, f_modname, 0},
    {"GetCurrentDirectoryA", 2, f_getdir, 0}, FV("SetCurrentDirectoryA", 1, 1),
    {"CreateFileA", 7, f_createfile, 0}, {"CloseHandle", 1, f_close, 0}, {"ReadFile", 5, f_read, 0}, {"WriteFile", 5, f_write, 0},
    {"SetFilePointer", 4, f_seek, 0}, {"GetFileType", 1, f_filetype, 0}, {"GetStdHandle", 1, f_stdhandle, 0}, FV("SetStdHandle", 2, 1),
    {"GetLastError", 0, f_lasterror, 0}, {"GetStartupInfoA", 1, f_startupinfo, 0}, {"GetTimeZoneInformation", 1, f_tz, 0},
    {"CreateThread", 6, f_thread, 0}, {"GetSystemMetrics", 1, f_metrics, 0}, {"wsprintfA", -1, f_wsprintf, 0},
    FV("GetModuleHandleA", 1, X86_BASE), FV("GetVersion", 0, 0xC0000004u), F0("LoadLibraryA", 1), F0("GetProcAddress", 2),
    FV("GetCurrentProcess", 0, 0xffffffffu), FV("GetCurrentProcessId", 0, 7), FV("GetCurrentThread", 0, 0xfffffffeu), FV("GetCurrentThreadId", 0, 1),
    FV("SetPriorityClass", 2, 1), FV("SetThreadPriority", 2, 1), FV("CreateEventA", 4, 0x210), FV("SetEvent", 1, 1),
    FV("CreateMutexA", 3, 0x211), F0("OpenMutexA", 3), FV("ReleaseMutex", 1, 1), F0("WaitForSingleObject", 2),
    F0("InitializeCriticalSection", 1), F0("EnterCriticalSection", 1), F0("LeaveCriticalSection", 1),
    F0("CreateProcessA", 10), F0("DeleteFileA", 1), FV("FindFirstFileA", 2, 0xffffffffu), F0("FindNextFileA", 2), F0("FindClose", 1),
    F0("DosDateTimeToFileTime", 3), F0("FileTimeToDosDateTime", 3), F0("FileTimeToLocalFileTime", 2), F0("LocalFileTimeToFileTime", 2),
    F0("GetConsoleMode", 2), F0("SetConsoleMode", 2), FV("SetConsoleCtrlHandler", 2, 1), F0("ReadConsoleInputA", 4), F0("WriteConsoleA", 5), F0("RtlUnwind", 4),
    {"RegOpenKeyExA", 5, f_regopen, 0}, {"RegCreateKeyExA", 9, f_regcreate, 0}, {"RegQueryValueExA", 6, f_regget, 0},
    {"RegSetValueExA", 6, f_regset, 0}, F0("RegCloseKey", 1), F0("RegDeleteValueA", 2),
    FV("RegisterWindowMessageA", 1, 0xC001), F0("BroadcastSystemMessage", 5), F0("PeekMessageA", 5), F0("TranslateMessage", 1), F0("DispatchMessageA", 1),
    {"DefWindowProcA", 4, f_defproc, 0}, F0("CallWindowProcA", 5), FV("CreateWindowExA", 12, 0x220), FV("RegisterClassA", 1, 1), FV("DestroyWindow", 1, 1),
    FV("ShowWindow", 2, 1), FV("UpdateWindow", 1, 1), FV("LoadImageA", 6, 0x221), FV("LoadIconA", 2, 0x221), F0("SetCursor", 1), FV("SetCursorPos", 2, 1),
    FV("ShowCursor", 1, 0xffffffffu), FV("SetForegroundWindow", 1, 1), FV("GetActiveWindow", 0, 0x220), FV("SystemParametersInfoA", 4, 1),
    FV("GetDC", 1, 0x222), FV("ReleaseDC", 2, 1), F0("SetBkColor", 2), F0("SetTextColor", 2), FV("TextOutA", 5, 1),
    {"joyGetNumDevs", 0, f_pressed, 0}, FV("joyGetDevCapsA", 3, 165), FV("joyGetPosEx", 2, 165),
    {"DirectDrawCreate", 3, dd_create, 0}, {"DirectInputCreateA", 4, di_create, 0},
    {"ACreateAudioVoice", 1, a_create, 0}, {"ADestroyAudioVoice", 1, a_destroy, 0}, {"ACreateAudioData", 1, a_data, 0}, {"ADestroyAudioData", 1, a_freedata, 0},
    {"APrimeVoice", 2, a_prime, 0}, {"AStartVoice", 1, a_start, 0}, {"AStopVoice", 1, a_stop, 0}, {"ASetVoiceFrequency", 2, a_rate, 0},
    {"ASetVoiceVolume", 2, a_vol, 0}, {"ASetVoicePanning", 2, a_pan, 0}, {"AGetVoicePosition", 2, a_pos, 0}, {"AGetVoicePanning", 2, a_getpan, 0},
    {"AGetVoiceStatus", 2, a_status, 0}, {"AGetAudioDevCaps", 2, a_caps, 0}, FV("AGetVersion", 0, 0x101), F0("AOpenAudio", 1), F0("AOpenVoices", 1),
    F0("ACloseAudio", 0), F0("AWriteAudioData", 3),
    {0, 0, 0, 0},
};

#define U {"QueryInterface", 3, dd_query, 0}, {"AddRef", 1, c_one, 0}, {"Release", 1, c_ok, 0}
#define OK(n, a) {n, a, c_ok, 0}
#define NO(n, a) {n, a, c_bad, 0}
static const import_t vt_dd[] = {U, OK("Compact", 1), {"CreateClipper", 4, dd_clipper, 0}, {"CreatePalette", 5, dd_palette, 0}, {"CreateSurface", 4, dd_surface, 0},
    NO("DuplicateSurface", 3), NO("EnumDisplayModes", 5), NO("EnumSurfaces", 5), OK("FlipToGDISurface", 1), NO("GetCaps", 3), {"GetDisplayMode", 2, dd_getmode, 0},
    NO("GetFourCCCodes", 3), NO("GetGDISurface", 2), {"GetMonitorFrequency", 2, dd_freq, 0}, {"GetScanLine", 2, dd_scan, 0}, {"GetVerticalBlankStatus", 2, dd_inblank, 0},
    OK("Initialize", 2), OK("RestoreDisplayMode", 1), OK("SetCooperativeLevel", 3), {"SetDisplayMode", 6, dd_mode, 0}, {"WaitForVerticalBlank", 3, dd_wait, 0},
    NO("GetAvailableVidMem", 4), {0, 0, 0, 0}};
static const import_t vt_surf[] = {U, NO("AddAttachedSurface", 2), NO("AddOverlayDirtyRect", 2), {"Blt", 6, s_blt, 0}, NO("BltBatch", 4), {"BltFast", 6, s_bltfast, 0},
    NO("DeleteAttachedSurface", 3), NO("EnumAttachedSurfaces", 3), NO("EnumOverlayZOrders", 4), {"Flip", 3, s_flip, 0}, {"GetAttachedSurface", 3, s_attached, 0},
    OK("GetBltStatus", 2), NO("GetCaps", 2), NO("GetClipper", 2), NO("GetColorKey", 3), NO("GetDC", 2), OK("GetFlipStatus", 2), NO("GetOverlayPosition", 3),
    NO("GetPalette", 2), NO("GetPixelFormat", 2), {"GetSurfaceDesc", 2, s_desc, 0}, OK("Initialize", 3), OK("IsLost", 1), {"Lock", 5, s_lock, 0}, OK("ReleaseDC", 2),
    OK("Restore", 1), OK("SetClipper", 2), OK("SetColorKey", 3), NO("SetOverlayPosition", 3), OK("SetPalette", 2), OK("Unlock", 2), NO("UpdateOverlay", 6),
    NO("UpdateOverlayDisplay", 2), NO("UpdateOverlayZOrder", 3), NO("GetDDInterface", 2), OK("PageLock", 2), OK("PageUnlock", 2), {0, 0, 0, 0}};
static const import_t vt_pal[] = {U, NO("GetCaps", 2), {"GetEntries", 5, p_get, 0}, OK("Initialize", 4), {"SetEntries", 5, p_set, 0}, {0, 0, 0, 0}};
static const import_t vt_clip[] = {U, NO("GetClipList", 4), NO("GetHWnd", 2), OK("Initialize", 3), NO("IsClipListChanged", 2), OK("SetClipList", 3), OK("SetHWnd", 3), {0, 0, 0, 0}};
static const import_t vt_di[] = {U, {"CreateDevice", 4, di_device, 0}, OK("EnumDevices", 5), NO("GetDeviceStatus", 2), NO("RunControlPanel", 3), OK("Initialize", 3), {0, 0, 0, 0}};
static const import_t vt_dev[] = {U, NO("GetCapabilities", 2), OK("EnumObjects", 4), NO("GetProperty", 3), OK("SetProperty", 3), OK("Acquire", 1), OK("Unacquire", 1),
    {"GetDeviceState", 3, dev_state, 0}, {"GetDeviceData", 5, dev_data, 0}, OK("SetDataFormat", 2), OK("SetEventNotification", 2), OK("SetCooperativeLevel", 3),
    NO("GetObjectInfo", 4), NO("GetDeviceInfo", 2), NO("RunControlPanel", 3), OK("Initialize", 4), {0, 0, 0, 0}};

static const import_t *hle[288];
static uint32_t hle_add(const import_t *i)
{
    if (W.hle_count == sizeof hle / sizeof hle[0]) { werror("too many Windows functions"); return 0; }
    hle[W.hle_count] = i;
    return X86_HLE_BASE + W.hle_count++;
}
static uint32_t vtable(const import_t *t)
{
    int n = 0;
    while (t[n].name) n++;
    uint32_t a = object(1, n);
    for (int i = 0; i < n; i++) x86_w32(a + i * 4, hle_add(&t[i]));
    return a;
}

void x86_hle(x86_t *c, uint32_t n)
{
    const import_t *i = n < W.hle_count ? hle[n] : 0;
    if (!i) { werror("call to %08x", (unsigned)(X86_HLE_BASE + n)); return; }
    static const import_t *last;
    if (winpin_trace && i != last && i->fn != f_time) printf("[%s(%x, %x, %x) from %x]\n", i->name, (unsigned)A(0), (unsigned)A(1), (unsigned)A(2), (unsigned)x86_r32(c->r[ESP]));
    last = i;
    if (i->args == HOOK) { c->eip = i->value; i->fn(); return; }      // the program goes on there unless fn says otherwise
    uint32_t v = i->fn ? i->fn() : i->value;
    c->r[EAX] = v;
    c->eip = x86_r32(c->r[ESP]);
    c->r[ESP] += 4 + (i->args > 0 ? i->args * 4 : 0);
    if (W.cur && W.thread[W.cur].sleeping) x86m.stop = true;
}

static uint32_t rd(const uint8_t *p, int n) { uint32_t v = 0; memcpy(&v, p, n); return v; }

// ---- native stand-ins for the engine's drawing routines
// All 40 tables carry the same engine, byte for byte, and two of its routines take two thirds of the time. They are
// found by a hash of their code (the words the loader adjusts left out) and replaced with the functions below,
// which must leave memory exactly as the original does. `harness -n` runs without them to compare.

// Room the native routines share, because the chip's fast memory is short: each uses it only until it returns

// _PINGFX.TSM _drawsprite(screen, x, y, sprite, pitch): the sprite is 16-bit counts: a skip (below zero: to the
// next line as well), then a run length (below zero: the end) followed by that many dots
static uint32_t n_drawsprite(void)
{
    uint32_t to = A(0) + A(1) + A(2) * A(4), from = A(3), pitch = A(4);
    uint8_t *run = scratch;
    for (;;)
    {
        int16_t v;
        do
        {
            if (!x86_get16(from, &v)) return 0;
            from += 2;
            uint32_t before = to;
            to += (uint32_t)(int32_t)v;
            if (to < before) to += 1 + pitch;         // the original steps down a line on carry
            if (!x86_get16(from, &v)) return 0;
            from += 2;
        } while (v == 0);
        if (v < 0) return 0;
        for (uint32_t left = (uint16_t)v; left;)
        {
            uint32_t k = left < 1024 ? left : 1024;
            if (!x86_copy_out(run, from, k) || !x86_copy_in(to, run, k)) return 0;
            from += k; to += k; left -= k;
        }
    }
}

enum { N_DRAWPANEL = 1, N_ADPCM = 9, N_BLIT, N_SORT, N_DRAW, N_POINT, N_LINES, N_PARTS, N_FRAME1, N_FRAME2, N_STEP, N_SLICES, N_PANEL600 = N_SLICES + 7, N_THREADS = N_PANEL600 + 4, N_THREADS_BACK, N_SHADOWPICK, N_VOICEPICK };
static uint32_t native_word[36][12];                     // the words left out of each routine's hash: what they point at

// At 320x240 the dark gaps between the dots of the 800-wide panel only make it dim, so the kit has them filled
static bool solid_panel;
void winpin_solid_panel(bool on) { solid_panel = on; }

// _dotpanl.TSM _DrawPanel800(dots, screen, pitch): the score panel, 200 dots a row, each dot four bytes wide on two
// screen rows (the second through a shading table), every third row left alone
static uint32_t n_drawpanel(void)
{
    uint32_t from = A(0), to = A(1), pitch = A(2);
    uint8_t *shade = scratch, *dots = shade + 256, *top = dots + 200, *low = top + 800;
    uint8_t rows = (uint8_t)x86_r32(W.panel_height);
    if (!x86_copy_out(shade, W.panel_table, 256)) return 0;
    const bool solid = solid_panel && W.screen.width == 800;
    do
    {
        if (!x86_copy_out(dots, from, 200)) return 0;
        for (int i = 0; i < 200; i++)
        {
            uint8_t d = dots[i], t = shade[d];
            top[i * 4] = top[i * 4 + 1] = d; top[i * 4 + 2] = top[i * 4 + 3] = 0;
            low[i * 4] = low[i * 4 + 1] = t; low[i * 4 + 2] = low[i * 4 + 3] = 0;
            if (solid) memset(top + i * 4, d, 4), memset(low + i * 4, d, 4);
        }
        // On a 640-wide screen the 800 bytes run on into the next row, where the original's upper row lands last
        if (!x86_copy_in(to + pitch, low, 800) || !x86_copy_in(to, top, 800)) return 0;
        from += 200;
        to += pitch * 3;
    } while (--rows);
    return 0;
}

// _DrawPanel600, the widest panel a 640-wide screen has room for: three bytes a dot, on two rows of three. The last dot
// also clears the byte after it, and the second row keeps what is there between the first dots of every four.
static uint32_t n_drawpanel600(void)
{
    uint32_t from = A(0), to = A(1), pitch = A(2);
    uint8_t *shade = scratch, *dots = shade + 256, *top = dots + 200, *low = top + 601;
    const uint32_t *word = native_word[N_PANEL600];
    uint8_t rows = (uint8_t)x86_r32(word[0]);
    if (!x86_copy_out(shade, word[1], 256)) return 0;
    do
    {
        if (!x86_copy_out(dots, from, 200) || !x86_copy_out(low, to + pitch, 601)) return 0;
        for (int i = 0; i < 200; i++)
        {
            uint8_t d = dots[i];
            top[i * 3] = top[i * 3 + 1] = d; top[i * 3 + 2] = 0;
            low[i * 3] = low[i * 3 + 1] = shade[d];
            if (i & 2) low[i * 3 + 2] = 0;
        }
        top[600] = low[600] = 0;
        if (!x86_copy_in(to, top, 601) || !x86_copy_in(to + pitch, low, 601)) return 0;
        from += 200;
        to += pitch * 3;
    } while (--rows);
    return 0;
}

// A 16-bit count from a sprite, and the step it makes: below zero also goes to the next line
static bool n_count(uint32_t *from, int16_t *v) { bool ok = x86_get16(*from, v); *from += 2; return ok; }
static bool n_skip(uint32_t *at, int16_t v) { uint32_t before = *at; *at += (uint32_t)(int32_t)v; return *at < before; }

// _erasesprite(screen, x, y, saved, sprite, pitch) and _erasespritedelta (the same, for a sprite of counts only):
// puts back what was under a sprite, run by run
static uint32_t n_erase(bool with_dots)
{
    uint32_t at = A(2) * A(5) + A(1), to = at + A(0), from = at + A(3), sprite = A(4), line = A(5) + 1;
    uint8_t *run = scratch;
    for (;;)
    {
        int16_t v;
        do
        {
            if (!n_count(&sprite, &v)) return 0;
            to += (uint32_t)(int32_t)v;
            if (n_skip(&from, v)) { to += line; from += line; }
            if (!n_count(&sprite, &v)) return 0;
        } while (v == 0);
        if (v < 0) return 0;
        if (with_dots) sprite += (uint16_t)v;
        for (uint32_t left = (uint16_t)v; left;)
        {
            uint32_t k = left < 1024 ? left : 1024;
            if (!x86_copy_out(run, from, k) || !x86_copy_in(to, run, k)) return 0;
            from += k; to += k; left -= k;
        }
    }
}
static uint32_t n_erasesprite(void) { return n_erase(true); }
static uint32_t n_erasespritedelta(void) { return n_erase(false); }

static uint8_t rol8(uint8_t v, int n) { n &= 7; return (uint8_t)(v << n | v >> ((8 - n) & 7)); }

// _masksprite(sprite, base, y, picture, heights, pitch, level): where the table's height map (two bits a dot, four
// rows to a byte) is above the sprite's level, the sprite's dot is replaced by the picture's, so the ball passes
// behind things
static uint32_t n_masksprite(void)
{
    uint32_t sprite = A(0), pitch = A(5);
    uint32_t pic = A(2) * pitch + A(1) + A(3), map = (A(2) >> 2) * pitch + A(1) + A(4);
    uint8_t bits = rol8(3, (A(2) & 3) * 2), level = rol8((uint8_t)A(6), (A(2) & 3) * 2);
    uint8_t *dots = scratch, *under = dots + 512, *high = under + 512;
    for (;;)
    {
        int16_t v;
        do
        {
            if (!n_count(&sprite, &v)) return 0;
            pic += (uint32_t)(int32_t)v;
            if (n_skip(&map, v))
            {
                pic += 1 + pitch;
                map += 1;
                level = rol8(level, 2);
                bits = rol8(bits, 2);
                if (bits & 1) map += pitch;       // every fourth line the height map moves on a row
            }
            if (!n_count(&sprite, &v)) return 0;
        } while (v == 0);
        if (v < 0) return 0;
        for (uint32_t left = (uint16_t)v; left;)
        {
            uint32_t k = left < 512 ? left : 512;
            if (!x86_copy_out(dots, sprite, k) || !x86_copy_out(under, pic, k) || !x86_copy_out(high, map, k)) return 0;
            bool changed = false;
            for (uint32_t i = 0; i < k; i++)
                if ((uint8_t)(high[i] & bits) > level) { dots[i] = under[i]; changed = true; }
            if (changed && !x86_copy_in(sprite, dots, k)) return 0;
            sprite += k; pic += k; map += k; left -= k;
        }
    }
}

// _shadowsprite(sprite, base, y, picture, shades, pitch): fills the sprite with the picture's dots, darkened
static uint32_t n_shadowsprite(void)
{
    uint32_t sprite = A(0), pitch = A(5), pic = A(2) * pitch + A(1) + A(3);
    uint8_t *shade = scratch, *dots = shade + 256;
    if (!x86_copy_out(shade, A(4), 256)) return 0;
    for (;;)
    {
        int16_t v;
        do
        {
            if (!n_count(&sprite, &v)) return 0;
            if (n_skip(&pic, v)) pic += 1 + pitch;
            if (!n_count(&sprite, &v)) return 0;
        } while (v == 0);
        if (v < 0) return 0;
        for (uint32_t left = (uint16_t)v; left;)
        {
            uint32_t k = left < 512 ? left : 512;
            if (!x86_copy_out(dots, pic, k)) return 0;
            for (uint32_t i = 0; i < k; i++) dots[i] = shade[dots[i]];
            if (!x86_copy_in(sprite, dots, k)) return 0;
            sprite += k; pic += k; left -= k;
        }
    }
}

// _tintsprite(sprite, base, y, picture, tints, pitch): recolours the sprite's dots by the picture under them, through
// a table of 256 rows (the picture's dot) of 256 (the sprite's)
static uint32_t n_tintsprite(void)
{
    uint32_t sprite = A(0), tints = A(4), pitch = A(5), pic = A(2) * pitch + A(1) + A(3);
    uint8_t *dots = scratch, *under = dots + 512;
    for (;;)
    {
        int16_t v;
        do
        {
            if (!n_count(&sprite, &v)) return 0;
            if (n_skip(&pic, v)) pic += 1 + pitch;
            if (!n_count(&sprite, &v)) return 0;
        } while (v == 0);
        if (v < 0) return 0;
        for (uint32_t left = (uint16_t)v; left;)
        {
            uint32_t k = left < 512 ? left : 512, page = 0;
            const uint8_t *tint = 0;                     // the page of the table last looked at
            if (!x86_copy_out(dots, sprite, k) || !x86_copy_out(under, pic, k)) return 0;
            for (uint32_t i = 0; i < k; i++)
            {
                uint32_t at = tints + (under[i] << 8 | dots[i]);
                if (!tint || at - page >= X86_PAGE)
                {
                    page = at & ~(X86_PAGE - 1);
                    if (!(tint = x86_see(page, X86_PAGE))) return 0;
                }
                dots[i] = tint[at - page];
            }
            if (!x86_copy_in(sprite, dots, k)) return 0;
            sprite += k; pic += k; left -= k;
        }
    }
}

// ---- and for its loading: 94% of the work of loading a table is in three routines of file.CPP and pixmap.CPP. They
// take their arguments in registers. The first two are replaced in part, so that reading the file, the end of the
// file and errors stay with the original.

// file::lzssnextblock(), at the head of its loop: unpacks into the 4 KB ring of the file object (ESI) while less
// than 2 KB is waiting there and the input buffer holds a whole step (3 bytes at most). The original does the rest.
static uint32_t n_unpack(void)
{
    uint32_t obj = CPU->r[ESI], f[9];                    // 0x38 input, 0x40 next, 0x44 end, 0x48 ring, 0x50 flags, 0x54 in, 0x58 out
    uint8_t *ring = scratch, *in = scratch + 4096;
    if (!x86_copy_out(f, obj + 0x38, sizeof f)) return 0;
    uint32_t pos = f[2], end = f[3], flags = f[6], to = f[7], from = f[8], start = to, made = 0;
    if (end <= 1024 && pos < end && end - pos >= 3 && to < 4096 && ((to - from) & 4095) < 2048
        && x86_copy_out(ring, f[4], 4096) && x86_copy_out(in + pos, f[0] + pos, end - pos))
    {
        while (((to - from) & 4095) < 2048 && end - pos >= 3)
        {
            flags >>= 1;
            if (!(flags & 0x100)) flags = 0xFF00 | in[pos++];
            if (flags & 1) { ring[to] = in[pos++]; to = (to + 1) & 4095; made++; continue; }
            uint32_t at = in[pos] | (in[pos + 1] & 0xF0) << 4, n = (in[pos + 1] & 15) + 3;
            pos += 2;
            made += n;
            for (; n; n--, at++) { ring[to] = ring[at & 4095]; to = (to + 1) & 4095; }
        }
        uint32_t first = made < 4096 - start ? made : 4096 - start;
        x86_copy_in(f[4] + start, ring + start, first);
        if (made > first) x86_copy_in(f[4], ring, made - first);
        f[2] = pos; f[6] = flags; f[7] = to;
        x86_copy_in(obj + 0x40, &f[2], 4);
        x86_copy_in(obj + 0x50, &f[6], 8);
    }
    CPU->r[EDI] = to - from;                             // the two instructions the jump stands on
    return 0;
}

// file::readblock(to, size), its copy loop: EAX bytes (1 to 4095) from the ring to EDI
static uint32_t n_takeblock(void)
{
    uint32_t obj = CPU->r[ESI], n = CPU->r[EAX], ring = x86_r32(CPU->r[ECX]), from = x86_r32(obj + 0x58);
    while (n && !x86m.error)
    {
        uint32_t k = from < 4096 ? 4096 - from : 1;
        if (k > n) k = n;
        if (!x86_copy_out(scratch, ring + from, k) || !x86_copy_in(CPU->r[EDI], scratch, k)) { werror("bad address while loading"); return 0; }
        CPU->r[EDI] += k;
        from = (from + k) & 4095;
        n -= k;
    }
    x86_w32(obj + 0x58, from);
    CPU->r[EAX] = 0;
    CPU->r[EBX] = ring;
    CPU->r[EDX] = from;
    return 0;
}

// palette::findcolour(red, green, blue): the nearest of 256 colours, the first of equals
static uint32_t n_findcolour(void)
{
    uint32_t colours = x86_r32(CPU->r[EAX]), found = 0;
    int32_t r = CPU->r[EDX], g = CPU->r[EBX], b = CPU->r[ECX], d = 0;
    float best = 268435440.0f;
    if (!x86_copy_out(scratch, colours, 1024)) { werror("bad address of a palette"); return 0; }
    for (int i = 0; i < 256; i++)
    {
        int32_t dr = scratch[i * 4] - r, dg = scratch[i * 4 + 1] - g, db = scratch[i * 4 + 2] - b;
        d = (int32_t)((uint32_t)dr * dr + (uint32_t)dg * dg + (uint32_t)db * db);
        if (d < best) { best = d; found = i; }
    }
    CPU->r[EBX] = 256;
    CPU->r[ECX] = d;
    CPU->r[EDX] = colours + 1024;
    return found;
}

// ---- and for play: sound, collision, the balls' movement and the list of dirty rectangles (mixer.CPP, collmap.CPP,
// motion.CPP, dq.CPP). Some do the common case and hand the rest to the original. All sums are in single precision:
// for one + - or * rounded at once that gives the same bits as the original's registers, and the chip has the hardware.


static inline float fl(uint32_t v) { float f; memcpy(&f, &v, 4); return f; }
static inline uint32_t bits(float f) { uint32_t v; memcpy(&v, &f, 4); return v; }
static int32_t cut(float f) { return f > -2147483648.0f && f < 2147483648.0f ? (int32_t)f : INT32_MIN; }

static void give_back(int args) { CPU->eip = x86_r32(CPU->r[ESP]); CPU->r[ESP] += 4 + args * 4; }
// Leaves a routine to the original: the jump stands on its first five instructions, each a push
static void leave_it(void)
{
    static const uint8_t saved[5] = {EBX, ECX, EDX, ESI, EDI};
    for (int i = 0; i < 5; i++) x86_push(CPU, CPU->r[saved[i]]);
}

// Two slips of the game itself, which read whatever happens to lie in memory. Both stay in with winpin_native off.
// kernel run(), a ball's shadow: a table may ask for a shadow picture it does not have (Golf's first scoop asks for its
// second, and its bank holds one). The ball then gets the first one, for this and for the later steps of the drawing.
static uint32_t n_shadowpick(void)
{
    uint32_t bp = CPU->r[EBP], ofs = x86_r32(bp - 0x60) * 0xE8, ball = x86_r32(x86_r32(bp - 0x64)) + ofs;
    uint32_t pick = x86_r32(ball + 0x90);
    if (pick >= x86_r32(native_word[N_SHADOWPICK][0] + 4)) x86_w32(ball + 0x90, pick = 0);
    CPU->r[EDX] = ofs;
    CPU->r[EAX] = pick;
    return 0;
}
// soundmixer::update, which voices to go on decoding: a voice keeps pointing at its sound after that is deleted (the match
// at the end of a game), and new contents can look like a packed sound. A voice that really plays one has a buffer.
static uint32_t n_voicepick(void)
{
    uint32_t voice = x86_r32(CPU->r[ESP] + 8), sound = x86_r32(voice + 4);
    CPU->r[EAX] = voice; CPU->r[ECX] = sound;
    if (!sound || !x86_r32(voice + 0x2C) || (x86_r32(sound + 0x18) & 255) != 2) CPU->eip -= 0x11 + 0x24;    // the next voice
    return 0;
}

// soundmixer::adpcm_decode(voice, to, count): 4-bit IMA ADPCM, high half first, going round at the end of a loop
static uint32_t n_adpcm(void)
{
    uint32_t voice = CPU->r[EDX], to = CPU->r[EBX], v[9], s[6];     // voice: 4 sound, 0x18 value, 0x1C step, 0x20 place
    int32_t left = CPU->r[ECX];                                     // sound: 0 data, 4 length, 8 loop, 0x10 value, 0x14 step
    int32_t *step = (int32_t *)scratch, *move = step + 89;
    int16_t *out = (int16_t *)(move + 16);
    uint8_t *in = (uint8_t *)(out + 256);
    if (!x86_copy_out(v, voice, sizeof v) || !x86_copy_out(step, native_word[N_ADPCM][0], 89 * 4)
        || !x86_copy_out(move, native_word[N_ADPCM][1], 16 * 4)) return 0;
    int32_t value = v[6], at = v[7];
    if (left > 0 && !x86_copy_out(s, v[1], sizeof s)) return 0;
    if (at < 0 || at > 88) { werror("a sound is damaged"); return 0; }
    while (left > 0)
    {
        int32_t n = s[1] - v[8];
        if (n > left) n = left;
        uint32_t from = s[0] + (v[8] >> 1);
        for (int32_t done = 0; done < n;)
        {
            int32_t k = n - done < 256 ? n - done : 256;
            if (!x86_copy_out(in, from, (k + 1) >> 1)) return 0;
            for (int32_t i = 0; i < k; i++)
            {
                uint32_t code = i & 1 ? in[i >> 1] & 15 : in[i >> 1] >> 4;
                int32_t now = step[at], d = now >> 3;
                if (code & 4) d += now;
                if (code & 2) d += now >> 1;
                if (code & 1) d += now >> 2;
                value += code & 8 ? -d : d;
                if (value > 32767) value = 32767;
                if (value < -32768) value = -32768;
                at += move[code];
                if (at < 0) at = 0;
                if (at > 88) at = 88;
                out[i] = value;
            }
            if (!x86_copy_in(to, out, k * 2)) return 0;
            to += k * 2; from += k >> 1; done += k;
        }
        left -= n;
        v[8] += n;
        if (v[8] < s[1]) continue;
        if (s[2] == 0xFFFFFFFF) { x86_zero(to, left > 0 ? left * 2 : 0); break; }
        if (s[2] >= s[1] || s[5] > 88) { werror("a sound is damaged"); return 0; }
        v[8] = s[2]; value = s[4]; at = s[5];
    }
    v[6] = value; v[7] = at;
    x86_copy_in(voice + 0x18, &v[6], 12);
    return 0;
}

// collisionmap::operator()(layer, x, y): which wall is at a place, or -1, and which part of it (0 to 3)
static int32_t wall_at(uint32_t map, int32_t layer, int32_t x, int32_t y, uint32_t *part)
{
    uint32_t m[11], rec[3], span[3];                     // 0 rows, 8 spans, 0x10 walls, 0x18 dots, 0x20 dx, 0x24 dy, 0x28 rows a layer
    if (!x86_copy_out(m, map, sizeof m) || !m[8] || !m[9]) return -1;
    int32_t row = y / (int32_t)m[9], col = x / (int32_t)m[8];
    uint32_t at = m[0] + (layer * m[10] + row) * 12;
    if (!x86_copy_out(rec, at, 12)) return -1;
    int32_t low = rec[2], high = rec[1] + low - 1;
    while (high >= low)
    {
        int32_t mid = (low + high) / 2;
        uint32_t sp = m[2] + mid * 12;
        if (!x86_copy_out(span, sp, 12)) return -1;
        if (col < (int32_t)span[0]) { high = mid - 1; continue; }
        if (col > (int32_t)span[1]) { low = mid + 1; continue; }
        uint32_t found[2] = {at, sp};
        x86_copy_in(map + 0x2C, found, 8);
        uint8_t dot; uint16_t wall;
        if (!x86_copy_out(&dot, m[6] + (col - (int32_t)span[0]) + span[2], 1)) return -1;
        if (!x86_copy_out(&wall, m[4] + (rec[0] + (dot & 63)) * 2 - 2, 2)) return -1;
        *part = dot >> 6;
        return wall;
    }
    return -1;
}
static uint32_t n_pix(void)
{
    uint32_t to = CPU->r[EDX], r[2];
    int32_t wall = wall_at(CPU->r[EAX], CPU->r[EBX], CPU->r[ECX], A(0), &r[1]);
    r[0] = wall;
    x86_copy_in(to, r, wall < 0 ? 4 : 8);
    CPU->r[EAX] = to;
    give_back(1);
    return 0;
}

// checkpoint(time, ball, point, moving part): what lies at a point of the ball's edge. Returns true when it is a wall
// to bounce off, which is the original's work; `last` is the wall found before this one.
static bool wall_hit(uint32_t ball, int32_t layer, float x, float y, uint32_t moving, uint32_t *last)
{
    const uint32_t *w = native_word[N_POINT];            // 2 map, 4 walls, 5 groups, 6 last wall
    uint32_t part, edge, set[9];
    int32_t wall = wall_at(w[2], layer, cut(x), cut(y), &part);
    if (wall < 0) return false;
    edge = x86_r32(w[4]) + wall * 40;
    if (edge == *last) return false;
    uint32_t group = x86_r32(edge + 0x20);
    if (!x86_copy_out(set, x86_r32(w[5]) + group * 44 + 0x18, 16)) return false;      // 0x18 on, 0x20 moving, 0x24 action
    if (set[0] && (moving ? set[2] && x86_r32(moving + 12) == group : !set[2]))
    {
        if (part < 3) return true;
        if (!moving && !x86_r32(ball + 0xC4) && x86_r32(edge + 0x24) && set[3])
        {
            x86_w32(ball + 0xC4, edge);
            x86_w32(ball + 0xC0, x86_r32(w[5]) + group * 44);
        }
    }
    *last = edge;
    return false;
}
static bool ball_next(uint32_t ball, float time)         // where the ball would be after `time`
{
    uint32_t b[5];
    if (!x86_copy_out(b, ball + 0x1C, 16)) return false;
    float x = time * fl(b[2]), y = time * fl(b[3]);
    b[0] = bits(fl(b[0]) + x); b[1] = bits(fl(b[1]) + y);
    return x86_copy_in(ball + 0xAC, b, 8);
}
static uint32_t n_checkpoint(void)
{
    uint32_t ball = A(1), at[2], last = x86_r32(native_word[N_POINT][6]), before = last;
    if (!x86_copy_out(at, A(2), 8) || !ball_next(ball, fl(A(0)))
        || wall_hit(ball, x86_r32(ball + 0x10), fl(at[0]), fl(at[1]), A(3), &last)) { leave_it(); return 0; }
    if (last != before) x86_w32(native_word[N_POINT][6], last);
    give_back(4);
    return 0;
}

// checklines(time, ball, moving part): checkpoint at the middle of the ball and one dot of the map around it
static uint32_t n_checklines(void)
{
    const uint32_t *w = native_word[N_LINES];
    uint32_t ball = A(1), at[2], last = 0;
    if (!native_word[N_POINT][2] || !x86_copy_out(at, ball + 0x1C, 8) || !ball_next(ball, fl(A(0)))) { leave_it(); return 0; }
    float x = fl(at[0]), y = fl(at[1]);
    int32_t layer = x86_r32(ball + 0x10), dy = x86_r32(w[2]), dx = x86_r32(w[4]);
    if (wall_hit(ball, layer, x, y, A(2), &last) || wall_hit(ball, layer, x, y + (float)dy, A(2), &last)
        || wall_hit(ball, layer, x + (float)dx, y, A(2), &last) || wall_hit(ball, layer, x, y + (float)-dy, A(2), &last)
        || wall_hit(ball, layer, x + (float)-dx, y, A(2), &last)) { leave_it(); return 0; }
    x86_w32(w[0], last);
    give_back(3);
    return 0;
}

// checkmovingparts(time, ball): nothing to do while no flipper or other moving part is near
static uint32_t n_checkparts(void)
{
    const uint32_t *w = native_word[N_PARTS];            // 0 list of parts, 1 groups, 2 ball's radius
    uint32_t ball = A(1), list[3], at[2], groups = x86_r32(w[1]), layer = x86_r32(ball + 0x10);
    float radius = (float)(int32_t)x86_r32(w[2]);
    if (!x86_copy_out(list, w[0], 12) || !x86_copy_out(at, ball + 0x1C, 8)) { leave_it(); return 0; }
    for (uint32_t i = 0; i < list[2]; i++)
    {
        uint32_t part = x86_r32(list[0] + i * 4), p[8];                 // from 0xC: group, radius, x, y; 0x24: shift
        if (!part) continue;
        if (!x86_copy_out(p, part + 12, 32)) { leave_it(); return 0; }
        uint32_t group = groups + p[0] * 44;
        if (!x86_r32(group + 0x18) || x86_r32(group + 0x10) != layer) continue;
        float reach = radius + fl(p[1]);
        float dx = (fl(p[2]) + fl(p[6])) - fl(at[0]), dy = (fl(p[3]) + fl(p[7])) - fl(at[1]);
        if (!(dx * dx + dy * dy > reach * reach * 1.0001f) || reach < 0) { leave_it(); return 0; }    // near or close to it
    }
    give_back(2);
    return 0;
}

// lightbank::update(time). Bank: 0xC lights, 0x10 their number, 0x18 whether they move round; light: 0 lit, 4 what it is
// doing (0 off, 1 to 3 blinking, 4 on). The first light from `i` on that is not simply off or on as it should be:
static uint32_t busy_light(uint32_t lights, uint32_t i, uint32_t count, uint8_t *doing)
{
    for (; i < count; i++)
    {
        uint32_t light[2];
        if (!x86_copy_out(light, lights + i * 0x24, 8)) break;
        *doing = (uint8_t)light[1];
        if (*doing <= 4 && !(*doing == 0 && !light[0]) && !(*doing == 4 && light[0])) break;
    }
    return i;
}
static uint32_t n_lights(void)                           // the whole routine, when no light has anything to do
{
    uint32_t bank[4];
    uint8_t doing;
    if (!x86_copy_out(bank, CPU->r[EAX] + 0xC, 16) || (uint8_t)bank[3]
        || busy_light(bank[0], 0, bank[1], &doing) < bank[1]) { leave_it(); return 0; }
    give_back(1);
    return 0;
}
static uint32_t n_lights_next(void)                      // the head of its loop: straight to the next light with work
{
    uint32_t local = CPU->r[EBP], list[2], i = x86_r32(local + 0x6E);
    uint8_t doing = 0;
    if (!x86_copy_out(list, CPU->r[EDI], 8)) return 0;
    i = busy_light(list[0], i, list[1], &doing);
    if (i >= list[1]) { CPU->r[EAX] = 0; CPU->eip -= 0xD49 - 0x276; return 0; }
    x86_w32(local + 0x6E, i);
    x86_w32(local + 0x7A, i * 0x18);
    CPU->r[ESI] = i * 0x24;
    CPU->r[EBX] = list[0];
    CPU->r[EAX] = list[0] + i * 0x24;
    CPU->r[EDX] = doing;                                 // the program goes on at its jump by this number
    return 0;
}

// thread::updateall(time), its loop. Thread: 8 methods (0 delete, 4 update, 8 begin), 0x10 stops with the game, 0x14
// running, 0x18 to begin, 0x1C finished, 0x20 left out, 0x24 its time, 0x28 this step, 0x2C steps. Calls of update are
// made by the original's own instruction; finishing and beginning a thread are left to it whole.
static void threads_from(void)
{
    #define GO(at) (CPU->eip += (uint32_t)(at) - 0xFB)   // from the routine's end, where both stand-ins come out
    const uint32_t *w = native_word[N_THREADS];          // 0 list, 2 call of gamepaused, which only reads a word
    uint32_t list[3], paused = CPU->eip - 0xFB + 0xA1 + w[2], t[12];
    if (!x86_copy_out(list, w[0], 12)) return;
    for (; CPU->r[EBX] < list[2]; CPU->r[EBX]++)
    {
        uint32_t at = x86_r32(list[0] + CPU->r[EBX] * 4);
        if (!at || !x86_copy_out(t, at, sizeof t)) { werror("bad thread"); return; }
        if (t[7]) { CPU->r[ESI] = at; GO(0x43); return; }
        if (t[8]) continue;
        if (t[6]) { CPU->r[EAX] = at; CPU->r[EDX] = 0; GO(0x85); return; }
        if (!t[5] || (t[4] && x86_r32(x86_r32(paused + 1)))) continue;
        t[9] = bits(fl(t[9]) + fl(A(6)));
        t[10] = A(6);
        t[11]++;
        if (!x86_copy_in(at + 0x24, t + 9, 12)) return;
        CPU->r[EAX] = at; CPU->r[EDX] = t[2]; CPU->r[ESI] = A(6);
        GO(0xDA);
        return;
    }
    CPU->r[EAX] = 0;
}
static uint32_t n_threads(void) { threads_from(); return 0; }
static uint32_t n_threads_back(void)                     // after an update
{
    uint32_t at = x86_r32(x86_r32(CPU->r[ECX]) + CPU->r[EBX] * 4);
    if (x86_r32(at + 0x1C)) { CPU->r[EAX] = at; GO(0xE7); return 0; }
    CPU->r[EBX]++;
    threads_from();
    return 0;
    #undef GO
}

// computeframe(time), its loops over the balls. Ball: 0 in play, 8 held, 0x1C place, 0x24 speed, 0x2C pull,
// 0x38 drag, 0xA4 old place, 0xAC next place, 0xB8 and 0xBC last touched, 0xC0 and 0xC4 touched
#define BALL 0xE8
static bool ball_on(uint32_t ball) { uint8_t on = 0; x86_copy_out(&on, ball, 1); return on == 1; }

static uint32_t n_frame2(void)                           // moves the balls, notes what they touched
{
    uint32_t local = CPU->r[EBP], table[2], b[8], push[4];
    if (!x86_copy_out(table, native_word[N_FRAME2][1], 8)) return 0;
    float time = fl(x86_r32(local + 0x6E));
    bool touched = false;
    for (uint32_t i = 0, ball = table[0]; i < table[1]; i++, ball += BALL)
    {
        if (!ball_on(ball)) continue;
        if (x86_r32(ball + 0xC4)) touched = true;
        if (x86_r32(ball + 8) || !x86_copy_out(b, ball + 0x1C, 32)) continue;
        for (int k = 0; k < 2; k++)
        {
            float way = time * fl(b[2 + k]), pull = time * fl(b[4 + k]);
            b[k] = push[k] = bits(fl(b[k]) + way);
            float speed = fl(b[2 + k]) + pull;
            b[2 + k] = bits(speed * fl(b[7]));
        }
        x86_copy_in(ball + 0x1C, b, 16);
        x86_copy_in(ball + 0xAC, push, 8);
    }
    CPU->r[EAX] = 0;
    if (touched)                                         // the original's third loop tells the table's own program
    {
        CPU->r[ESI] = native_word[N_FRAME2][1];
        CPU->eip += 0x4149C2 - 0x414B61;
        return 0;
    }
    for (uint32_t i = 0, ball = table[0]; i < table[1]; i++, ball += BALL)
    {
        if (!ball_on(ball)) continue;
        uint32_t t[2];
        if (!x86_copy_out(t, ball + 0xB8, 8)) continue;
        if (t[1]) x86_w32(ball + 0xB4, 1);
        t[0] = x86_r32(ball + 0xC0); t[1] = 0;
        x86_copy_in(ball + 0xB8, t, 8);
    }
    return 0;
}

static uint32_t n_frame1(void)                           // gets the balls ready and finds the first one in play
{
    uint32_t local = CPU->r[EBP], table[2], first = 0;
    if (!x86_copy_out(table, native_word[N_FRAME1][0], 8)) return 0;
    for (uint32_t i = 0, ball = table[0]; i < table[1]; i++, ball += BALL)
    {
        uint32_t none[2] = {0, 0}, at[2];
        x86_copy_in(ball + 0xC0, none, 8);
        if (x86_copy_out(at, ball + 0x1C, 8)) x86_copy_in(ball + 0xA4, at, 8);
    }
    while (first < table[1] && !ball_on(table[0] + first * BALL)) first++;
    CPU->r[EAX] = first < table[1];
    x86_w32(local + 0x2A, native_word[N_FRAME1][0]);
    x86_w32(local + 0x2E, first < table[1] ? first : 0);
    if (first == table[1]) CPU->eip += 0x414831 - 0x414632;
    return 0;
}

// _blitquadtoscreen(shift, line shift, x, y, width, height, picture, pitch): copies a rectangle, in whole words
static void quad(uint32_t to, uint32_t lines, uint32_t x, uint32_t y, uint32_t w, uint32_t h, uint32_t from, uint32_t pitch)
{
    const uint32_t *word = native_word[N_BLIT];
    uint32_t row = x86_r32(word[0]);
    to += (y + lines) * row + (x & ~3u) + x86_r32(word[1]);
    from += y * pitch + (x & ~3u);
    w = (w + 7) >> 2 << 2;
    for (; h; h--, to += row, from += pitch)
        for (uint32_t done = 0; done < w;)
        {
            uint32_t k = w - done < 1024 ? w - done : 1024;
            if (!x86_copy_out(scratch, from + done, k) || !x86_copy_in(to + done, scratch, k)) return;
            done += k;
        }
}
static uint32_t n_blit(void) { quad(A(0), A(1), A(2), A(3), A(4), A(5), A(6), A(7)); return 0; }

// dq::dq, its search for the place of a new rectangle: lists are {items, room, count}
static uint32_t n_place(void)
{
    uint32_t list[3], i = 0;
    int32_t key = x86_r32(CPU->r[EBP]);
    if (x86_copy_out(list, CPU->r[ESI], 12))
        while (i < list[2] && key >= (int32_t)x86_r32(x86_r32(list[0] + i * 4))) i++;
    CPU->r[EAX] = i;
    return 0;
}

// dq::update, its sort by height (item: 4 x, 8 y, 0xC width, 0x10 height)
static uint32_t n_sort(void)
{
    uint32_t *item = (uint32_t *)scratch;
    int32_t *y = (int32_t *)scratch + 256;
    uint32_t list[3];
    if (!x86_copy_out(list, native_word[N_SORT][0], 12)) return 0;
    uint32_t n = list[2];
    if (n > 256) { werror("too many rectangles"); return 0; }
    if (!n || !x86_copy_out(item, list[0], n * 4)) return 0;
    for (uint32_t i = 0; i < n; i++) y[i] = x86_r32(item[i] + 8);
    bool moved = false;
    for (uint32_t i = 0; i < n; i++)
        for (uint32_t j = i + 1; j < n; j++)
            if (y[j] < y[i])
            {
                uint32_t a = item[i]; item[i] = item[j]; item[j] = a;
                int32_t b = y[i]; y[i] = y[j]; y[j] = b;
                moved = true;
            }
    if (moved) x86_copy_in(list[0], item, n * 4);
    return 0;
}

// dq::update, its drawing loop: a rectangle that overlaps the next one is joined to it when that is less work
static uint32_t n_draw(void)
{
    const uint32_t *w = native_word[N_DRAW];             // 3 view, 5 and 6 the hidden page's pitch and dots
    uint32_t local = CPU->r[EBP], list[3], i = x86_r32(local - 0x3C), j = x86_r32(local - 0x44);
    bool half = x86_r32(w[3]) == 2 || !native_word[N_BLIT][0];
    uint32_t pitch = x86_r32(w[5]), page = x86_r32(w[6]);
    if (!x86_copy_out(list, x86_r32(local - 0x40), 12)) return 0;
    for (; i < list[2]; i = j++)
    {
        int32_t a[4], b[4];
        if (!x86_copy_out(a, x86_r32(list[0] + i * 4) + 4, 16)) return 0;
        if (!a[2] || !a[3]) continue;
        if (j < list[2])
        {
            uint32_t next = x86_r32(list[0] + j * 4) + 4;
            if (!x86_copy_out(b, next, 16)) return 0;
            int32_t right = a[0] + a[2], right2 = b[0] + b[2], low = a[1] + a[3], low2 = b[1] + b[3];
            if (low > b[1] && b[0] < right && a[0] < right2)
            {
                int32_t x = a[0] < b[0] ? a[0] : b[0], wide = (right > right2 ? right : right2) - x;
                int32_t high = (low > low2 ? low : low2) - a[1];
                if (b[2] * b[3] + a[2] * a[3] > wide * high)
                {
                    b[0] = x; b[1] = a[1]; b[2] = wide; b[3] = high;
                    x86_copy_in(next, b, 16);
                    continue;
                }
            }
        }
        if (half)                                        // the half-size views stay with the original
        {
            x86_w32(local - 0x3C, i);
            x86_w32(local - 0x44, j);
            CPU->eip += 0x42D6A0 - 0x42D79C;
            return 0;
        }
        quad(0, CPU->r[ESI], a[0], a[1], a[2], a[3], page, pitch);
    }
    return 0;
}

// _Unpack(from, to): the score panel's pictures. Three bits a dot, in runs of (skip 8 bits, length 8 bits), or whole
static uint32_t n_panelpicture(void)
{
    uint32_t from = A(0), to = A(1), runs = x86_r32(from), have = 0;
    uint64_t hold = 0;
    from += 4;
    if (!runs)
    {
        for (int i = 0; i < 600; i++, from += 3, to += 8)
        {
            uint32_t v = x86_r32(from);
            uint8_t dots[8];
            for (int k = 0; k < 8; k++, v >>= 3) dots[k] = (v & 7) + 0xF8;
            if (!x86_copy_in(to, dots, 8)) return 0;
        }
        return from;
    }
    #define BITS(n) ({ if (have < (n)) { hold |= (uint64_t)x86_r32(from) << have; from += 4; have += 32; } \
                       uint32_t v_ = hold & ((1u << (n)) - 1); hold >>= (n); have -= (n); v_; })
    for (; runs && !x86m.error; runs--)
    {
        uint8_t dots[256];
        to += BITS(8);
        uint32_t n = BITS(8);
        for (uint32_t i = 0; i < n; i++) dots[i] = BITS(3) + 0xF8;
        if (n && !x86_copy_in(to, dots, n)) return 0;
        to += n;
    }
    #undef BITS
    return from;                                         // the original leaves this in EAX, and its caller goes on from there
}

// The C library's __CHP (cuts off a fraction) and __STOSD (fills words), and itrackcontainerbase::find
static uint32_t n_chp(void) { CPU->st[CPU->top] = trunc(CPU->st[CPU->top]); return CPU->r[EAX]; }
static uint32_t n_stosd(void)
{
    uint32_t to = CPU->r[EAX], left = CPU->r[ECX], some[64];
    for (int i = 0; i < 64; i++) some[i] = CPU->r[EDX];
    CPU->r[ECX] = 0;
    while (left)
    {
        uint32_t k = left < 64 ? left : 64;
        if (!x86_copy_in(to, some, k * 4)) break;
        to += k * 4; left -= k;
    }
    return to;
}
static uint32_t n_find(void)
{
    uint32_t list[3], what = CPU->r[EDX], item[32];
    if (!x86_copy_out(list, CPU->r[EAX], 12)) return 0;
    for (uint32_t i = 0; i < list[2]; i++)
    {
        if (!(i & 31) && !x86_copy_out(item, list[0] + i * 4, (list[2] - i < 32 ? list[2] - i : 32) * 4)) return 0;
        if (item[i & 31] == what) return i;
    }
    return 0xFFFFFFFF;
}

#define CDECL_0 {0xC8, 0, 0, 0, 0x56, 0x57, 0x53, 0x8B}          // enter 0,0; push esi, edi, ebx; mov
#define CDECL_4 {0xC8, 4, 0, 0, 0x56, 0x57, 0x53, 0x8B}          // enter 4,0; ...
// len, hash: of the whole routine, with the 4 bytes at each `skip` left out (addresses the loader adjusts, calls).
// at, on: for a part of a routine, where the jump goes and where the program goes on (0, 0: the whole routine)
static const struct { const char *name; hle_fn fn; uint16_t len; uint32_t hash; uint8_t start[8]; uint16_t skip[12], at, on; } natives[] = {
    {"drawsprite", n_drawsprite, 76, 0xa3bc738e, CDECL_0, {0}, 0, 0},
    {"DrawPanel800", n_drawpanel, 147, 0x8a25ff7d, CDECL_0, {33, 51, 71, 94, 115}, 0, 0},
    {"erasesprite", n_erasesprite, 92, 0x2c0dc1a6, CDECL_4, {0}, 0, 0},
    {"erasespritedelta", n_erasespritedelta, 92, 0x709634ec, CDECL_4, {0}, 0, 0},
    {"masksprite", n_masksprite, 140, 0x5ef0738c, CDECL_0, {0}, 0, 0},
    {"shadowsprite", n_shadowsprite, 80, 0x351d09d0, CDECL_0, {0}, 0, 0},
    {"lzssnextblock", n_unpack, 651, 0x73d505f2, {0x53, 0x51, 0x52, 0x56, 0x57, 0x55, 0x83, 0xEC}, {0x7B, 0xFE, 0x18C, 0x202}, 0x0E, 0x14},
    {"readblock", n_takeblock, 270, 0x414287a3, {0x51, 0x56, 0x57, 0x55, 0x83, 0xEC, 0x0C, 0x89}, {0x4D, 0xCF, 0xF5, 0x100}, 0x8A, 0xA5},
    {"findcolour", n_findcolour, 149, 0xdef5ffb7, {0x56, 0x57, 0x55, 0x83, 0xEC, 0x18, 0x89, 0x54}, {0}, 0, 0},
    [N_ADPCM] = {"adpcm_decode", n_adpcm, 409, 0x36b326ed, {0x56, 0x57, 0x55, 0x83, 0xEC, 0x20, 0x89, 0x54}, {0x1F, 0x94, 0x103, 0x15E, 0x179}, 0, 0},
    [N_BLIT] = {"blitquadtoscreen", n_blit, 103, 0x8c3e4d7c, {0xC8, 8, 0, 0, 0x56, 0x57, 0x53, 0x8B}, {0x12, 0x29, 0x49}, 0, 0},
    [N_SORT] = {"dq::update sort", n_sort, 155, 0x5a90cb90, {0xB8, 0x01, 0x00, 0x00, 0x00, 0xEB, 0x02, 0x89}, {0xe}, 0x0D, 0x9B},
    [N_DRAW] = {"dq::update draw", n_draw, 439, 0x7761cf38, {0x8B, 0x45, 0xC0, 0x8B, 0x55, 0xC4, 0x8B, 0x00}, {0x12, 0x1D, 0x170, 0x181, 0x196, 0x19C, 0x1A3, 0x1B0}, 0, 0x270},
    [N_POINT] = {"checkpoint", n_checkpoint, 438, 0x00b7af9e, {0x53, 0x51, 0x52, 0x56, 0x57, 0x55, 0x83, 0xEC}, {0x89, 0x95, 0x9E, 0xB3, 0xD5, 0xEA, 0xF0, 0x142, 0x153, 0x164, 0x1A0, 0x1A6}, 0, 5},
    [N_LINES] = {"checklines", n_checklines, 304, 0xef8b0878, {0x53, 0x51, 0x52, 0x56, 0x57, 0x55, 0x89, 0xE5}, {0x16, 0x23, 0x28, 0x64, 0x69, 0x9D, 0xA2, 0xE1, 0xE6, 0x121}, 0, 5},
    [N_PARTS] = {"checkmovingparts", n_checkparts, 387, 0xb32eeb98, {0x53, 0x51, 0x52, 0x56, 0x57, 0x55, 0x83, 0xEC}, {0x10, 0x69, 0x83, 0xFE, 0x11B, 0x133, 0x147}, 0, 5},
    [N_FRAME1] = {"computeframe 1", n_frame1, 55, 0xbbd1811e, {0x3B, 0x5D, 0x2A, 0x74, 0x12, 0x8B, 0x55, 0x2A}, {0x1E, 0x29, 0x33}, 0, 0x37},
    [N_FRAME2] = {"computeframe 2", n_frame2, 826, 0xe3289655, {0xB8, 0x01, 0x00, 0x00, 0x00, 0xE9, 0xF9, 0xFD}, {0x6, 0xb, 0x197, 0x1b1, 0x221}, 0x0A, 0x33A},
    [N_STEP] = {"Frametime", 0, 20, 0x37c6404b, {0x8B, 0x7D, 0xD0, 0x4F, 0x89, 0x7D, 0xD0, 0x85}, {0x0D}, 0, 0},     // only looked up, see winpin_rate
    [N_SLICES] = {"Timeslices", 0, 39, 0x5b148726, {0x53, 0x51, 0x52, 0x56, 0x57, 0x55, 0x89, 0xE5}, {0x13, 0x1F}, 0, 0},
    {"collisionmap", n_pix, 254, 0x647b662c, {0x56, 0x57, 0x55, 0x83, 0xEC, 0x10, 0x89, 0xC5}, {0}, 0, 5},
    {"dq::dq", n_place, 46, 0x13893921, {0x89, 0xF2, 0x31, 0xC0, 0x31, 0xDB, 0xEB, 0x04}, {0}, 0, 0x2E},
    {"unpack", n_panelpicture, 245, 0x723a6d64, {0xC8, 0, 0, 0, 0x56, 0x57, 0x53, 0x55}, {0x21, 0x2D, 0x3D}, 0, 0},
    {"chp", n_chp, 29, 0xd0016e9d, {0x50, 0x9B, 0xD9, 0x3C, 0x24, 0x9B, 0xFF, 0x34}, {0}, 0, 0},
    {"stosd", n_stosd, 108, 0x8be90ee0, {0x09, 0xC9, 0x74, 0x67, 0xA8, 0x1F, 0x74, 0x08}, {0}, 0, 0},
    {"find", n_find, 62, 0x81222813, {0x53, 0x51, 0x56, 0x57, 0x89, 0xC1, 0x89, 0xD6}, {0}, 0, 0},
    [N_PANEL600] = {"DrawPanel600", n_drawpanel600, 149, 0xfc7cd6fe, CDECL_0, {0x21, 0x33, 0x48, 0x60, 0x75}, 0, 0},
    {"tintsprite", n_tintsprite, 81, 0x8fbd6426, CDECL_0, {0}, 0, 0},
    {"lightbank::update", n_lights, 0x290, 0xb7097c09, {0x53, 0x51, 0x52, 0x56, 0x57, 0x55, 0x89, 0xE5}, {0}, 0, 5},
    {"lightbank::update next", n_lights_next, 0x57, 0x13b3283f, {0x8B, 0x5D, 0x7A, 0x8B, 0x4D, 0x6E, 0x83, 0xC6}, {0x53}, 0x13, 0x4F},
    [N_THREADS] = {"thread::updateall", n_threads, 0xF9, 0x3ba64052, {0x31, 0xDB, 0xBD, 2, 0, 0, 0, 0x31}, {0x0B, 0x4E, 0x92}, 0x09, 0xF0},
    [N_THREADS_BACK] = {"thread::updateall back", n_threads_back, 0xF9, 0x3ba64052, {0x31, 0xDB, 0xBD, 2, 0, 0, 0, 0x31}, {0x0B, 0x4E, 0x92}, 0xD2, 0xF0},
    [N_SHADOWPICK] = {"shadow pick", n_shadowpick, 0x1C, 0x7d858cdc, {0x69, 0x55, 0xA0, 0xE8, 0, 0, 0, 0x8B}, {0x18}, 0, 0x13},
    [N_VOICEPICK] = {"voice pick", n_voicepick, 0x11, 0xe0185347, {0x8B, 0x44, 0x24, 0x08, 0x8B, 0x48, 0x04, 0x85}, {0}, 0, 0x11},
};
#define NATIVES (sizeof natives / sizeof natives[0])
_Static_assert(NATIVES <= sizeof native_word / sizeof native_word[0], "native_word needs more rows");
static import_t native_call[NATIVES];

static void natives_install(void)
{
    uint8_t *code = scratch;
    memset(native_call, 0, sizeof native_call);
    memset(native_word, 0, sizeof native_word);
    for (uint32_t at = 0; at < W.code_len; at += 4096)
    {
        uint32_t have = W.code_len - at < sizeof scratch ? W.code_len - at : sizeof scratch;
        if (!x86_copy_out(code, W.code + at, have)) return;
        for (uint32_t i = 0; i < 4096 && i < have; i++)
            for (unsigned n = 0; n < NATIVES; n++)
            {
                if (code[i] != natives[n].start[0] || native_call[n].name || i + natives[n].len > have || memcmp(code + i, natives[n].start, 8)) continue;
                uint32_t h = 2166136261u;
                for (uint32_t k = 0, s = 0; k < natives[n].len; k++)
                {
                    while (s < 12 && natives[n].skip[s] && k >= natives[n].skip[s] + 4u) s++;
                    bool skip = s < 12 && natives[n].skip[s] && k >= natives[n].skip[s];
                    h = (h ^ (skip ? 0 : code[i + k])) * 16777619u;
                }
                if (h != natives[n].hash) continue;
                uint32_t fn = W.code + at + i, from = fn + natives[n].at;
                if (natives[n].fn == n_drawpanel)
                {
                    W.panel_height = rd(code + i + 33, 4);
                    W.panel_table = rd(code + i + 51, 4);
                }
                for (int k = 0; k < 12 && natives[n].skip[k]; k++) native_word[n][k] = rd(code + i + natives[n].skip[k], 4);
                if (!natives[n].fn)
                {
                    native_call[n].name = natives[n].name;
                    continue;
                }
                if (!winpin_native && n != N_SHADOWPICK && n != N_VOICEPICK) continue;
                native_call[n] = (import_t){natives[n].name, natives[n].on ? HOOK : 0, natives[n].fn, fn + natives[n].on};
                uint8_t jump[5] = {0xE9};                           // jmp to the stand-in's call number
                uint32_t rel = hle_add(&native_call[n]) - (from + 5);
                memcpy(jump + 1, &rel, 4);
                x86_copy_in(from, jump, 5);
                W.natives++;
                if (winpin_trace) printf("[native %s at %x]\n", natives[n].name, (unsigned)from);
            }
    }
}

static bool load_exe(const char *exe, uint32_t *entry, uint32_t *end)
{
    uint8_t h[1024];
    FILE *f = open_file(exe);
    if (!f) { werror("%s not found", exe); return false; }
    size_t got = fread(h, 1, sizeof h, f);
    uint32_t pe = got == sizeof h ? rd(h + 0x3c, 4) : 0;
    if (!pe || pe > 600 || memcmp(h, "MZ", 2) || memcmp(h + pe, "PE\0\0", 4) || rd(h + pe + 4, 2) != 0x14c || rd(h + pe + 52, 4) != X86_BASE)
    {
        fclose(f);
        werror("%s is not a table program", exe);
        return false;
    }
    int n = rd(h + pe + 6, 2);
    *entry = X86_BASE + rd(h + pe + 40, 4);
    *end = X86_BASE + rd(h + pe + 80, 4);
    uint32_t imp = rd(h + pe + 128, 4);
    const uint8_t *s = h + pe + 24 + rd(h + pe + 20, 2);
    for (int i = 0; i < n && s + 40 <= h + sizeof h; i++, s += 40)
    {
        if (!rd(s + 20, 4) || !memcmp(s, ".reloc", 6) || !memcmp(s, ".rsrc", 5)) continue;
        uint32_t len = rd(s + 16, 4);
        uint32_t to = X86_BASE + rd(s + 12, 4), done = 0;
        if (!W.code) { W.code = to; W.code_len = len; }
        bool ok = x86_valid(to, len);
        for (uint32_t k; ok && done < len; done += k)
        {
            const uint8_t *p = file_block(f, rd(s + 20, 4) + done, &k);
            if (k > len - done) k = len - done;
            ok = k && x86_copy_in(to + done, p, k);
        }
        if (!ok) { close_real(f); werror("%s is damaged", exe); return false; }
    }
    close_real(f);
    for (uint32_t d = X86_BASE + imp; imp && x86_r32(d + 12); d += 20)
    {
        uint32_t look = x86_r32(d) ? x86_r32(d) : x86_r32(d + 16), at = x86_r32(d + 16);
        for (uint32_t k = 0, v; (v = x86_r32(X86_BASE + look + k)); k += 4)
        {
            const char *name = v >> 31 ? "?" : S(X86_BASE + v + 2);
            const import_t *i = win;
            while (i->name && strcmp(i->name, name)) i++;
            if (!i->name) { werror("Windows function %s is missing", name); return false; }
            x86_w32(X86_BASE + at + k, hle_add(i));
        }
    }
    natives_install();
    return !x86m.error;
}

static uint32_t resident, spare, pool;
static char swap_path[300];
void winpin_resident(uint32_t bytes, uint32_t spare_bytes, const char *swap_file)
{
    resident = bytes;
    spare = spare_bytes;
    snprintf(swap_path, sizeof swap_path, "%s", swap_file ? swap_file : "");
}

void winpin_pool(uint32_t bytes) { pool = bytes; }
void winpin_lend(bool away) { x86_mem_lend(away); }

bool winpin_open(const char *folder, const char *exe, uint32_t mem_size)
{
    free(W.shot);
    free(W.names);
    memset(&W, 0, sizeof W);
    memset(mem_kind, 0, sizeof mem_kind);
    // A table measures the refresh rate and moves the ball 56 / rate a picture (kernel.CPP startup). It takes the rate
    // it stored last time when the two are within 5 Hz, so a measurement that is off by one does not count.
    char rate[8];
    snprintf(rate, sizeof rate, "%d", WINPIN_FPS);
    winpin_setting("Refresh rate", rate);
    memset(target, 0, sizeof target);
    memset(&window, 0, sizeof window);
    drawing = 0;
    plain = 0;
    object(0, 0);
    snprintf(W.folder, sizeof W.folder, "%s", folder);
    bool got = x86_mem_init(mem_size, resident ? resident : mem_size, spare, swap_path[0] ? swap_path : 0);
    W.page_map = calloc(1, mem_size / PAGE);
    if (!got && x86m.no_swap) { werror("no room for the working file (%u MB) on the card", (unsigned)(mem_size >> 20)); return false; }
    if (!got || !W.page_map) { werror("not enough memory"); return false; }
    if (pool) x86_mem_pool(pool);
    uint32_t entry, end;
    if (!load_exe(exe, &entry, &end)) return false;
    W.heap_start = (end + PAGE - 1) & ~(PAGE - 1);
    if (W.heap_start - X86_BASE + STACK_SIZE * 2 > mem_size) { werror("not enough memory"); return false; }
    W.heap_pages = (mem_size - (W.heap_start - X86_BASE)) / PAGE;
    W.screen.width = 640;
    W.screen.height = 480;
    W.screen.palette = W.palette;
    W.vt_dd = vtable(vt_dd); W.vt_surf = vtable(vt_surf); W.vt_pal = vtable(vt_pal);
    W.vt_clip = vtable(vt_clip); W.vt_di = vtable(vt_di); W.vt_dev = vtable(vt_dev);
    W.cmdline = galloc(PAGE, M_OTHER);
    char line[300];
    snprintf(line, sizeof line, "C:\\PIN\\%s", exe);
    put_text(W.cmdline, sizeof line, line);
    W.envs = W.cmdline + 512;
    x86_t *c = &W.thread[0].cpu;
    x86_init(c);
    uint32_t st = galloc(STACK_SIZE, M_OTHER), teb = W.cmdline + 1024;
    c->r[ESP] = st + STACK_SIZE - 64;
    c->fs_base = teb;
    x86_w32(teb, 0xffffffffu);
    x86_w32(teb + 4, st + STACK_SIZE);
    x86_w32(teb + 8, st);
    x86_w32(teb + 24, teb);
    x86_push(c, X86_RETURN);
    c->eip = entry;
    W.thread[0].used = true;
    return !W.error[0];
}

void winpin_close(void)
{
    for (int i = 0; i < REALS; i++) if (W.real[i].f) { close_real(W.real[i].f); W.real[i].f = 0; W.real[i].users = 0; }
    free(W.names);
    W.names = 0;
    uint32_t r = x86m.page_reads, w = x86m.page_writes;
    x86_mem_free();
    x86m.page_reads = r; x86m.page_writes = w;      // still wanted by winpin_stats
    free(W.page_map);
    free(W.shot);
    W.page_map = 0;
    W.shot = 0;
    W.shot_size = 0;
}

const char *winpin_error(void)
{
    if (x86m.error && !W.error[0])
        snprintf(W.error, sizeof W.error, "%s: %08x (program at %08x)", x86m.error, (unsigned)x86m.error_at, (unsigned)W.thread[W.cur].cpu.eip);
    return W.error[0] ? W.error : 0;
}

int winpin_step(uint64_t budget)
{
    if (W.ended || x86m.error) return -1;
    if (!W.midframe)
    {
        if (W.rate)                                      // the table sets these itself while it loads
        {
            x86_w32(native_word[N_STEP][0], bits(56.0f / W.rate));
            x86_w32(native_word[N_SLICES][0], 6 * WINPIN_FPS / W.rate);
        }
        for (int t = 1; t < THREADS; t++)
            if (W.thread[t].used)
            {
                W.thread[t].sleeping = false;
                switch_to(t);
                x86m.stop = false;
                x86_run(CPU, 5000000);
                if (CPU->eip == X86_RETURN) W.thread[t].used = false;
                if (x86m.error || W.ended) return -1;
            }
        switch_to(0);
        W.vblank = false;
    }
    x86m.stop = false;
    x86_run(CPU, budget);
    W.midframe = !W.vblank && !W.ended && !x86m.error && CPU->eip != X86_RETURN;
    if (W.midframe) return 0;
    double rate = W.rate ? W.rate : WINPIN_FPS;
    W.ms = (floor(W.ms * rate / 1000.0 + 1e-6) + 1) * 1000.0 / rate;      // to the next refresh, whatever time the frame took itself
    if (W.primary)
    {
        W.screen.pitch = x86_r32(W.primary + 12);
        W.bits = x86_r32(W.primary + 16);
        uint32_t n = W.screen.pitch * W.screen.height;
        if (keep_picture && n != W.shot_size) { free(W.shot); W.shot = malloc(n); W.shot_size = n; }
        finish_picture();
        if (keep_picture && W.shot && x86_copy_out(W.shot, W.bits, n)) W.screen.pixels = W.shot;
    }
    if (CPU->eip == X86_RETURN) W.ended = true;
    return x86m.error || W.ended ? -1 : 1;
}

bool winpin_frame(void)
{
    int r = winpin_step(4000000000ull);         // loading a big table takes over a billion instructions
    W.midframe = false;                         // as before: a pass that long counts as a frame
    return r >= 0;
}

bool winpin_rate(int fps)
{
    if (!native_word[N_STEP][0] || !native_word[N_SLICES][0]) return false;
    W.rate = fps;
    return true;
}

const char *winpin_big_pictures(const char *exe)
{
    return !strcasecmp(exe, "EVAL.EXE") ? "MV_G800.BNK" : !strcasecmp(exe, "WORLDWAR.EXE") ? "WW_G800.BNK" : 0;
}

void winpin_keep_picture(bool keep) { keep_picture = keep; }

bool winpin_screen_row(int y, uint8_t *to)
{
    if (!W.bits || y < 0 || y >= W.screen.height) return false;
    return x86_copy_out(to, W.bits + (uint32_t)y * W.screen.pitch, W.screen.width);
}

const winpin_screen_t *winpin_screen(void) { return &W.screen; }

winpin_stats_t winpin_stats(void)
{
    winpin_stats_t s = {W.used, W.peak, 0, W.file_bytes, mem_kind[M_HEAP], mem_kind[M_SOUND], mem_kind[M_SURFACE], mem_kind[M_OTHER], x86m.page_reads, x86m.page_writes, W.block_reads, x86m.frames * PAGE, x86m.packs, x86m.unpacks, x86m.packed_bytes, x86m.swap_direct};
    for (int i = 0; i < THREADS; i++) s.instructions += W.thread[i].cpu.count;
    return s;
}
