// Puts one file after the other through the Markdown app's own code, as a player could: read, lay out in three sizes, draw
// everywhere, tick every box, edit with random buttons, save. The build has address and undefined behaviour checks, and
// memory is limited to what the kit has. For each file: what comes back from the card must be what is in memory.
//   hostile <file> ...      run from a folder with card/notes and card/retro-go/app-data
#include "../../../../extras/markdown/main/doc.c"
#undef LEFT
#undef RIGHT
#include "../../../../extras/markdown/main/edit.h"
#include "../../../../extras/markdown/main/typing.h"

#include <assert.h>
#include <time.h>

int64_t test_clock, test_script;            // plat for these tests is at the bottom
static uint32_t seed;
static size_t used, most;

static uint32_t chance(uint32_t below)
{
    seed = seed * 1664525 + 1013904223;
    return (seed >> 8) % below;
}

// ---- Memory as on the kit: 8 MB, less the system's and the two pictures' share ----
#define MEMORY (7 * 1024 * 1024)
void *__real_malloc(size_t size);
void *__real_realloc(void *old, size_t size);
void *__real_calloc(size_t count, size_t size);
void __real_free(void *old);
size_t malloc_usable_size(void *data);

static bool fits(size_t size)
{
    return size < MEMORY && used + size <= MEMORY;
}

static void *count(void *data)
{
    used += data ? malloc_usable_size(data) : 0;
    most = used > most ? used : most;
    return data;
}

void *__wrap_malloc(size_t size) { return fits(size) ? count(__real_malloc(size)) : NULL; }
void *__wrap_calloc(size_t n, size_t size) { return fits(n * size) ? count(__real_calloc(n, size)) : NULL; }
void __wrap_free(void *old) { used -= old ? malloc_usable_size(old) : 0; __real_free(old); }
void *__wrap_realloc(void *old, size_t size)
{
    const size_t before = old ? malloc_usable_size(old) : 0;
    if (!fits(size)) // old and new are there at the same time while it is copied
        return NULL;
    void *new = __real_realloc(old, size);
    if (new)
        used -= before, count(new);
    return new;
}

// ---- One file ----

static void check_doc(const doc_t *doc)
{
    const doc_colors_t color = {1, 2, 3, 4, 5};
    int y = 0;
    for (int i = 0; i < doc->count; i++)
    {
        assert(doc->blocks[i].start <= doc->blocks[i].end && doc->blocks[i].end <= doc->length);
        assert(doc->blocks[i].y >= y && doc->blocks[i].height >= 0);
        y = doc->blocks[i].y + doc->blocks[i].height;
    }
    for (int i = 0; i < doc->line_count; i++)
        assert(doc->lines[i].start <= doc->lines[i].end && doc->lines[i].end <= doc->length);
    doc_draw(doc, 0, 220, 0, &color);
    doc_draw(doc, doc->height - 220, 220, doc->count - 1, &color);
    for (int i = 0; i < 20; i++)
        doc_draw(doc, chance(doc->height + 1), 220, -1, &color);
    char title[40];
    for (int i = 0; i < doc->count && i < 2000; i++)
        doc_heading(doc, i, title, sizeof(title));
}

static char *whole(const char *path, size_t *size)
{
    FILE *fp = fopen(path, "rb");
    assert(fp);
    fseek(fp, 0, SEEK_END);
    *size = ftell(fp);
    rewind(fp);
    char *data = __real_malloc(*size + 1);
    assert(fread(data, 1, *size, fp) == *size);
    fclose(fp);
    return data;
}

int main(int argc, char **argv)
{
    ui_init();
    for (int i = 1; i < argc; i++)
    {
        note_t note;
        doc_t doc;
        size_t size, size2;
        const char *name = strrchr(argv[i], '/') + 1;
        char path[PATH_SIZE], cmd[700];
        seed = i;
        snprintf(path, sizeof(path), NOTES "/%s", name);
        snprintf(cmd, sizeof(cmd), "cp '%s' '%s'", argv[i], path);
        assert(system(cmd) == 0);
        most = used;
        const size_t base = used;
        struct timespec from, to;
        const char *error = note_open(&note, path);
        if (error)
        {
            printf("%-20s refused: %s\n", name, error);
            assert(used == base);
            remove(path);
            continue;
        }
        // Saved without a change, the file must be the same to the byte
        assert(note_save(&note, NOTES));
        char *before = whole(argv[i], &size), *now = whole(path, &size2);
        assert(size == size2 && memcmp(before, now, size) == 0);
        __real_free(before);
        __real_free(now);

        clock_gettime(CLOCK_MONOTONIC, &from);
        const bool read = doc_read(&doc, note.text, note.length);
        const bool cut = doc.cut;
        if (read)
            doc_layout(&doc, 1);
        clock_gettime(CLOCK_MONOTONIC, &to);
        const double ms = (to.tv_sec - from.tv_sec) * 1e3 + (to.tv_nsec - from.tv_nsec) / 1e6;
        int boxes = 0;
        if (read)
        {
            check_doc(&doc);
            for (int b = 0; b < doc.count; b++)
                if (doc.blocks[b].marker >= MARKER_BOX)
                {
                    boxes++;
                    assert(doc.blocks[b].number > 0 && doc.blocks[b].number + 1 < note.length);
                    assert(note.text[doc.blocks[b].number - 1] == '[' && note.text[doc.blocks[b].number + 1] == ']');
                }
            doc_layout(&doc, 0);
            check_doc(&doc);
            doc_layout(&doc, 2);
            check_doc(&doc);
        }
        if (ms > 300 || cut || !read || strncmp(name, "random", 6) != 0)
            printf("%-20s %7zu bytes %6d blocks %6d lines %5d boxes %7.1f ms %5zu KB most%s%s\n", name, size, doc.count, doc.line_count, boxes, ms, most / 1024,
                   cut ? ", cut" : "", read ? "" : ", NOT SHOWN");
        fflush(stdout);
        doc_free(&doc);

        // Random buttons for a while, more for the short ones
        size_t at = chance(note.length + 1);
        test_script = note.length > 100000 ? 40 : 400;
        const bool kept = edit_note(&note, &at, NOTES);
        assert(!note.text[note.length] && strlen(note.text) == note.length && at <= note.length);
        if (kept)
        {
            char *memory = __real_malloc(note.length + 1);
            const size_t length = note.length;
            memcpy(memory, note.text, length);
            strcpy(path, note.path);
            note_close(&note);
            error = note_open(&note, path);
            assert(!error && note.length == length && memcmp(note.text, memory, length) == 0);
            __real_free(memory);
        }
        else
            strcpy(path, note.path);
        note_close(&note);
        assert(used == base); // nothing leaked
        remove(path);
    }
    puts("all files done");
    return 0;
}

// ---- The kit: random buttons, then MENU, "Save and read" ----

int64_t plat_ms(void) { return test_clock; }
time_t plat_time(void) { return 1798650000 + test_clock / 1000; }
void plat_set_time(time_t now) {}
void plat_delay(int ms) { test_clock += ms; }
void plat_show(const uint16_t *screen) {}
void plat_light(int percent) {}
void plat_sound(const int16_t *samples, size_t frames, int volume) {}
bool plat_card_space(uint64_t *total, uint64_t *free) { return false; }
void *plat_alloc(size_t size) { return calloc(1, size); }
void plat_restart(void) { exit(1); }
void kit_main(void) {}

uint32_t plat_buttons(void)
{
    static uint32_t held;
    static int64_t until;
    static int step;
    if (test_clock < until)
        return held;
    held = held ? 0 : 1; // now pressed, now not
    until = test_clock + (held ? 40 : 40);
    if (!held)
        return 0;
    if (test_script > 0)
    {
        static const uint32_t undo[] = {KIT_MENU, KIT_DOWN, KIT_A};
        static int undoing;
        test_script--;
        step = 0;
        if (undoing || chance(25) == 0)
        {
            held = undo[undoing];
            undoing = (undoing + 1) % 3;
            return held;
        }
        const uint32_t some = 1u << chance(10);
        if (chance(300) == 0)
            until += 4000;
        held = some == KIT_MENU ? KIT_A : some == KIT_OPTION ? KIT_OPTION | 1u << chance(8) : some;
    }
    else // out of whatever is open: B closes menus and types at worst a letter; then MENU, A
    {
        static const uint32_t end[] = {KIT_B, KIT_B, KIT_B, KIT_MENU, KIT_A};
        held = end[step++ % 5];
    }
    return held;
}
