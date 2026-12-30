// PC test of the signature checks, see run.sh: test_signature <folder with the samples>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rg_signature.h"
#include "rg_update.h"

uint8_t *fake_flash;
size_t fake_flash_size = 16 * 1024 * 1024;
int fake_fail_after_writes = 0; // nothing may be written here

uint32_t rg_crc32(uint32_t crc, const uint8_t *buf, size_t len)
{
    crc = ~crc;
    for (size_t i = 0; i < len; ++i)
        for (int j = (crc ^= buf[i], 0); j < 8; ++j)
            crc = (crc >> 1) ^ (0xEDB88320 & -(crc & 1));
    return ~crc;
}

static size_t read_file(const char *path, void *out, size_t max)
{
    FILE *fp = fopen(path, "rb");
    const size_t size = fp ? fread(out, 1, max, fp) : 0;
    if (fp)
        fclose(fp);
    return size;
}

int main(int argc, char **argv)
{
    int failures = 0, lists = 0, images = 0;
    DIR *dir = argc > 1 ? opendir(argv[1]) : NULL;
    if (!dir)
        return 2;
    fake_flash = malloc(fake_flash_size);
    for (struct dirent *entry; (entry = readdir(dir));)
    {
        static uint8_t data[1 << 20], der[RG_SIGNATURE_MAX];
        const char *name = entry->d_name, *extension = strrchr(name, '.');
        char path[600], text[129];
        const bool wanted = strstr(name, "good") != NULL;
        bool good;
        snprintf(path, sizeof(path), "%s/%s", argv[1], name);
        if (extension && !strcmp(extension, ".json"))
        {
            // As in store.c
            const size_t size = read_file(path, data, sizeof(data));
            strcat(path, ".sig");
            const size_t text_size = read_file(path, text, sizeof(text));
            rg_signature_t *check = rg_signature_begin(RG_SIGNATURE_LIST);
            rg_signature_add(check, data, size);
            good = rg_signature_end(check, der, text_size > 128 ? 0 : rg_signature_decode(der, sizeof(der), text, text_size));
            lists++;
        }
        else if (extension && !strcmp(extension, ".img"))
        {
            rg_update_info_t info = {0};
            read_file(path, data, sizeof(data));
            memcpy(fake_flash + 0x8000, data + 0x8000, 0xC00);
            const char *error = rg_update_check_image(path, "lafvin-retro-game", &info, NULL);
            good = !error && info.signature == RG_UPDATE_SIGNED;
            // The only one without a signature is let through as such: the launcher refuses or asks
            if (strstr(name, "unsigned") && (error || info.signature != RG_UPDATE_NOT_SIGNED))
                printf("FAILED: %s is not seen as unsigned\n", name), failures++;
            if (!good)
                printf("      %s: %s\n", name, error ? strtok(strdup(error), "\n") : "no signature");
            images++;
        }
        else
            continue;
        if (good != wanted)
            printf("FAILED: %s was %s\n", name, good ? "accepted" : "refused"), failures++;
    }
    printf("Signatures: %d lists, %d images, %s\n", lists, images, failures || !lists || !images ? "FAILED" : "all passed");
    return failures || !lists || !images;
}
