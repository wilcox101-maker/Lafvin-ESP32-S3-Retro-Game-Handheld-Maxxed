# Internet radio

The launcher's Radio tab plays MP3 stations over Wi-Fi. It has not been tried on a kit yet: it was tested on a PC
and in a chip emulator, against made-up stations.

1. Connect the kit to Wi-Fi: MENU, Options, Wi-Fi options.
2. Most stations offer a small `.m3u` or `.pls` file on their website ("listen in your own player"). Choose the MP3 one and
   put it in a folder named `radio` on the card.
3. START and SELECT move between the tabs until Radio shows. A plays.

You can also write a list yourself, with up to 64 stations in one file. Save it as, for example, `My stations.m3u`:

    #EXTM3U
    #EXTINF:-1,Name of the station
    http://address.example/stream.mp3

| Button | While it plays |
|---|---|
| A | Pause and play |
| B | Stop, back to the list |
| LEFT, RIGHT | Previous and next station in the same file |
| UP, DOWN | Volume, 1% a step |
| SELECT | Screen off to save power. Any button turns it on again and does nothing else |

The song's name shows when the station sends it. Auto sleep waits while the radio plays.

## Limits

- MP3 only. Many stations send AAC, some of them next to an MP3 stream. The tab says so when a station is not MP3.
- Very old SHOUTcast servers that answer `ICY 200 OK` instead of a normal web reply can't be reached.
- Addresses that start with `https` need a certificate from a known authority, which is checked. They also need
  about 33 KB of fast memory while they connect. With the Bluetooth pad on as well there may be too little, and the tab says
  that the station does not answer: switch the pad off and restart, or use the station's `http` address.
- The radio stops when you leave the tab: it can't play behind the menus or a game.

## How it fits

- A task fetches the stream into 64 KB of PSRAM, 4 seconds at 128 kbit/s. Playing starts at 24 KB, and again after the
  buffer has run empty. When the line drops, it connects again and gives up after three failures in a row.
- Song titles come as "ICY" metadata: the kit asks with `Icy-MetaData: 1`, and the station then puts a short text into the
  stream after every `icy-metaint` bytes. `station.c` takes it out again.
- The sound decoder and the speaker task are the [Music tab](music.md)'s.

Host test: `tools/tests/test_station.c`.
