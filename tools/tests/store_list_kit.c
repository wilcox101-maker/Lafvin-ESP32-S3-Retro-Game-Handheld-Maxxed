// Prints what the kit makes of a store list, for tools/tests/test_store_list.py: per file \x1d, then one line per app, fields apart by \x1f
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "extras.h"

bool slot_read(uint32_t offset, void *buffer, size_t size) { return false; }
bool slot_erase(uint32_t offset, size_t size) { return false; }
bool slot_write(uint32_t offset, const void *buffer, size_t size) { return false; }

int main(int argc, char **argv)
{
    static char text[EXTRAS_LIST_MAX + 1];
    static extra_t apps[EXTRAS_MAX];
    const char *error;
    for (int f = 1; f < argc; f++)
    {
        FILE *fp = fopen(argv[f], "rb");
        if (!fp)
            return 2;
        text[fread(text, 1, EXTRAS_LIST_MAX, fp)] = 0;
        fclose(fp);
        const int count = extras_parse_list(text, apps, EXTRAS_MAX, 1920 * 1024, &error);
        printf("\x1d");
        for (int i = 0; i < count; i++)
            printf("\x1e%s\x1f%s\x1f%s\x1f%s\x1f%s\x1f%s\x1f%s\x1f%s\x1f%s\x1f%s\x1f%u\x1f", apps[i].id, apps[i].name, apps[i].version, apps[i].about,
                   apps[i].licence, apps[i].source, apps[i].download, apps[i].sha256, apps[i].folder, apps[i].extensions, (unsigned)apps[i].size);
    }
    return 0;
}
