// The kit's reader of station lists, for tools/tests/test_station_list.py: prints what it finds in each file.
//   cc -g -fsanitize=address,undefined -Ilauncher/main tools/tests/station_list_kit.c launcher/main/station.c -o /tmp/station_list_kit
// The limits are those of launcher/main/radio.c.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "station.h"

int main(int argc, char **argv)
{
    static listed_station_t stations[250];
    static char bytes[32 * 1024];
    for (int arg = 1; arg < argc; arg++)
    {
        FILE *fp = fopen(argv[arg], "rb");
        if (!fp)
            return 1;
        const size_t length = fread(bytes, 1, sizeof(bytes), fp);
        fclose(fp);
        char *text = malloc(length + 1); // to the byte, so that the sanitizer sees a step too far
        memcpy(text, bytes, length);
        text[length] = 0;
        const int count = station_parse_catalogue(text, stations, 250);
        printf("\x1d");
        for (int i = 0; i < count; i++)
        {
            char file[68];
            station_file_name(stations[i].name, file, sizeof(file));
            if (!file[0] || file[0] == '.' || strpbrk(file, "/\\:"))
                return 2;
            printf("\x1e%s\x1f%s\x1f%s", stations[i].genre, stations[i].name, stations[i].url);
        }
        free(text);
    }
    return 0;
}
