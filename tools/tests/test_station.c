// Host test for launcher/main/station.c.
//   cc -O2 -Ilauncher/main tools/tests/test_station.c launcher/main/station.c -o /tmp/test_station && /tmp/test_station [stations.m3u]
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "station.h"

static int failures = 0;
#define CHECK(cond, what) do { printf("%s  %s\n", (cond) ? "ok  " : "FAIL", what); failures += !(cond); } while (0)

int main(int argc, char **argv)
{
    station_t s[STATION_MAX];
    char m3u[] = "\xEF\xBB\xBF#EXTM3U\r\n#EXTINF:-1,First, one\r\nhttp://a.example/1\r\n\r\n  https://a.example/2?x=1  \r\nsong.mp3\r\n";
    int n = station_parse_list(m3u, s, STATION_MAX);
    CHECK(n == 2 && !strcmp(s[0].name, "First, one") && !strcmp(s[0].url, "http://a.example/1"), "m3u with a name");
    CHECK(n == 2 && !s[1].name && !strcmp(s[1].url, "https://a.example/2?x=1"), "m3u without a name");

    char pls[] = "[playlist]\nnumberofentries=2\nFile2=http://b.example/2\nTitle1=One\nFile1=http://b.example/1\nTitle2=Two=2\nTitle1=One\nLength1=-1\nVersion=2\n";
    n = station_parse_list(pls, s, STATION_MAX);
    CHECK(n == 2 && !strcmp(s[0].name, "Two=2") && !strcmp(s[1].name, "One") && !strcmp(s[1].url, "http://b.example/1"), "pls out of order");

    char many[8192] = "";
    for (int i = 0; i < 100; i++)
        strcat(many, "http://c.example/\n");
    CHECK(station_parse_list(many, s, STATION_MAX) == STATION_MAX, "no more than there is room for");
    char none[] = "";
    CHECK(station_parse_list(none, s, STATION_MAX) == 0, "empty file");

    // A stream with titles, cut into pieces of every size
    static uint8_t sound[5000], stream[8000], piece[8000], out[8000];
    size_t size = 0;
    for (int i = 0; i < 5000; i++)
    {
        sound[i] = rand();
        stream[size++] = sound[i];
        if (i % 1000 == 999)
        {
            char text[4096] = "";
            if (i == 999)
                strcpy(text, "StreamTitle='It's A - B';StreamUrl='x';");
            if (i == 2999) // longer than we keep
                sprintf(text, "StreamTitle='%0300d';", 7);
            const int blocks = (strlen(text) + 15) / 16;
            stream[size++] = blocks;
            memcpy(stream + size, text, blocks * 16);
            size += blocks * 16;
        }
    }
    bool same = true, titles = true;
    for (int step = 1; step < 1500; step += 7)
    {
        icy_t icy;
        size_t kept = 0;
        int seen = 0;
        icy_reset(&icy, 1000);
        for (size_t pos = 0; pos < size; pos += step)
        {
            const size_t part = size - pos < (size_t)step ? size - pos : (size_t)step;
            memcpy(piece, stream + pos, part);
            const size_t got = icy_filter(&icy, piece, part);
            memcpy(out + kept, piece, got);
            kept += got;
            if (icy.new_title)
                titles &= seen++ > 0 || step > 1000 || !strcmp(icy.title, "It's A - B");
            icy.new_title = false;
        }
        same &= kept == 5000 && !memcmp(out, sound, 5000);
        titles &= seen >= 1 && strlen(icy.title) == sizeof(icy.title) - 1;
    }
    CHECK(same, "sound comes through whole");
    CHECK(titles, "titles are found and cut to size");

    listed_station_t listed[3];
    char list[] = "#EXTM3U\n#EXTINF:-1,No genre yet\nhttp://a/0\n#EXTGRP:Jazz\r\n#EXTINF:-1,One, two\r\nhttps://a/1\r\nhttp://a/no-name\n"
                  "#EXTINF:-1,Bad address\nftp://a/2\n#EXTGRP:Rock\n#EXTINF:-1,Three\nhttp://a/3\n#EXTINF:-1,Four\nhttp://a/4\n#EXTINF:-1,Five\nhttp://a/5\n";
    const int found = station_parse_catalogue(list, listed, 3); // changes the text, and CHECK looks twice
    CHECK(found == 3 && !strcmp(listed[0].genre, "Jazz") && !strcmp(listed[0].name, "One, two") &&
          !strcmp(listed[0].url, "https://a/1") && !strcmp(listed[1].genre, "Rock") && !strcmp(listed[2].name, "Four"), "a list with genres");
    char name[12];
    station_file_name("a/b:c. ", name, sizeof(name));
    bool good = !strcmp(name, "a-b-c");
    station_file_name("../../longer than that", name, sizeof(name));
    good &= !strcmp(name, "-.-..-longe");
    station_file_name("", name, sizeof(name));
    CHECK(good && !strcmp(name, "-"), "file names stay in their folder");
    if (argc > 1) // a list that is about to go online: every entry must be readable
    {
        static char text[32 * 1024 + 1];
        static listed_station_t all[250];
        FILE *fp = fopen(argv[1], "rb");
        text[fp ? fread(text, 1, sizeof(text) - 1, fp) : 0] = 0;
        int wanted = 0;
        for (const char *c = text; (c = strstr(c, "#EXTINF:")); c++)
            wanted++;
        const int count = station_parse_catalogue(text, all, 250);
        printf("%d of %d stations in %s\n", count, wanted, argv[1]);
        CHECK(count > 0 && count == wanted, "every station in the list can be read");
    }
    return failures != 0;
}
