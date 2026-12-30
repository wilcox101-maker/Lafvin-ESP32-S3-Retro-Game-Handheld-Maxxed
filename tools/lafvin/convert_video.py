#!/usr/bin/env python3
"""Turn films into files that the launcher's Video tab can play.

    python tools/lafvin/convert_video.py film.mp4 another.mkv
    python tools/lafvin/convert_video.py --out E:\\video "My films"

Needs ffmpeg (https://ffmpeg.org) on the PATH, or name it with --ffmpeg. The source files are only read. The result is an
AVI file with Motion JPEG pictures that fit 320x240 and MP3 sound: about 10 MB a minute.
"""
import argparse
import os
import shutil
import subprocess
import sys

FILMS = {".mp4", ".mkv", ".mov", ".webm", ".avi", ".m4v", ".mpg", ".mpeg", ".wmv", ".flv", ".ts", ".3gp"}


def command(ffmpeg, source, target, fps, quality):
    # yuvj420p is the only colour layout of ffmpeg's that the kit's decoder reads. fps comes first so that no time is spent on
    # pictures that are left out.
    picture = (f"fps={fps},scale=320:240:force_original_aspect_ratio=decrease:force_divisible_by=2:out_range=pc,"
               "setsar=1,format=yuvj420p")
    return [ffmpeg, "-hide_banner", "-loglevel", "error", "-stats", "-nostdin", "-y", "-i", source,
            "-map", "0:v:0", "-map", "0:a:0?", "-map_metadata", "-1", "-vf", picture,
            "-c:v", "mjpeg", "-q:v", str(quality), "-c:a", "libmp3lame", "-b:a", "128k", "-ar", "44100", "-ac", "2",
            "-f", "avi", target]


def find_films(paths):
    for path in paths:
        if os.path.isdir(path):
            for name in sorted(os.listdir(path)):
                if os.path.splitext(name)[1].lower() in FILMS:
                    yield os.path.join(path, name)
        else:
            yield path


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("films", nargs="+", help="film files, or folders with films in them")
    parser.add_argument("--out", default="video", help="folder for the results (default: video, in the current folder)")
    parser.add_argument("--fps", type=int, default=20, choices=range(5, 31), metavar="5-30", help="pictures a second (default 20)")
    parser.add_argument("--quality", type=int, default=6, choices=range(2, 21), metavar="2-20",
                        help="2 is best and largest, 20 worst and smallest (default 6)")
    parser.add_argument("--force", action="store_true", help="make files again that are already there")
    parser.add_argument("--ffmpeg", default="ffmpeg", help="where ffmpeg is, if it is not on the PATH")
    args = parser.parse_args()

    ffmpeg = shutil.which(args.ffmpeg)
    if not ffmpeg:
        sys.exit("ffmpeg was not found. Install it from https://ffmpeg.org, or name it with --ffmpeg.")
    films = list(find_films(args.films))
    if not films:
        sys.exit("No films found.")
    os.makedirs(args.out, exist_ok=True)

    failed, written = 0, set()
    for source in films:
        target = os.path.join(args.out, os.path.splitext(os.path.basename(source))[0] + ".avi")
        if not os.path.isfile(source):
            print(f"{source}: no such file")
            failed += 1
            continue
        if os.path.abspath(target) == os.path.abspath(source) or target.lower() in written:
            print(f"{source}: {target} would be written over another film, left out")
            failed += 1
            continue
        written.add(target.lower())
        if os.path.exists(target) and not args.force:
            print(f"{target} is already there")
            continue
        print(f"{source} -> {target}", flush=True)
        part = target + ".part" # so that a stopped run leaves no half film that looks whole
        done = subprocess.run(command(ffmpeg, source, part, args.fps, args.quality)).returncode == 0
        if done:
            os.replace(part, target)
            print(f"  {os.path.getsize(target) / 1e6:.1f} MB")
        else:
            failed += 1
            if os.path.exists(part):
                os.remove(part)
    if failed:
        sys.exit(f"{failed} not converted")


if __name__ == "__main__":
    main()
