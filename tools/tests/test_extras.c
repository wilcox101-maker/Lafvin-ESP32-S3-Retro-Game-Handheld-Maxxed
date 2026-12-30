// Host test for launcher/main/extras.c (extra apps: store list, checks, copy to the slot) against a fake flash slot.
//   cc -g -fsanitize=address,undefined -DEXTRAS_HOST_TEST -Ilauncher/main -Icomponents/retro-go/libs/cJSON \
//      tools/tests/test_extras.c launcher/main/extras.c components/retro-go/libs/cJSON/cJSON.c -lm -o /tmp/test_extras
//   /tmp/test_extras [a real app built with extras/kit, and its id]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "extras.h"

#define SLOT_SIZE (1920 * 1024)
static uint8_t flash[SLOT_SIZE];
static int writes, erases, fail_after = -1; // fail_after: the power goes after this many writes

bool slot_read(uint32_t offset, void *buffer, size_t size)
{
    if (offset + size > SLOT_SIZE)
        return false;
    memcpy(buffer, flash + offset, size);
    return true;
}
bool slot_erase(uint32_t offset, size_t size)
{
    if (offset + size > SLOT_SIZE || offset % 4096 || size % 4096 || fail_after == 0)
        return false;
    memset(flash + offset, 0xFF, size);
    erases++;
    return true;
}
bool slot_write(uint32_t offset, const void *buffer, size_t size)
{
    if (offset + size > SLOT_SIZE || fail_after == 0)
        return false;
    if (fail_after > 0)
        fail_after--;
    for (size_t i = 0; i < size; i++) // flash can only clear bits
        flash[offset + i] &= ((const uint8_t *)buffer)[i];
    writes++;
    return true;
}

static int failures;
#define CHECK(cond, what) do { if (cond) printf("ok    %s\n", what); else { printf("FAIL  %s (line %d)\n", what, __LINE__); failures++; } } while (0)
#define SAYS(call, text) CHECK_TEXT(call, text, __LINE__)
static void CHECK_TEXT(const char *got, const char *want, int line)
{
    const bool good = want ? got && strstr(got, want) : !got;
    printf("%s  %s\n", good ? "ok  " : "FAIL", want ? want : "accepted");
    if (!good)
        printf("      line %d: got \"%s\"\n", line, got ? got : "(none)"), failures++;
}

static void hex(const uint8_t *data, size_t size, char *out)
{
    extras_sha256_t s;
    uint8_t digest[32];
    extras_sha256_init(&s);
    for (size_t i = 0; i < size;) // in uneven pieces
    {
        size_t piece = 1 + (i * 7) % 131;
        if (piece > size - i)
            piece = size - i;
        extras_sha256_add(&s, data + i, piece);
        i += piece;
    }
    extras_sha256_end(&s, digest);
    for (int i = 0; i < 32; i++)
        sprintf(out + i * 2, "%02x", digest[i]);
}

#define PATH "/tmp/test_extras.bin"
#define MAX_SIZE (SLOT_SIZE + 65536)
static uint8_t image[MAX_SIZE];

static void make_app(extra_t *app, long size, int seed)
{
    extras_sha256_t s;
    for (long i = 0; i < size; i++)
        image[i] = (i * 31 + (i >> 8) * 17 + seed) >> 3;
    memset(image, 0, 400);
    image[0] = 0xE9, image[1] = 5, image[12] = 9, image[23] = 1;
    memcpy(image + 32, "\x32\x54\xCD\xAB", 4);
    snprintf((char *)image + 48, 32, "%d", seed);
    memcpy(image + 288, "LAFVINAP\1\0\0\0" EXTRAS_KIT, 12 + strlen(EXTRAS_KIT));
    strcpy((char *)image + 324, app->id);
    extras_sha256_init(&s);
    extras_sha256_add(&s, image, size - 32);
    extras_sha256_end(&s, image + size - 32);
    app->size = size;
    hex(image, size, app->sha256);
}

static void save(long size)
{
    FILE *fp = fopen(PATH, "wb");
    fwrite(image, 1, size, fp);
    fclose(fp);
}

static void resave(extra_t *app) // a changed file with a list entry that agrees with it
{
    hex(image, app->size, app->sha256);
    save(app->size);
}

#define GOOD "\"id\":\"test\",\"name\":\"Test\",\"version\":\"1.0\",\"licence\":\"MIT\",\"source\":\"https://a/b\"," \
             "\"download\":\"https://a/b.bin\",\"size\":100000," \
             "\"sha256\":\"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\""
#define LIST(entries) "{\"format\":1,\"kit\":\"lafvin-retro-game\",\"apps\":[" entries "]}"

static int parse(const char *json, extra_t *out)
{
    const char *error;
    return extras_parse_list(json, out, 4, SLOT_SIZE, &error);
}

int main(int argc, char **argv)
{
    static extra_t list[4];
    const char *error;
    char text[65];

    // Each one is older than the next
    static const char *const versions[] = {"0.9", "1", "1.0-beta", "1.0", "1.1", "1.2-alpha", "1.2-beta", "1.2-beta2", "1.2-beta10", "1.2", "1.2.1", "1.9", "1.10", "2.0", "10.0"};
    bool in_order = true;
    for (int i = 0; i < 15; i++)
        for (int j = 0; j < 15; j++)
        {
            const int got = extras_version_compare(versions[i], versions[j]);
            if ((got > 0) - (got < 0) != (i > j) - (i < j))
                printf("%s against %s: %d\n", versions[i], versions[j], got), in_order = false;
        }
    CHECK(in_order, "versions are compared as numbers");
    CHECK(extras_version_compare("1.02", "1.2") == 0 && extras_version_compare("", "") == 0 && extras_version_compare("", "1") < 0, "equal and empty versions");

    hex((const uint8_t *)"", 0, text);
    CHECK(!strcmp(text, "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"), "SHA-256 of nothing");
    hex((const uint8_t *)"abc", 3, text);
    CHECK(!strcmp(text, "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"), "SHA-256 of abc");
    hex((const uint8_t *)"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq", 56, text);
    CHECK(!strcmp(text, "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1"), "SHA-256 of 56 letters");

    CHECK(parse(LIST("{" GOOD "}"), list) == 1 && list[0].size == 100000 && !list[0].folder[0], "a good entry");
    CHECK(parse(LIST(""), list) == 0, "an empty list");
    CHECK(parse(LIST("{" GOOD "},{" GOOD "}"), list) == 1, "the same id twice counts once");
    CHECK(parse(LIST("{" GOOD ",\"folder\":\"snes\",\"extensions\":\"smc sfc\"}"), list) == 1 && !strcmp(list[0].folder, "snes"), "an app with games");
    CHECK(parse(LIST("{" GOOD ",\"folder\":\"snes\"}"), list) == 0, "a folder without extensions");
    CHECK(parse(LIST("{" GOOD ",\"folder\":\"../x\",\"extensions\":\"a\"}"), list) == 0, "a folder outside roms");
    CHECK(parse(LIST("{\"id\":\"../x\"}, 7, null, [], {}"), list) == 0, "entries that make no sense");
    CHECK(parse(LIST("{\"id\":\"list\",\"name\":\"x\",\"version\":\"1\",\"licence\":\"MIT\",\"source\":\"https://a/b\",\"download\":\"https://a/c\",\"sha256\":\"0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef\",\"size\":8192}"), list) == 0, "the list's own name as an id");
    CHECK(parse(LIST("{" GOOD ",\"download\":\"https://c/d.bin\"}"), list) == 0, "one field twice");
    CHECK(parse(LIST("{" GOOD ",\"Download\":\"https://c/d.bin\"}"), list) == 0, "one field twice, in capitals");
    CHECK(parse("{\"format\":1,\"kit\":\"lafvin-retro-game\",\"apps\":[],\"apps\":[{" GOOD "}]}", list) == -1, "two lists in one");
    CHECK(parse(LIST("{" GOOD ",\"about\":\"a\\u202Eb\"}"), list) == 0, "text from right to left");
    CHECK(parse(LIST("{" GOOD ",\"about\":\"a\\u007Fb\"}"), list) == 0, "a delete character");
    CHECK(parse(LIST("{" GOOD ",\"about\":\"Spa\u00df \u2013 \u201cgut\u201d\"}"), list) == 1, "letters and quotes of other languages");
    static char deep[4001];
    memset(deep, '[', 4000);
    CHECK(parse(deep, list) == -1, "4000 levels deep");
    strcpy(deep, "\"\\\""), memset(deep + 4, '{', 3996);
    CHECK(parse(deep, list) == -1, "a text that never ends");
    CHECK(parse(LIST("{" GOOD ",\"about\":\"[[[[[[[[[[ \\\" {{{{{{{{{{\"}"), list) == 1, "brackets in a text are no levels");
    char *made = NULL;
    parse(LIST("{" GOOD ",\"about\":\"Say \\\"hi\\\"\"}"), list);
    made = extras_make_list(&list[0]);
    CHECK(parse(made, list + 1) == 1 && !memcmp(list, list + 1, sizeof(extra_t)), "written and read back");
    free(made);

    static const char *const bad[][2] = { // replaced in a good entry
        {"\"test\"", "\"a/b\""}, {"\"test\"", "\"seventeen-letters\""}, {"\"MIT\"", "\"\""}, {"https://a/b\"", "http://a/b\""},
        {"https://a/b.bin", "http://a/b.bin"}, {"100000", "2000000"}, {"100000", "-1"}, {"100000", "\"9\""}, {"0123", "0g23"},
        {"0123", ""}, {"\"Test\"", "\"T\\nst\""}, {"\"1.0\"", "1.0"},
    };
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        char json[1000];
        const char *good = LIST("{" GOOD "}"), *at = strstr(good, bad[i][0]);
        snprintf(json, sizeof(json), "%.*s%s%s", (int)(at - good), good, bad[i][1], at + strlen(bad[i][0]));
        snprintf(text, sizeof(text), "refused: %.20s -> %.20s", bad[i][0], bad[i][1]);
        CHECK(parse(json, list) == 0, text);
    }
    extras_parse_list("{", list, 4, SLOT_SIZE, &error);
    SAYS(error, "can't be read");
    extras_parse_list("<html>404</html>", list, 4, SLOT_SIZE, &error);
    SAYS(error, "can't be read");
    extras_parse_list("{\"format\":2,\"kit\":\"lafvin-retro-game\",\"apps\":[]}", list, 4, SLOT_SIZE, &error);
    SAYS(error, "newer firmware");
    extras_parse_list("{\"format\":1,\"kit\":\"other\",\"apps\":[]}", list, 4, SLOT_SIZE, &error);
    SAYS(error, "different kit");
    extras_parse_list("{\"format\":1,\"apps\":[]}", list, 4, SLOT_SIZE, &error);
    SAYS(error, "different kit");

    static const long sizes[] = {4096, 4097, 65536, 65537, 700001, SLOT_SIZE};
    for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
    {
        extra_t app = {.id = "test"};
        printf("-- %ld bytes\n", sizes[i]);
        make_app(&app, sizes[i], i);
        save(app.size);
        SAYS(extras_check_file(PATH, &app, SLOT_SIZE, NULL), NULL);
        SAYS(extras_fill_slot(PATH, NULL), NULL);
        CHECK(!memcmp(flash, image, app.size), "the slot holds the file");
        writes = erases = 0;
        SAYS(extras_fill_slot(PATH, NULL), NULL);
        CHECK(writes == 0 && erases == 0, "the second start writes nothing");
    }

    extra_t app = {.id = "test"};
    make_app(&app, 300000, 9);
    save(app.size - 1);
    SAYS(extras_check_file(PATH, &app, SLOT_SIZE, NULL), "wrong size");
    save(app.size);
    app.sha256[5] ^= 1;
    SAYS(extras_check_file(PATH, &app, SLOT_SIZE, NULL), "damaged");
    app.sha256[5] ^= 1;
    image[200000] ^= 1;
    save(app.size);
    SAYS(extras_check_file(PATH, &app, SLOT_SIZE, NULL), "damaged");
    resave(&app); // the list agrees, but the chip's own checksum does not
    SAYS(extras_check_file(PATH, &app, SLOT_SIZE, NULL), "would not start");
    make_app(&app, SLOT_SIZE + 1, 1);
    save(app.size);
    SAYS(extras_check_file(PATH, &app, SLOT_SIZE, NULL), "too large");
    static const struct {int at, value; const char *says;} changes[] = {
        {0, 0, "not an app"}, {32, 0, "not an app"}, {12, 5, "different chip"}, {23, 0, "no checksum"},
        {288, 0, "not made for this kit"}, {300, 'x', "not made for this kit"}, {296, 2, "newer firmware"}, {324, 'x', "different app"},
    };
    for (size_t i = 0; i < sizeof(changes) / sizeof(changes[0]); i++)
    {
        make_app(&app, 300000, 2);
        image[changes[i].at] = changes[i].value;
        resave(&app);
        SAYS(extras_check_file(PATH, &app, SLOT_SIZE, NULL), changes[i].says);
    }
    remove(PATH);
    SAYS(extras_check_file(PATH, &app, SLOT_SIZE, NULL), "could not be read");
    SAYS(extras_fill_slot(PATH, NULL), "could not be read");

    printf("-- power lost after every single write\n");
    static uint8_t old_app[SLOT_SIZE];
    make_app(&app, 1000000, 3);
    save(app.size);
    extras_fill_slot(PATH, NULL);
    memcpy(old_app, flash, SLOT_SIZE);
    make_app(&app, 900000, 4);
    save(app.size);
    int cuts = 0, wrong = 0;
    for (;; cuts++)
    {
        memcpy(flash, old_app, SLOT_SIZE);
        fail_after = cuts;
        error = extras_fill_slot(PATH, NULL);
        fail_after = -1;
        if (!error)
            break;
        // Untouched, or without a header, which the boot loader and this code both take for "no app"
        if (memcmp(flash, old_app, SLOT_SIZE) != 0 && flash[0] != 0xFF)
            wrong++;
        if (extras_fill_slot(PATH, NULL) || memcmp(flash, image, app.size) != 0)
            wrong++;
    }
    printf("      %d cuts\n", cuts);
    CHECK(cuts > 10 && wrong == 0, "never half an app, and the next start finishes the copy");
    remove(PATH);

    if (argc > 2)
    {
        printf("-- %s\n", argv[1]);
        FILE *fp = fopen(argv[1], "rb");
        extra_t real = {0};
        snprintf(real.id, sizeof(real.id), "%s", argv[2]);
        real.size = fp ? fread(image, 1, MAX_SIZE, fp) : 0;
        if (fp)
            fclose(fp);
        hex(image, real.size, real.sha256);
        SAYS(extras_check_file(argv[1], &real, SLOT_SIZE, NULL), NULL);
        SAYS(extras_fill_slot(argv[1], NULL), NULL);
    }
    printf(failures ? "%d FAILED\n" : "All passed.\n", failures);
    return failures != 0;
}
