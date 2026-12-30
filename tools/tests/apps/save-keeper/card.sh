#!/bin/bash
# Saves like those of the firmware. The names are made up.
set -e
S=$1/retro-go/saves; mkdir -p "$S"/{nes,gb,doom,upb,pico8/cdata,snes}
mkdir -p "$S/snes/Hard ones"
fill() { python3 -c 'import sys; n=int(sys.argv[2]); s=int(sys.argv[3]); open(sys.argv[1],"wb").write(bytes((i*s+i//251) & 255 for i in range(n)))' "$@"; }
fill "$S/nes/Moon Hopper.nes.sav" 24000 3; fill "$S/nes/Moon Hopper.nes-1.sav" 24000 5; fill "$S/nes/Moon Hopper.nes.png" 3000 7
fill "$S/nes/Moon Hopper.nes.sram" 8192 9; fill "$S/nes/Moon Hopper.nes-2.sav.new" 100 9
fill "$S/nes/Area-51.nes.sav" 9000 11; fill "$S/nes/Area-52.nes.sav" 9000 13
K="Kürbis & Co"; [ -z "$ASCII" ] || K="Krumpet + Co" # see qemu.sh
fill "$S/gb/$K.gb.sram" 32768 17; fill "$S/gb/$K.gb.sav.bak" 40000 19
fill "$S/snes/Hard ones/A very long name for a game that does not fit in the list at all (Europe).sfc.sav" 300000 21
fill "$S/doom/doomsav0.dsg" 50000 23; fill "$S/doom/doomsav1.dsg" 50000 25; fill "$S/upb/TABLE.txt" 200 27; fill "$S/pico8/cdata/cart.p8d.txt" 256 29
# A game whose save is gone, and a backup that the power cut short
mkdir -p "$1/retro-go/backups/gb/Lost Isle.gb/backup-004" "$1/retro-go/backups/nes/Area-51.nes/unfinished"
fill "$1/retro-go/backups/gb/Lost Isle.gb/backup-004/Lost Isle.gb.sram" 8192 31; echo "time=1798000000" > "$1/retro-go/backups/gb/Lost Isle.gb/backup-004/info.txt"
fill "$1/retro-go/backups/nes/Area-51.nes/unfinished/half.sav" 700 31
