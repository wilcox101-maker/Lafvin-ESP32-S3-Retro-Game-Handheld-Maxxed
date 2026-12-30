# Internet radio

The launcher's Radio tab plays MP3 stations over Wi-Fi. Playing, and finding and saving stations, passed on a kit. Listening
without saving came after that test and has only been tried on a PC so far.

1. Connect the kit to Wi-Fi: MENU, Options, Wi-Fi options.
2. Most stations offer a small `.m3u` or `.pls` file on their website ("listen in your own player"). Choose the MP3 one and
   put it in a folder named `radio` on the card.
3. START and SELECT move between the tabs until Radio shows. A plays.

## Find stations

The first row of the tab, **[Find stations]**, fetches a list of stations over Wi-Fi and shows it by genre. A on a station
offers two things: **Listen** plays it without saving anything, and LEFT and RIGHT go on to the next one of the genre; START
saves the one you hear. **Save to Radio** keeps it as a file of its own in `radio`. "All of these, in one file" saves the
whole genre, so that LEFT and RIGHT change the station. The kit keeps the list (`retro-go/stations.m3u`) and uses it when the newest one can't be fetched.

The list is a file on the web, not part of the firmware, so it can grow without an update. It comes from
`benchtested.dev/lafvin/stations.m3u`, and from `store/stations.m3u` in this repository when that can't be read. Each genre
starts with a line `#EXTGRP:<genre>`, then two lines per station as below. Only stations go in that publish the MP3 address
themselves, and none that asks not to be linked: SomaFM does (<https://somafm.com/linktous/>). Check a new list with
`python3 tools/lafvin/station_list.py stations.m3u`, and play every address. It wants plain ASCII, one name and one address
per station, and servers by name: a number, such as the address of someone's router, is refused.

## Your own list

You can also write a list yourself, with up to 64 stations in one file. Save it as, for example, `My stations.m3u`:

    #EXTM3U
    #EXTINF:-1,Name of the station
    http://address.example/stream.mp3

| Button | While it plays |
|---|---|
| A | Pause and play |
| B | Stop, back to the list |
| LEFT, RIGHT | Previous and next station in the same file |
| UP, DOWN | Volume, 1% a step; above 100% on to [+6 dB](music.md#louder-than-100) |
| START | Saves the station, when you listen from Find stations |
| SELECT | Screen off to save power. Any button turns it on again and does nothing else |

The song's name shows when the station sends it. Auto sleep waits while the radio plays.

## Limits

- MP3 only. Many stations send AAC, some of them next to an MP3 stream. The tab says so when a station is not MP3.
- Very old SHOUTcast servers that answer `ICY 200 OK` instead of a normal web reply can't be reached.
- Addresses that start with `https` need a certificate from a known authority, which is checked.
- The radio stops when you leave the tab: it can't play behind the menus or a game.

## How it fits

- A task fetches the stream into 64 KB of PSRAM, 4 seconds at 128 kbit/s. Playing starts at 24 KB, and again after the
  buffer has run empty. When the line drops, it connects again and gives up after three failures in a row.
- Song titles come as "ICY" metadata: the kit asks with `Icy-MetaData: 1`, and the station then puts a short text into the
  stream after every `icy-metaint` bytes. `station.c` takes it out again.
- The sound decoder and the speaker task are the [Music tab](music.md)'s.

Host test: `tools/tests/test_station.c`.
