#!/usr/bin/env python3
"""Two emulated kits (Espressif's QEMU) play one NES program over a simulated radio.

    RG_LINK=serial PROJECT_VER=qemu python rg_tool.py --target lafvin-qemu --fatsize 0x200000 release retro-core
    python3 tools/tests/link/qemu_pair.py retro-go_qemu_lafvin-qemu.img

This runs the kit's real app: its start, its loop, its link mode. The serial ports of the two chips
meet in this script, which delays and loses packets. Needs IDF_PATH and qemu-system-xtensa 9.2.2 on PATH.
QEMU's clock is not the chip's, so the frame times say nothing about a kit.
"""
import heapq
import json
import os
import random
import re
import socket
import struct
import subprocess
import sys
import tempfile
import threading
import time
import zlib
from pathlib import Path

HERE = Path(__file__).resolve().parent
SAVE = b"the owner's own save, which must stay as it is"
FLAGS = 0x02 | 0x08  # RG_BOOT_ONCE | RG_BOOT_NETPLAY

# name, scene (link_play.c), delay ms, jitter ms, loss %, cut after s of play (0 = never), same version of the game, frames wanted
CASES = [
    ("good radio", 0, 3, 1, 0, 0, True, 1200),
    ("5% lost", 0, 6, 3, 5, 0, True, 1200),
    ("20% lost", 0, 8, 4, 20, 0, True, 1200),
    ("menu open for 6 s on one kit", 1, 5, 2, 2, 0, True, 1200),
    ("one player leaves", 2, 5, 2, 2, 0, True, 0),
    ("radio cut", 0, 5, 2, 2, 8, True, 0),
    ("different games", 0, 5, 2, 0, 0, False, 0),
]


def card(folder, rom, name, scene):
    (folder / "roms/nes").mkdir(parents=True)
    (folder / "retro-go/config").mkdir(parents=True)
    (folder / "retro-go/saves/nes").mkdir(parents=True)
    (folder / "roms/nes" / name).write_bytes(rom)
    (folder / "retro-go/saves/nes" / (name + ".sav")).write_bytes(SAVE)
    (folder / "retro-go/config/boot.json").write_text(json.dumps(
        {"BootName": "nes", "BootArgs": f"/sd/roms/nes/{name}", "BootFlags": FLAGS}))
    (folder / "retro-go/config/global.json").write_text(json.dumps({"LinkTest": scene}))


def flash(image, folder, out):
    fat = out.with_suffix(".fat")
    subprocess.run([sys.executable, os.environ["IDF_PATH"] + "/components/fatfs/wl_fatfsgen.py", "--long_name_support",
                    "--partition_size", str(2 << 20), "--sector_size", "4096", "--output_file", fat, folder],
                   check=True, stdout=subprocess.DEVNULL)
    data = bytearray(image)
    for i in range(32):
        entry = data[0x8000 + 32 * i:0x8000 + 32 * i + 32]
        if entry[:2] != b"\xaa\x50":
            break
        offset = struct.unpack("<I", entry[4:8])[0]
        if entry[12:28].rstrip(b"\0") == b"vfs":
            data[offset:offset + (2 << 20)] = fat.read_bytes()
    out.write_bytes(data.ljust(16 << 20, b"\xff"))


class Radio:
    def __init__(self, delay, jitter, loss, seed):
        self.delay, self.jitter, self.loss = delay, jitter, loss
        self.random, self.lock = random.Random(seed), threading.Condition()
        self.queue, self.count, self.sent, self.lost, self.cut = [], 0, 0, 0, False
        self.servers = [socket.create_server(("127.0.0.1", 0)) for _ in range(2)]
        self.ports = [s.getsockname()[1] for s in self.servers]
        self.ends = [None, None]
        for i in range(2):
            threading.Thread(target=self.listen, args=(i,), daemon=True).start()
        threading.Thread(target=self.carry, daemon=True).start()

    def listen(self, i):
        try:
            self.ends[i] = self.servers[i].accept()[0]
            self.ends[i].setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            data = b""
            while chunk := self.ends[i].recv(4096):
                data += chunk
                while (at := data.find(b"\xa5")) >= 0 and len(data) >= at + 2 and len(data) >= at + data[at + 1] + 3:
                    end = at + data[at + 1] + 3
                    self.send(1 - i, data[at:end])
                    data = data[end:]
        except OSError:
            pass

    def send(self, to, packet):
        with self.lock:
            self.sent += 1
            if self.cut or self.random.random() * 100 < self.loss:
                self.lost += 1
                return
            at = time.monotonic() + (self.delay + self.random.expovariate(1) * self.jitter) / 1000
            self.count += 1
            heapq.heappush(self.queue, (at, self.count, to, packet))
            self.lock.notify()

    def carry(self):
        while True:
            with self.lock:
                while not self.queue or self.queue[0][0] > time.monotonic():
                    self.lock.wait(max(0.0002, self.queue[0][0] - time.monotonic()) if self.queue else None)
                _, _, to, packet = heapq.heappop(self.queue)
            try:
                if self.ends[to]:
                    self.ends[to].sendall(packet)
            except OSError:
                pass

    def close(self):
        for s in [*self.servers, *self.ends]:
            if s:
                s.close()


def play(image, roms, case, tmp, attempt):
    name, scene, delay, jitter, loss, cut, same, wanted = case
    radio = Radio(delay, jitter, loss, attempt)
    procs, logs = [], []
    for i in range(2):
        base = tmp / f"kit{i}-{attempt}"
        base.mkdir()
        card(base / "card", roms[0 if same else i], "game.nes", scene)
        flash(image, base / "card", base / "flash.bin")
        (base / "efuse.bin").write_bytes(bytes(1024))
        logs.append(base / "serial.log")
        procs.append(subprocess.Popen(
            ["qemu-system-xtensa", "-M", "esp32s3", "-nographic", "-no-reboot", "-m", "8M",
             "-drive", f"file={base}/flash.bin,if=mtd,format=raw",
             "-drive", f"file={base}/efuse.bin,if=none,format=raw,id=efuse",
             "-global", "driver=nvram.esp32s3.efuse,property=drive,value=efuse",
             "-serial", f"file:{logs[i]}", "-serial", f"tcp:127.0.0.1:{radio.ports[i]}"],
            stdin=subprocess.DEVNULL, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL))
    texts, started, crashed, deadline = ["", ""], None, False, time.monotonic() + (45 if not same else 150)
    while time.monotonic() < deadline and not crashed:
        time.sleep(0.5)
        texts = [log.read_text(errors="replace") if log.exists() else "" for log in logs]
        if started is None and all("LINKTEST player" in t for t in texts):
            started = time.monotonic()
        if cut and started and time.monotonic() - started > cut:
            radio.cut = True
        if all("LINKTEST over" in t or (wanted and f"LINKTEST frame {wanted} " in t) for t in texts):
            break
        crashed = any(p.poll() is not None for p in procs)
    for p in procs:
        p.kill()
        p.wait()
    radio.close()
    return texts, crashed, radio


def judge(case, texts):
    name, scene, *_, cut, same, wanted = case
    problems = []
    frames = [dict(re.findall(r"LINKTEST frame (\d+) hash (\w+)", t)) for t in texts]
    over = [re.search(r"LINKTEST over frame (\d+) reason (.*) save (\w+)", t) for t in texts]
    shared = frames[0].keys() & frames[1].keys()
    if any(frames[0][f] != frames[1][f] for f in shared):
        problems.append("the two games differ")
    if any("PANIC" in t or "Guru" in t for t in texts):
        problems.append("crash")
    if not same:
        if any("LINKTEST player" in t for t in texts):
            problems.append("linked in spite of different games")
        return problems, "not linked, as it should be"
    if sorted(re.findall(r"LINKTEST player (\d)", "".join(texts))) != ["1", "2"]:
        return ["no link"], ""
    saves = set(re.findall(r"save (\w{8})", "".join(texts)))
    if saves != {f"{zlib.crc32(SAVE):08X}"}:
        problems.append(f"the save changed: {saves}")
    if len(shared) < 5 or len(set(frames[0].values())) < 5:
        problems.append("too few frames")
    if any(t.count("LINKTEST saving gave 0") != 1 for t in texts):
        problems.append("saving was not refused")
    if wanted and any(over):
        problems.append("ended early: " + " / ".join(o.group(2) for o in over if o))
    if not wanted:
        want = {"left", "The other kit is gone."} if scene == 2 else {"The other kit is gone."}
        if not all(over) or {o.group(2) for o in over} != want:
            problems.append("wrong ending: " + " / ".join(o.group(2) if o else "none" for o in over))
    last = [re.findall(r"LINKTEST frame .*", t)[-1] for t in texts]
    return problems, "\n      ".join(last)


def main():
    image = Path(sys.argv[1]).read_bytes()
    only = sys.argv[2:]
    failed = 0
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        subprocess.run([sys.executable, HERE / "make_roms.py", tmp], check=True)
        roms = [(tmp / "split.nes").read_bytes(), (tmp / "pads.nes").read_bytes()]
        for number, case in enumerate(CASES):
            if only and str(number) not in only:
                continue
            for attempt in range(8):  # this QEMU sometimes dies by itself, also with the plain firmware
                folder = tmp / f"case{number}-{attempt}"
                folder.mkdir()
                texts, crashed, radio = play(image, roms, case, folder, attempt)
                if not crashed:
                    break
            problems, detail = judge(case, texts)
            if crashed:
                problems.append("QEMU died every time")
            failed += bool(problems)
            print(f"{'FAIL' if problems else 'ok  '}  {case[0]} (QEMU restarts: {attempt}, lost {radio.lost} of {radio.sent})")
            print("      " + "; ".join(problems) if problems else "      " + detail, flush=True)
            if problems:
                print("\n".join(t[-1500:] for t in texts))
    print(f"{failed} failed" if failed else "all passed")
    return bool(failed)


if __name__ == "__main__":
    sys.exit(main())
