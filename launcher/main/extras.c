// Extra apps: the store list, the checks before anything is installed, and the copy to flash.
// No screen and no buttons in here, so that tools/tests/test_extras.c can run all of it on a PC. The Apps tab is store.c.
#include "extras.h"

#include <cJSON.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define SECTOR_SIZE 0x1000
#define BLOCK_SIZE  0x10000

// Where things are in an app file: ESP-IDF 5.3 esp_app_format.h, esp_app_desc.h and "App Image Format" in its guide
#define IMAGE_MAGIC        0xE9
#define IMAGE_CHIP_ESP32S3 9
#define IMAGE_CHIP_ID      12  // uint16
#define IMAGE_HASHED       23  // 1 = the file ends with the SHA-256 of everything before it
#define IMAGE_DESC         32  // header (24) + first segment's header (8)
#define IMAGE_DESC_MAGIC   0xABCD5432
#define IMAGE_CUSTOM_DESC  288 // esp_app_desc_t is 256 bytes, .rodata_custom_desc comes right behind it

// What an app built with extras/kit has there (extras/kit/kit_boot.c). It promises that the app hands the next start
// back to the launcher before it does anything else, so that RESET always leaves it.
typedef struct
{
    char magic[8]; // "LAFVINAP"
    uint32_t version;
    char kit[24];
    char id[16];
} kit_desc_t;

#if defined(EXTRAS_HOST_TEST)
bool slot_read(uint32_t offset, void *buffer, size_t size);
bool slot_erase(uint32_t offset, size_t size);
bool slot_write(uint32_t offset, const void *buffer, size_t size);
#elif defined(ESP_PLATFORM)
#include <esp_partition.h>
static const esp_partition_t *slot(void)
{
    return esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_ANY, EXTRAS_PARTITION);
}
// These can't reach outside the slot: esp_partition checks the bounds
static bool slot_read(uint32_t offset, void *buffer, size_t size)
{
    return slot() && esp_partition_read(slot(), offset, buffer, size) == ESP_OK;
}
static bool slot_erase(uint32_t offset, size_t size)
{
    return slot() && esp_partition_erase_range(slot(), offset, size) == ESP_OK;
}
static bool slot_write(uint32_t offset, const void *buffer, size_t size)
{
    return slot() && esp_partition_write(slot(), offset, buffer, size) == ESP_OK;
}
#else // no flash on a PC
static bool slot_read(uint32_t offset, void *buffer, size_t size) { return false; }
static bool slot_erase(uint32_t offset, size_t size) { return false; }
static bool slot_write(uint32_t offset, const void *buffer, size_t size) { return false; }
#endif

// SHA-256 (FIPS 180-4), written out here so that the kit, the PC build and the tests run the same code

static uint32_t ror(uint32_t x, int n)
{
    return (x >> n) | (x << (32 - n));
}

static void sha256_block(uint32_t state[8], const uint8_t *data)
{
    static const uint32_t k[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
        0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
        0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
        0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
        0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2,
    };
    uint32_t w[64], v[8];
    for (int i = 0; i < 16; i++)
        w[i] = (uint32_t)data[i * 4] << 24 | data[i * 4 + 1] << 16 | data[i * 4 + 2] << 8 | data[i * 4 + 3];
    for (int i = 16; i < 64; i++)
        w[i] = w[i - 16] + w[i - 7] + (ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ (w[i - 15] >> 3)) +
               (ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ (w[i - 2] >> 10));
    memcpy(v, state, sizeof(v));
    for (int i = 0; i < 64; i++)
    {
        const uint32_t t1 = v[7] + (ror(v[4], 6) ^ ror(v[4], 11) ^ ror(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + k[i] + w[i];
        const uint32_t t2 = (ror(v[0], 2) ^ ror(v[0], 13) ^ ror(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
        memmove(v + 1, v, 7 * sizeof(uint32_t));
        v[4] += t1;
        v[0] = t1 + t2;
    }
    for (int i = 0; i < 8; i++)
        state[i] += v[i];
}

void extras_sha256_init(extras_sha256_t *s)
{
    static const uint32_t start[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
    memcpy(s->state, start, sizeof(start));
    s->length = 0;
}

void extras_sha256_add(extras_sha256_t *s, const void *data, size_t size)
{
    const uint8_t *in = data;
    size_t used = s->length % 64;
    s->length += size;
    if (used)
    {
        const size_t take = size < 64 - used ? size : 64 - used;
        memcpy(s->block + used, in, take);
        in += take, size -= take;
        if (used + take < 64)
            return;
        sha256_block(s->state, s->block);
    }
    for (; size >= 64; in += 64, size -= 64)
        sha256_block(s->state, in);
    memcpy(s->block, in, size);
}

void extras_sha256_end(extras_sha256_t *s, uint8_t digest[32])
{
    const uint64_t bits = s->length * 8;
    size_t used = s->length % 64;
    s->block[used++] = 0x80;
    if (used > 56)
    {
        memset(s->block + used, 0, 64 - used);
        sha256_block(s->state, s->block);
        used = 0;
    }
    memset(s->block + used, 0, 56 - used);
    for (int i = 0; i < 8; i++)
        s->block[56 + i] = bits >> (56 - 8 * i);
    sha256_block(s->state, s->block);
    for (int i = 0; i < 32; i++)
        digest[i] = s->state[i / 4] >> (24 - 8 * (i % 4));
}

static bool only_has(const char *text, const char *allowed)
{
    return text[strspn(text, allowed)] == 0;
}

// Copies a text field. False when it is too long to fit, or has control characters that would upset the screen. What
// makes text run from right to left or can't be seen (U+200B to U+200F, U+202A to U+202E, U+2060 to U+206F, U+FEFF)
// could make a name or address look like another one.
static bool get_text(const cJSON *json, const char *key, char *out, size_t size, bool needed)
{
    const char *text = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(json, key));
    out[0] = 0;
    if (!text || !text[0])
        return !needed;
    if (strlen(text) >= size)
        return false;
    for (const char *c = text; *c; c++)
    {
        const unsigned char *u = (const unsigned char *)c;
        if (u[0] < ' ' || u[0] == 0x7F || (u[0] == 0xC2 && u[1] < 0xA0))
            return false;
        if (u[0] == 0xE2 && ((u[1] == 0x80 && ((u[2] >= 0x8B && u[2] <= 0x8F) || (u[2] >= 0xAA && u[2] <= 0xAE))) ||
                             (u[1] == 0x81 && u[2] >= 0xA0 && u[2] <= 0xAF)))
            return false;
        if (u[0] == 0xEF && u[1] == 0xBB && u[2] == 0xBF)
            return false;
    }
    strcpy(out, text);
    return true;
}

// cJSON takes the first of two fields with one name, other programs the last: they would see another app
static bool has_doubles(const cJSON *json)
{
    int fields = 0;
    for (const cJSON *a = json ? json->child : NULL; a; a = a->next)
    {
        if (++fields > 50) // no list has that many, and comparing all of them would take long
            return true;
        for (const cJSON *b = a->next; b; b = b->next)
            if (strcasecmp(a->string, b->string) == 0)
                return true;
    }
    return false;
}

static const char *read_entry(const cJSON *json, extra_t *app, uint32_t slot_size)
{
    static const char *const lower = "abcdefghijklmnopqrstuvwxyz0123456789-";
    memset(app, 0, sizeof(*app));
    if (has_doubles(json))
        return "field (twice)";
    if (!get_text(json, "id", app->id, sizeof(app->id), true) || !only_has(app->id, lower) ||
        strcmp(app->id, "list") == 0) // list.json is the store list itself
        return "id";
    if (!get_text(json, "name", app->name, sizeof(app->name), true))
        return "name";
    if (!get_text(json, "version", app->version, sizeof(app->version), true))
        return "version";
    if (!get_text(json, "about", app->about, sizeof(app->about), false))
        return "about";
    if (!get_text(json, "licence", app->licence, sizeof(app->licence), true))
        return "licence";
    if (!get_text(json, "source", app->source, sizeof(app->source), true) || strncmp(app->source, "https://", 8) != 0)
        return "source";
    if (!get_text(json, "download", app->download, sizeof(app->download), true) || strncmp(app->download, "https://", 8) != 0)
        return "download";
    if (!get_text(json, "sha256", app->sha256, sizeof(app->sha256), true) || strlen(app->sha256) != 64 ||
        !only_has(app->sha256, "0123456789abcdef"))
        return "sha256";
    if (!get_text(json, "folder", app->folder, sizeof(app->folder), false) || !only_has(app->folder, lower))
        return "folder";
    if (!get_text(json, "extensions", app->extensions, sizeof(app->extensions), app->folder[0] != 0) ||
        !only_has(app->extensions, "abcdefghijklmnopqrstuvwxyz0123456789 "))
        return "extensions";
    const double size = cJSON_GetNumberValue(cJSON_GetObjectItemCaseSensitive(json, "size"));
    if (!(size >= SECTOR_SIZE && size <= slot_size))
        return "size";
    app->size = (uint32_t)size;
    return NULL;
}

// A list is three levels deep. cJSON calls itself for every level, up to 1000 of them, which is more than the
// launcher's stack holds: a damaged file on the card would then stop the launcher at every start.
static bool too_deep(const char *json)
{
    int depth = 0;
    bool in_text = false;
    for (const char *c = json; *c; c++)
    {
        if (in_text && *c == '\\' && c[1])
            c++;
        else if (*c == '"')
            in_text = !in_text;
        else if (!in_text && (*c == '[' || *c == '{') && ++depth > 8)
            return true;
        else if (!in_text && (*c == ']' || *c == '}'))
            depth--;
    }
    return false;
}

int extras_parse_list(const char *json, extra_t *out, int max, uint32_t slot_size, const char **error)
{
    int count = 0;
    cJSON *root = too_deep(json) ? NULL : cJSON_Parse(json);
    const cJSON *format = cJSON_GetObjectItemCaseSensitive(root, "format");
    const char *kit = cJSON_GetStringValue(cJSON_GetObjectItemCaseSensitive(root, "kit"));
    const cJSON *apps = cJSON_GetObjectItemCaseSensitive(root, "apps"), *item;

    *error = NULL;
    if (!cJSON_IsObject(root) || has_doubles(root) || !cJSON_IsNumber(format) || !cJSON_IsArray(apps))
        *error = "The list can't be read.";
    else if (format->valueint != 1)
        *error = "The list needs a newer firmware.";
    else if (!kit || strcmp(kit, EXTRAS_KIT) != 0)
        *error = "The list is for a different kit.";
    if (*error)
    {
        cJSON_Delete(root);
        return -1;
    }

    cJSON_ArrayForEach(item, apps)
    {
        if (count >= max)
            break;
        const char *bad = !cJSON_IsObject(item) ? "entry" : read_entry(item, &out[count], slot_size);
        for (int i = 0; !bad && i < count; i++)
            if (strcmp(out[i].id, out[count].id) == 0)
                bad = "id (twice)";
        if (bad)
            printf("extras: an entry is left out, bad %s\n", bad);
        else
            count++;
    }
    cJSON_Delete(root);
    return count;
}

uint32_t extras_list_number(const char *json)
{
    cJSON *root = too_deep(json) ? NULL : cJSON_Parse(json);
    const cJSON *item = cJSON_GetObjectItemCaseSensitive(root, "number");
    const double number = cJSON_IsNumber(item) ? item->valuedouble : 0;
    cJSON_Delete(root);
    return number >= 1 && number <= INT32_MAX && number == (uint32_t)number ? (uint32_t)number : 0;
}

char *extras_make_list(const extra_t *app)
{
    cJSON *root = cJSON_CreateObject();
    cJSON_AddNumberToObject(root, "format", 1);
    cJSON_AddStringToObject(root, "kit", EXTRAS_KIT);
    cJSON *item = cJSON_CreateObject();
    cJSON_AddItemToArray(cJSON_AddArrayToObject(root, "apps"), item);
    cJSON_AddStringToObject(item, "id", app->id);
    cJSON_AddStringToObject(item, "name", app->name);
    cJSON_AddStringToObject(item, "version", app->version);
    cJSON_AddStringToObject(item, "about", app->about);
    cJSON_AddStringToObject(item, "licence", app->licence);
    cJSON_AddStringToObject(item, "source", app->source);
    cJSON_AddStringToObject(item, "download", app->download);
    cJSON_AddStringToObject(item, "sha256", app->sha256);
    cJSON_AddNumberToObject(item, "size", app->size);
    cJSON_AddStringToObject(item, "folder", app->folder);
    cJSON_AddStringToObject(item, "extensions", app->extensions);
    char *text = cJSON_Print(root);
    cJSON_Delete(root);
    return text;
}

static long file_size(FILE *fp)
{
    return fseek(fp, 0, SEEK_END) == 0 ? ftell(fp) : -1;
}

static const char *check_header(const uint8_t *data, const extra_t *app)
{
    uint32_t magic;
    kit_desc_t kit;
    memcpy(&magic, data + IMAGE_DESC, sizeof(magic));
    memcpy(&kit, data + IMAGE_CUSTOM_DESC, sizeof(kit));
    if (data[0] != IMAGE_MAGIC || magic != IMAGE_DESC_MAGIC)
        return "This file is not an app.";
    if ((data[IMAGE_CHIP_ID] | data[IMAGE_CHIP_ID + 1] << 8) != IMAGE_CHIP_ESP32S3)
        return "This app is for a different chip.";
    if (data[IMAGE_HASHED] != 1)
        return "The app has no checksum.";
    if (memcmp(kit.magic, "LAFVINAP", 8) != 0 || strncmp(kit.kit, EXTRAS_KIT, sizeof(kit.kit)) != 0)
        return "This app was not made for this kit.";
    if (kit.version != 1)
        return "The app needs a newer firmware.";
    if (strncmp(kit.id, app->id, sizeof(kit.id)) != 0)
        return "The file holds a different app.";
    return NULL;
}

const char *extras_check_file(const char *path, const extra_t *app, uint32_t slot_size, extras_progress_cb_t progress)
{
    const char *error = NULL;
    uint8_t digest[32];
    char hex[65];
    extras_sha256_t whole, body;
    uint8_t *buffer = malloc(BLOCK_SIZE);
    FILE *fp = fopen(path, "rb");
    const long size = fp ? file_size(fp) : -1;

    if (!buffer)
        error = "Out of memory.";
    else if (size < 0 || fseek(fp, 0, SEEK_SET) != 0)
        error = "The app's file could not be read.";
    else if (size > slot_size)
        error = "The app is too large for this kit.";
    else if (size != app->size || size < SECTOR_SIZE)
        error = "The file has the wrong size.";

    extras_sha256_init(&whole);
    extras_sha256_init(&body);
    for (long done = 0; !error && done < size;)
    {
        const size_t chunk = size - done < BLOCK_SIZE ? size - done : BLOCK_SIZE;
        if (fread(buffer, 1, chunk, fp) != chunk)
            error = "The app's file could not be read.";
        else if (done == 0)
            error = check_header(buffer, app);
        if (error)
            break;
        extras_sha256_add(&whole, buffer, chunk);
        if (done < size - 32)
            extras_sha256_add(&body, buffer, done + chunk > size - 32 ? size - 32 - done : chunk);
        done += chunk;
        if (progress)
            progress("Checking", done * 100LL / size);
    }
    if (!error)
    {
        extras_sha256_end(&whole, digest);
        for (int i = 0; i < 32; i++)
            sprintf(hex + i * 2, "%02x", digest[i]);
        if (strcmp(hex, app->sha256) != 0)
            error = "The file is damaged (checksum).";
    }
    if (!error)
    {
        // The boot loader compares this one before it starts an app, so find out now
        uint8_t stored[32];
        extras_sha256_end(&body, digest);
        if (fseek(fp, size - 32, SEEK_SET) != 0 || fread(stored, 1, 32, fp) != 32 || memcmp(stored, digest, 32) != 0)
            error = "The app would not start (checksum).";
    }
    if (fp)
        fclose(fp);
    free(buffer);
    return error;
}

const char *extras_fill_slot(const char *path, extras_progress_cb_t progress)
{
    const char *error = NULL;
    uint8_t *first = malloc(SECTOR_SIZE), *wanted = malloc(BLOCK_SIZE), *actual = malloc(BLOCK_SIZE);
    FILE *fp = fopen(path, "rb");
    const long size = fp ? file_size(fp) : -1;

    if (!first || !wanted || !actual)
    {
        error = "Out of memory.";
        goto done;
    }
    if (size < SECTOR_SIZE || fseek(fp, 0, SEEK_SET) != 0 || fread(first, 1, SECTOR_SIZE, fp) != SECTOR_SIZE ||
        fseek(fp, size - 32, SEEK_SET) != 0 || fread(wanted, 1, 32, fp) != 32)
    {
        error = "The app's file could not be read.";
        goto done;
    }
    if (!slot_read(0, actual, SECTOR_SIZE) || !slot_read(size - 32, actual + SECTOR_SIZE, 32))
    {
        error = "Flash read failed.";
        goto done;
    }
    // The first sector is written last and names the build; the last 32 bytes are the checksum of all of it
    if (memcmp(actual, first, SECTOR_SIZE) == 0 && memcmp(actual + SECTOR_SIZE, wanted, 32) == 0)
        goto done;

    if (!slot_erase(0, SECTOR_SIZE))
        error = "Flash erase failed.";
    for (long offset = SECTOR_SIZE; !error && offset < size;)
    {
        // Up to the next 64 KB line, so that the chip can use its fast large erase from the second round on
        long chunk = BLOCK_SIZE - offset % BLOCK_SIZE;
        if (chunk > size - offset)
            chunk = size - offset;
        const long room = (chunk + SECTOR_SIZE - 1) / SECTOR_SIZE * SECTOR_SIZE;
        if (progress)
            progress("Loading", offset * 100LL / size);
        memset(wanted, 0xFF, room);
        if (fseek(fp, offset, SEEK_SET) != 0 || fread(wanted, 1, chunk, fp) != chunk)
            error = "The app's file could not be read.";
        else if (!slot_read(offset, actual, room))
            error = "Flash read failed.";
        else if (memcmp(wanted, actual, room) == 0)
            ; // left from last time: no wear
        else if (!slot_erase(offset, room))
            error = "Flash erase failed.";
        else if (!slot_write(offset, wanted, room))
            error = "Flash write failed.";
        else if (!slot_read(offset, actual, room) || memcmp(wanted, actual, room) != 0)
            error = "Flash verify failed.";
        offset += chunk;
    }
    if (!error && (!slot_write(0, first, SECTOR_SIZE) || !slot_read(0, actual, SECTOR_SIZE) ||
                   memcmp(first, actual, SECTOR_SIZE) != 0))
        error = "Flash verify failed.";
    if (!error && progress)
        progress("Loading", 100);

done:
    if (fp)
        fclose(fp);
    free(first);
    free(wanted);
    free(actual);
    return error;
}

int extras_version_compare(const char *a, const char *b)
{
    while (*a && *b)
    {
        if (isdigit((unsigned char)*a) && isdigit((unsigned char)*b))
        {
            while (*a == '0') a++;
            while (*b == '0') b++;
            const size_t a_len = strspn(a, "0123456789"), b_len = strspn(b, "0123456789");
            const int order = a_len != b_len ? (a_len > b_len ? 1 : -1) : strncmp(a, b, a_len);
            if (order)
                return order;
            a += a_len, b += b_len;
        }
        else if (*a != *b)
        {
            // 1.2-beta against 1.2.1: the dash comes first
            return *a == '-' ? -1 : *b == '-' ? 1 : (unsigned char)*a - (unsigned char)*b;
        }
        else
            a++, b++;
    }
    return *a == *b ? 0 : *a ? (*a == '-' ? -1 : 1) : (*b == '-' ? 1 : -1);
}
