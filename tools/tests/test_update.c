// Host test for components/retro-go/rg_update.c against a fake flash chip.
//   cc -DRG_UPDATE_HOST_TEST -DRG_SIGNATURE_HOST_TEST -Icomponents/retro-go tools/tests/test_update.c components/retro-go/rg_update.c \
//      components/retro-go/rg_signature.c -lmbedcrypto -o /tmp/test_update     (signed images: tools/tests/signature/run.sh)
//   /tmp/test_update retro-go_*.img <target-name>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rg_update.h"

uint8_t *fake_flash;
size_t fake_flash_size = 16 * 1024 * 1024;
int fake_fail_after_writes = -1;

uint32_t rg_crc32(uint32_t crc, const uint8_t *buf, size_t len)
{
    crc = ~crc;
    for (size_t i = 0; i < len; ++i)
    {
        crc ^= buf[i];
        for (int j = 0; j < 8; ++j)
            crc = (crc >> 1) ^ (0xEDB88320 & -(crc & 1));
    }
    return ~crc;
}

static int failures = 0;
#define CHECK(cond, what) do { if (cond) printf("ok    %s\n", what); else { printf("FAIL  %s\n", what); failures++; } } while (0)

static uint8_t *image;
static long image_size;

static void write_file(const char *path, const uint8_t *data, long size)
{
    FILE *fp = fopen(path, "wb");
    fwrite(data, 1, size, fp);
    fclose(fp);
}

typedef struct { uint32_t offset, size; char label[17]; } app_t;
static app_t apps[16];
static int apps_count;

static int region_matches(const app_t *app)
{
    return memcmp(fake_flash + app->offset, image + app->offset, app->size) == 0;
}

static int region_blank(const app_t *app)
{
    for (uint32_t i = 0; i < app->size; ++i)
        if (fake_flash[app->offset + i] != 0xFF)
            return 0;
    return 1;
}

int main(int argc, char **argv)
{
    if (argc < 3)
        return 2;
    const char *path = argv[1], *target = argv[2];
    FILE *fp = fopen(path, "rb");
    fseek(fp, 0, SEEK_END);
    image_size = ftell(fp);
    image = malloc(image_size);
    fseek(fp, 0, SEEK_SET);
    fread(image, 1, image_size, fp);
    fclose(fp);

    for (int pos = 0x8000; image[pos] == 0xAA && image[pos + 1] == 0x50; pos += 32)
    {
        if (image[pos + 2] != 0)
            continue;
        app_t *app = &apps[apps_count++];
        memcpy(&app->offset, image + pos + 4, 4);
        memcpy(&app->size, image + pos + 8, 4);
        memcpy(app->label, image + pos + 12, 16);
    }
    printf("image: %ld bytes, %d apps\n", image_size, apps_count);

    fake_flash = malloc(fake_flash_size);
    memset(fake_flash, 0xFF, fake_flash_size);
    memcpy(fake_flash + 0x8000, image + 0x8000, 0xC00); // a device that has this layout
    memset(fake_flash + 0x9000, 0x5A, 0x7000);          // nvs, otadata, phy: must never change

    rg_update_info_t info;
    const char *err = rg_update_check_image(path, target, &info, NULL);
    CHECK(err == NULL, "good image passes the check");
    if (err) printf("      (%s)\n", err);
    printf("      name '%s' version '%s' target '%s'\n", info.name, info.version, info.target);
    CHECK(rg_update_check_image(path, "some-other-device", NULL, NULL) != NULL, "image for another device is refused");
    CHECK(rg_update_check_image("/nonexistent.img", target, NULL, NULL) != NULL, "missing file is refused");

    image[0x20000] ^= 1;
    write_file("/tmp/test_update_bad.img", image, image_size);
    image[0x20000] ^= 1;
    err = rg_update_check_image("/tmp/test_update_bad.img", target, NULL, NULL);
    CHECK(err && strstr(err, "checksum"), "one flipped bit is caught by the checksum");
    write_file("/tmp/test_update_bad.img", image, 4096);
    CHECK(rg_update_check_image("/tmp/test_update_bad.img", target, NULL, NULL) != NULL, "truncated file is refused");

    fake_flash[0x8000 + 8] ^= 0x10; // the device's first partition has another size
    err = rg_update_check_image(path, target, NULL, NULL);
    CHECK(err && strstr(err, "layout"), "different partition layout is refused");
    fake_flash[0x8000 + 8] ^= 0x10;

    // Stage 1, as the launcher does it: only the updater partition
    err = rg_update_write_apps(path, "updater", NULL, NULL);
    CHECK(err == NULL, "stage 1 writes the updater partition");
    for (int i = 0; i < apps_count; ++i)
    {
        if (strcmp(apps[i].label, "updater") == 0)
            CHECK(region_matches(&apps[i]), "  updater partition equals the image");
        else
            CHECK(region_blank(&apps[i]), "  other partition untouched");
    }

    // Stage 2, as the updater does it, with the write failing part way (a power cut)
    fake_fail_after_writes = 40;
    err = rg_update_write_apps(path, NULL, "updater", NULL);
    CHECK(err != NULL, "stage 2 reports a failed write");
    fake_fail_after_writes = -1;
    err = rg_update_write_apps(path, NULL, "updater", NULL);
    CHECK(err == NULL, "stage 2 completes when run again");
    for (int i = 0; i < apps_count; ++i)
        CHECK(region_matches(&apps[i]), "  partition equals the image");

    // A further run must find nothing to do: any erase or write would fail here
    fake_fail_after_writes = 0;
    uint8_t *before = malloc(fake_flash_size);
    memcpy(before, fake_flash, fake_flash_size);
    err = rg_update_write_apps(path, NULL, NULL, NULL);
    CHECK(err == NULL && memcmp(before, fake_flash, fake_flash_size) == 0, "repeat run changes nothing");

    int untouched = 1;
    for (int i = 0x9000; i < 0x10000; ++i)
        untouched &= fake_flash[i] == 0x5A;
    for (int i = 0; i < 0x8000; ++i)
        untouched &= fake_flash[i] == 0xFF;
    CHECK(untouched, "boot loader, nvs, otadata and phy areas never written");
    CHECK(memcmp(fake_flash + 0x8000, image + 0x8000, 0xC00) == 0, "partition table never written");
    CHECK(rg_update_write_apps(path, "no-such-app", NULL, NULL) != NULL, "unknown app name is an error");

    printf("%s\n", failures ? "FAILED" : "ALL PASSED");
    return failures != 0;
}
