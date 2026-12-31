// PC harness: runs a table, presses keys from a script, saves pictures and sound.
// harness FOLDER EXE FRAMES [-m MB] [-t] [-2] [-d] [-o OUTDIR] [-e EVERY] [-k frame:scancode:frames]... [-s name=value]... [-w out.wav]
#include "winpin.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// The kit's picture, worked out the plain way from the whole screen: 2x2 dots become one, or in 800x600 5x5 become 2x2
static void half_picture(const winpin_screen_t *s, uint16_t *to)
{
    static const int part[2][3] = {{3, 3, 2}, {2, 3, 3}};
    for (int y = 0; y < 240; y++)
        for (int x = 0; x < 320; x++)
        {
            int c[3] = {0};
            for (int j = 0; j < (s->width == 800 ? 3 : 2); j++)
            {
                int line[3] = {0};
                for (int i = 0; i < (s->width == 800 ? 3 : 2); i++)
                {
                    int sx = s->width == 800 ? x / 2 * 5 + x % 2 * 2 + i : x * 2 + i, sy = s->width == 800 ? y / 2 * 5 + y % 2 * 2 + j : y * 2 + j;
                    uint32_t v = s->palette[s->pixels[sy * s->pitch + sx]];
                    for (int k = 0; k < 3; k++) line[k] += s->width == 800 ? (v >> (16 - 8 * k) & 255) / 2 * part[x % 2][i] : v >> (16 - 8 * k) & 255;
                }
                for (int k = 0; k < 3; k++) c[k] += s->width == 800 ? line[k] / 8 * part[y % 2][j] : line[k];
            }
            uint16_t v = c[0] >> 5 << 11 | c[1] >> 4 << 5 | c[2] >> 5;
            *to++ = v >> 8 | v << 8;
        }
}

int main(int argc, char **argv)
{
    uint64_t hash = 14695981039346656037ull;
    uint32_t last_reads = 0, worst_reads = 0, play_reads = 0, play_writes = 0;
    int frames_reading = 0, frames_stalled = 0, play_from = 1100;
    if (argc < 4) return fprintf(stderr, "usage: harness FOLDER EXE FRAMES [options]\n"), 2;
    int frames = atoi(argv[3]), every = 0, keys = 0, mb = 16, from = 0, fps = WINPIN_FPS;
    const char *out = ".", *wav = 0, *saved = 0;
    bool half = false, direct = false;
    uint32_t kept = 0, extra = 0;
    int lend = 0;                   // -l: give the spare memory away and take it back every so many frames
    static uint16_t small[2][320 * 240];
    uint64_t small_hash = 14695981039346656037ull;
    uint64_t budget = 0;            // -b: run each frame in pieces of this many instructions, as the kit does
    long pieces = 0, row_errors = 0;
    struct { int at, code, len; } key[256];
    for (int i = 4; i < argc; i++)
    {
        if (!strcmp(argv[i], "-t")) winpin_trace = true;
        else if (!strcmp(argv[i], "-n")) winpin_native = false;
        else if (!strcmp(argv[i], "-f")) fps = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-2")) half = true;
        else if (!strcmp(argv[i], "-q")) winpin_solid_panel(true);
        else if (!strcmp(argv[i], "-d")) direct = true;   // half-size pictures drawn the kit's way: same hash of them, no whole ones
        else if (i + 1 >= argc) break;
        else if (!strcmp(argv[i], "-m")) mb = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-S")) { saved = argv[++i]; winpin_settings_load(saved); }
        else if (!strcmp(argv[i], "-b")) budget = strtoull(argv[++i], 0, 0);
        else if (!strcmp(argv[i], "-r")) { kept = atof(argv[++i]) * 1048576; winpin_resident(kept, extra, 0); }
        else if (!strcmp(argv[i], "-x")) { extra = atof(argv[++i]) * 1048576; winpin_resident(kept, extra, 0); }
        else if (!strcmp(argv[i], "-p")) winpin_pool(atof(argv[++i]) * 1048576);
        else if (!strcmp(argv[i], "-l")) lend = atoi(argv[++i]);
        else if (!strcmp(argv[i], "-o")) out = argv[++i];
        else if (!strcmp(argv[i], "-e")) sscanf(argv[++i], "%d:%d", &every, &from);
        else if (!strcmp(argv[i], "-w")) wav = argv[++i];
        else if (!strcmp(argv[i], "-k")) { if (keys < 256 && sscanf(argv[++i], "%d:%i:%d", &key[keys].at, &key[keys].code, &key[keys].len) == 3) keys++; }
        else if (!strcmp(argv[i], "-s")) { char *v = strchr(argv[++i], '='); if (v) { *v = 0; winpin_setting(argv[i], v + 1); } }
    }
    if (!winpin_open(argv[1], argv[2], mb << 20)) return fprintf(stderr, "%s\n", winpin_error()), 1;
    if (fps != WINPIN_FPS && !winpin_rate(fps)) return fprintf(stderr, "this table keeps its own rate\n"), 1;
    if (direct) winpin_keep_picture(false);
    FILE *w = wav ? fopen(wav, "wb") : 0;
    if (w) { static const uint8_t h[44]; fwrite(h, 1, 44, w); }
    uint32_t bytes = 0;
    uint64_t last = 0, most = 0, play_sum = 0, play_most = 0;
    int play_frames = 0;
    int f;
    for (f = 0; f < frames; f++)
    {
        for (int k = 0; k < keys; k++)
        {
            if (f == key[k].at * fps / WINPIN_FPS) winpin_key(key[k].code, true);
            if (f == (key[k].at + key[k].len) * fps / WINPIN_FPS) winpin_key(key[k].code, false);
        }
        if (lend && f % lend == lend - 1) { winpin_lend(true); if (f / lend & 1) winpin_lend(false); }
        else if (lend && f % lend == lend / 2) winpin_lend(false);
        if (direct) winpin_target(small[f & 1]);
        bool ok;
        if (budget)
        {
            int r;
            while ((r = winpin_step(budget)) == 0) pieces++;
            ok = r > 0;
        }
        else ok = winpin_frame();
        int16_t pcm[WINPIN_RATE / fps * 2];
        winpin_audio(pcm, WINPIN_RATE / fps);
        if (w) bytes += fwrite(pcm, 1, sizeof pcm, w);
        const winpin_screen_t *s = winpin_screen();
        bool small_picture = direct;              // the kit's own picture
        if ((s->pixels || direct) && every && f >= from && f % every == 0)
        {
            char p[600];
            snprintf(p, sizeof p, "%s/f%05d.ppm", out, f);
            FILE *o = fopen(p, "wb");
            // -2: each output pixel is the average of a 2x2 block, as the kit would show 640x480 on its 320x240 screen
            int z = half ? 2 : 1;
            if (small_picture)
            {
                fprintf(o, "P6 320 240 255\n");
                for (int i = 0; i < 320 * 240; i++) { uint16_t v = small[f & 1][i]; v = v >> 8 | v << 8; fputc(v >> 11 << 3, o); fputc((v >> 5 & 63) << 2, o); fputc((v & 31) << 3, o); }
                fclose(o);
            }
            else {
            fprintf(o, "P6 %d %d 255\n", s->width / z, s->height / z);
            for (int y = 0; y + z <= s->height; y += z)
                for (int x = 0; x + z <= s->width; x += z)
                {
                    int r = 0, g = 0, b = 0;
                    for (int j = 0; j < z; j++)
                        for (int i = 0; i < z; i++)
                        {
                            uint32_t c = s->palette[s->pixels[(y + j) * s->pitch + x + i]];
                            r += c >> 16; g += c >> 8 & 255; b += c & 255;
                        }
                    fputc(r / (z * z), o); fputc(g / (z * z), o); fputc(b / (z * z), o);
                }
            fclose(o);
            }
        }
        if (winpin_screen()->pitch && (winpin_screen()->width == 640 || winpin_screen()->width == 800))
        {
            if (!direct) half_picture(winpin_screen(), small[f & 1]);
            // From 600 on: with -d the one picture on which loading ends comes out in its old colours
            uint64_t one = 14695981039346656037ull;
            for (int i = 0; i < 320 * 240 / 4; i++) one = (one ^ ((uint64_t *)small[f & 1])[i]) * 1099511628211ull;
            if (f >= 600) small_hash = (small_hash ^ one) * 1099511628211ull;
            if (getenv("WINPIN_HASHES")) fprintf(stderr, "picture %d %016llx\n", f, (unsigned long long)one);
        }
        winpin_stats_t st = winpin_stats();
        const winpin_screen_t *sc = winpin_screen();
        if (sc->pixels)
        {
            for (int i = 0; i < sc->pitch * sc->height; i++) hash = (hash ^ sc->pixels[i]) * 1099511628211ull;
            for (int i = 0; i < 256; i++) hash = (hash ^ sc->palette[i]) * 1099511628211ull;
            if (budget)             // the row reader must give the same picture
                for (int y = 0; y < sc->height; y++)
                {
                    uint8_t row[2048];
                    if (!winpin_screen_row(y, row) || memcmp(row, sc->pixels + y * sc->pitch, sc->width)) row_errors++;
                }
        }
        if (f > play_from)
        {
            uint32_t r = st.page_reads - last_reads;
            if (r > worst_reads) worst_reads = r;
            if (r) frames_reading++;
            if (r > 4) frames_stalled++;
        }
        else play_reads = st.page_reads, play_writes = st.page_writes;
        last_reads = st.page_reads;
        if (f > 600 && st.instructions - last > most) most = st.instructions - last;
        if (f > 1100) { play_sum += st.instructions - last; play_frames++; if (st.instructions - last > play_most) play_most = st.instructions - last; }
        if (getenv("WINPIN_COUNTS")) fprintf(stderr, "%d %llu %u\n", f, (unsigned long long)(st.instructions - last), st.heap_used);
        last = st.instructions;
        if (!ok) break;
    }
    if (w)
    {
        uint8_t h[44] = "RIFF....WAVEfmt \20\0\0\0\1\0\2\0";
        uint32_t v = bytes + 36; memcpy(h + 4, &v, 4);
        v = WINPIN_RATE; memcpy(h + 24, &v, 4);
        v = WINPIN_RATE * 4; memcpy(h + 28, &v, 4);
        h[32] = 4; h[34] = 16; memcpy(h + 36, "data", 4); memcpy(h + 40, &bytes, 4);
        fseek(w, 0, SEEK_SET); fwrite(h, 1, 44, w); fclose(w);
    }
    winpin_stats_t st = winpin_stats();
    if (saved && winpin_settings_serial()) printf("settings written by the table: %u, saved to %s: %s\n", (unsigned)winpin_settings_serial(), saved, winpin_settings_save(saved) ? "yes" : "no");
    if (play_frames) printf("in play (after frame 1100): %llu instructions a frame on average, %llu at most\n", (unsigned long long)(play_sum / play_frames), (unsigned long long)play_most);
    printf("frames %d, instructions %llu, most in one frame after 600: %llu, heap %u peak %u, read %u\n", f, (unsigned long long)st.instructions,
           (unsigned long long)most, st.heap_used, st.heap_peak, st.file_bytes);
    if (!direct) printf("pictures hash %016llx\n", (unsigned long long)hash);
    printf("half-size pictures hash %016llx\n", (unsigned long long)small_hash);
    if (budget) printf("in pieces of %llu instructions: %ld unfinished pieces, %ld rows that differ from the picture\n", (unsigned long long)budget, pieces, row_errors);
    printf("swap: %u pages read and %u written while loading; in play (after frame %d) %u read, %u written, %d frames with a read, %d with more than 4, worst frame %u\n",
           play_reads, play_writes, play_from, st.page_reads - play_reads, st.page_writes - play_writes, frames_reading, frames_stalled, worst_reads);
    printf("own files: %u bytes asked for, %u blocks of 4 KB read\n", st.file_bytes, st.block_reads);
    if (st.packs) printf("pool: %u pages tried, %u bytes on average, %u came back\n", st.packs, st.packed_bytes / st.packs, st.unpacks);
    printf("memory: program heap %u, sounds %u, surfaces %u, other %u\n", st.program_heap, st.sounds, st.surfaces, st.other);
    if (winpin_error()) printf("ERROR %s\n", winpin_error());
    winpin_close();
    return winpin_error() != 0;
}
