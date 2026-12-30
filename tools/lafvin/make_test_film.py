#!/usr/bin/env python3
"""Draw the TV test pattern film for the launcher's Video tab, with sound. Everything in it is made here.

    python tools/lafvin/make_test_film.py "TV test pattern.avi"

Needs Pillow and ffmpeg. 30 seconds, 20 pictures a second, in the form that convert_video.py makes. What to look for:
- PIC counts every picture and the hand moves one step with each: a jump means that pictures were left out.
- Once a second the lamp by the clock flashes together with a 0.1 s beep of 1 kHz: they should stay together.
- From 20 seconds on the 1 kHz tone is steady: a click or a gap in it is a fault.
- The grid shows if the edges are cut off, the circle if the picture is stretched, the steps if greys are lost.
"""
import math
import os
import struct
import subprocess
import sys
import tempfile
import wave

from PIL import Image, ImageDraw, ImageFont

W, H, FPS, SECONDS, RATE = 320, 240, 20, 30, 44100
STEADY = 20 # second from which the tone goes on
BARS = [(191, 191, 191), (191, 191, 0), (0, 191, 191), (0, 191, 0), (191, 0, 191), (191, 0, 0), (0, 0, 191)]


def label(d, box, text, size, fill=(255, 255, 255)):
    d.rectangle(box, fill=(0, 0, 0))
    d.text(((box[0] + box[2]) / 2, (box[1] + box[3]) / 2 + 1), text, fill=fill, font=ImageFont.load_default(size), anchor="mm")


def card():
    im = Image.new("RGB", (W * 2, H * 2), (96, 96, 96)) # drawn twice as large, for smooth edges
    d = ImageDraw.Draw(im)
    for x in range(0, W + 1, 20):
        d.line([(x * 2, 0), (x * 2, H * 2)], fill=(200, 200, 200), width=2)
    for y in range(0, H + 1, 20):
        d.line([(0, y * 2), (W * 2, y * 2)], fill=(200, 200, 200), width=2)
    for x in range(0, W, 20): # castle along the edges
        for y in (0, H - 10):
            d.rectangle([x * 2, y * 2, x * 2 + 39, y * 2 + 19], fill=(255, 255, 255) if x // 20 % 2 else (0, 0, 0))
    inside = Image.new("RGB", im.size, (40, 40, 40))
    p = ImageDraw.Draw(inside)
    for i, colour in enumerate(BARS):
        p.rectangle([(60 + i * 200 // 7) * 2, 62 * 2, (60 + (i + 1) * 200 // 7) * 2, 118 * 2], fill=colour)
    for i in range(10):
        p.rectangle([(60 + i * 20) * 2, 118 * 2, (80 + i * 20) * 2, 144 * 2], fill=(i * 255 // 9,) * 3)
    for i, step in enumerate((8, 6, 4, 3, 2)): # finer and finer lines
        for x in range(0, 40, step):
            p.rectangle([(60 + i * 40 + x) * 2, 144 * 2, (60 + i * 40 + x) * 2 + step - 1, 160 * 2], fill=(255, 255, 255))
    mask = Image.new("L", im.size, 0)
    ImageDraw.Draw(mask).ellipse([(160 - 100) * 2, (120 - 100) * 2, (160 + 100) * 2, (120 + 100) * 2], fill=255)
    im.paste(inside, (0, 0), mask)
    d.ellipse([(160 - 100) * 2, (120 - 100) * 2, (160 + 100) * 2, (120 + 100) * 2], outline=(255, 255, 255), width=4)
    im = im.resize((W, H), Image.BOX)
    label(ImageDraw.Draw(im), [84, 40, 236, 61], "RETRO-GO REMAXXED", 14)
    return im


def picture(base, n):
    im = base.copy()
    d = ImageDraw.Draw(im)
    second, part = divmod(n, FPS)
    flash = part < 2
    label(d, [104, 161, 216, 178], f"PIC {n:03d}  {second:02d} s", 13)
    cx, cy, r = 160, 197, 17 # clock: the hand goes round once a second
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(0, 0, 0), outline=(255, 255, 255))
    a = 2 * math.pi * part / FPS
    d.line([(cx, cy), (cx + (r - 3) * math.sin(a), cy - (r - 3) * math.cos(a))], fill=(255, 220, 60), width=2)
    for x in (10, 270): # lamps
        d.rectangle([x, 100, x + 40, 140], fill=(255, 255, 255) if flash else (0, 0, 0), outline=(255, 255, 255))
    return im


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    base = card()
    with tempfile.TemporaryDirectory() as folder:
        sound = os.path.join(folder, "sound.wav")
        with wave.open(sound, "wb") as w:
            w.setnchannels(2), w.setsampwidth(2), w.setframerate(RATE)
            for i in range(RATE * SECONDS):
                at = i % RATE / RATE
                level = 0.3 * min(1, at / 0.002, max(0, (0.1 - at) / 0.002)) if i < RATE * STEADY else 0.15
                w.writeframesraw(struct.pack("<h", int(32767 * level * math.sin(2 * math.pi * 1000 * i / RATE))) * 2)
        ffmpeg = subprocess.Popen(
            ["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", f"{W}x{H}",
             "-r", str(FPS), "-i", "-", "-i", sound, "-map_metadata", "-1", "-vf", "scale=out_range=pc,format=yuvj420p",
             "-c:v", "mjpeg", "-q:v", "6", "-c:a", "libmp3lame", "-b:a", "128k", "-f", "avi", sys.argv[1]], stdin=subprocess.PIPE)
        for n in range(FPS * SECONDS):
            ffmpeg.stdin.write(picture(base, n).tobytes())
        ffmpeg.stdin.close()
        sys.exit(ffmpeg.wait())


if __name__ == "__main__":
    main()
