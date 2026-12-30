// PC test for components/retro-go/rg_backup.c, see run.sh. The first argument is an empty folder.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include "rg_backup.h"

uint32_t rg_crc32(uint32_t crc, const uint8_t *buf, size_t len)
{
    crc = ~crc;
    for (size_t i = 0; i < len; ++i)
        for (int j = (crc ^= buf[i], 0); j < 8; ++j)
            crc = (crc >> 1) ^ (0xEDB88320 & -(crc & 1));
    return ~crc;
}

static int failures;
#define CHECK(cond) do { if (!(cond)) printf("FAILED, line %d: %s\n", __LINE__, #cond), failures++; } while (0)

static void put(const char *name, const char *data, size_t size)
{
    FILE *fp = fopen(name, "wb");
    fwrite(data, 1, size, fp);
    fclose(fp);
}
static bool is(const char *name, const char *data, size_t size)
{
    char buffer[4096];
    FILE *fp = fopen(name, "rb");
    if (!fp)
        return false;
    size_t got = fread(buffer, 1, sizeof(buffer), fp);
    fclose(fp);
    return got == size && memcmp(buffer, data, size) == 0;
}

int main(int argc, char **argv)
{
    rg_backup_info_t info;
    if (argc < 2 || chdir(argv[1]) != 0)
        return 2;
    CHECK(rg_backup_make("a.bin", "config", "v", 1) != NULL); // no folder
    mkdir("config", 0777);
    CHECK(rg_backup_make("a.bin", "config", "v", 1) != NULL); // no files
    CHECK(access("a.bin", F_OK) != 0);

    put("config/global.json", "{\"Look\":3}\0", 11); // with the zero that rg_settings.c writes
    put("config/wifi.json", "{\"password\":\"x\"}", 16);
    put("config/empty.txt", "", 0);
    put("config/boot.json", "boot", 4);
    mkdir("config/folder", 0777);
    CHECK(rg_backup_make("a.bin", "config", "1.0.20 beta", 1234567890) == NULL);
    CHECK(rg_backup_check("a.bin", &info) == NULL);
    CHECK(info.files == 3 && info.wifi && info.time == 1234567890 && strcmp(info.version, "1.0.20 beta") == 0);

    // Changed since: one other, one gone, one new
    put("config/global.json", "other", 5);
    remove("config/empty.txt");
    put("config/nes.json", "new", 3);
    put("config/boot.json", "boot2", 5);
    CHECK(rg_backup_restore("a.bin", "config", "undo.bin", "v2", 2) == NULL);
    CHECK(is("config/global.json", "{\"Look\":3}\0", 11) && is("config/empty.txt", "", 0) && is("config/boot.json", "boot2", 5));
    CHECK(access("config/nes.json", F_OK) != 0);
    // And back again, from the file the undo copy goes to
    CHECK(rg_backup_restore("undo.bin", "config", "undo.bin", "v3", 3) == NULL);
    CHECK(is("config/global.json", "other", 5) && is("config/nes.json", "new", 3) && access("config/empty.txt", F_OK) != 0);
    CHECK(rg_backup_check("undo.bin", &info) == NULL && info.files == 3 && info.time == 3);
    // After a reset the folder is gone
    CHECK(system("rm -r config") == 0);
    CHECK(rg_backup_restore("a.bin", "config", "undo.bin", "v", 1) == NULL && is("config/wifi.json", "{\"password\":\"x\"}", 16));
    CHECK(rg_backup_check("undo.bin", &info) == NULL && info.time == 3); // kept, there was nothing to save

    // Every shorter file and every single wrong byte is refused, and the settings stay
    char good[4096];
    FILE *fp = fopen("a.bin", "rb");
    size_t size = fread(good, 1, sizeof(good), fp);
    fclose(fp);
    put("config/global.json", "mine", 4);
    for (size_t i = 0; i < size; ++i)
    {
        put("bad.bin", good, i);
        CHECK(rg_backup_restore("bad.bin", "config", "undo.bin", "v", 1) != NULL);
        good[i] ^= 0x41;
        put("bad.bin", good, size);
        CHECK(rg_backup_restore("bad.bin", "config", "undo.bin", "v", 1) != NULL);
        good[i] ^= 0x41;
    }
    CHECK(is("config/global.json", "mine", 4));
    // A right checksum over a name that leads out of the folder
    char *name = memmem(good, size, "global.json", 11);
    memcpy(name, "../al.json", 10);
    uint32_t crc = rg_crc32(0, (uint8_t *)good, size - 4);
    memcpy(good + size - 4, &crc, 4);
    put("bad.bin", good, size);
    CHECK(rg_backup_check("bad.bin", NULL) != NULL);
    // Power gone between deleting the old backup and naming the new one
    CHECK(rename("a.bin", "a.bin.new") == 0 && rg_backup_check("a.bin", NULL) == NULL);
    // Card full: the old backup stays
    CHECK(rename("a.bin.new", "a.bin") == 0 && symlink("/dev/full", "a.bin.new") == 0);
    CHECK(rg_backup_make("a.bin", "config", "v", 9) != NULL);
    CHECK(rg_backup_check("a.bin", &info) == NULL && info.time == 1234567890);

    puts(failures ? "Settings backup: FAILED" : "Settings backup: all passed");
    return failures != 0;
}
