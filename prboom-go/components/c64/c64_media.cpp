#include "c64_media.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>
#include <vector>

#include "C64.h"

static std::string game;       // inserted by c64_insert(), "" = nothing to start
static int start_frame = -1;   // frame at which c64_media_frame() has to act, -1 = nothing to do
static bool restarted = true;

static std::string extension(const std::string &path)
{
    const size_t dot = path.rfind('.');
    std::string ext = dot == std::string::npos ? "" : path.substr(dot + 1);
    for (auto &c : ext)
        c = tolower(c);
    return ext;
}

// The two chips of the first 1541 hold one half of its ROM each; the core wants one file.
static bool join_files(const std::string &a, const std::string &b, const std::string &out)
{
    std::vector<uint8_t> data(DRIVE_ROM_SIZE);
    size_t got = 0;
    for (auto &path : {a, b})
    {
        if (FILE *f = fopen(path.c_str(), "rb"))
        {
            got += fread(data.data() + got, 1, DRIVE_ROM_SIZE / 2, f);
            fclose(f);
        }
    }
    FILE *f = got == DRIVE_ROM_SIZE ? fopen(out.c_str(), "wb") : nullptr;
    if (!f)
        return false;
    const bool ok = fwrite(data.data(), 1, got, f) == got;
    return fclose(f) == 0 && ok;
}

bool c64_find_roms(const char *folder, ROMPaths &roms, std::string &missing)
{
    // By a word in the name, or by the number Commodore printed on the chip
    std::string drive_low, drive_high;
    const struct { const char *word, *number; long size; std::string *path; bool needed; } wanted[] = {
        {"kernal", "901227", KERNAL_ROM_SIZE, &roms.KernalROMPath, true},
        {"basic", "901226", BASIC_ROM_SIZE, &roms.BasicROMPath, true},
        {"char", "901225", CHAR_ROM_SIZE, &roms.CharROMPath, true},
        {"1541", "251968", DRIVE_ROM_SIZE, &roms.DriveROMPath, false},
        {"325302", "325302", DRIVE_ROM_SIZE / 2, &drive_low, false},
        {"901229", "901229", DRIVE_ROM_SIZE / 2, &drive_high, false},
    };
    if (DIR *dir = opendir(folder))
    {
        while (struct dirent *entry = readdir(dir))
        {
            std::string name = entry->d_name;
            for (auto &c : name)
                c = tolower(c);
            const std::string path = std::string(folder) + "/" + entry->d_name;
            struct stat st;
            if (name[0] == '.' || stat(path.c_str(), &st) != 0)
                continue;
            for (auto &w : wanted)
            {
                if (w.path->empty() && st.st_size == w.size
                    && (name.find(w.word) != std::string::npos || name.find(w.number) != std::string::npos))
                    *w.path = path;
            }
        }
        closedir(dir);
    }
    if (roms.DriveROMPath.empty() && !drive_low.empty() && !drive_high.empty())
    {
        const std::string joined = std::string(folder) + "/1541-joined.bin";
        if (join_files(drive_low, drive_high, joined))
            roms.DriveROMPath = joined;
    }
    missing.clear();
    for (auto &w : wanted)
    {
        if (w.needed && w.path->empty())
            missing += std::string(missing.empty() ? "" : ", ") + w.word + " (" + std::to_string(w.size) + " bytes)";
    }
    return missing.empty();
}

bool c64_insert(const std::string &path, bool true_drive, std::string &error)
{
    const std::string ext = extension(path);
    const bool disk = ext == "d64" || ext == "x64" || ext == "g64" || ext == "t64"; // the core reads a T64 as a disk
    const bool have_drive_rom = !ThePrefs.SelectedROMPaths().DriveROMPath.empty();

    ThePrefs.DrivePath[0].clear();
    ThePrefs.TapePath.clear();
    ThePrefs.CartridgePath.clear();
    ThePrefs.LoadProgram.clear();
    ThePrefs.AutoStart = !path.empty() && ext != "crt";
    ThePrefs.Emul1541Proc = have_drive_rom && (ext == "g64" || (true_drive && ext != "t64"));
    game = path;
    start_frame = -1;

    if (ext == "g64" && !have_drive_rom)
    {
        error = "G64 disks need the 1541 ROM file";
        return false;
    }
    if (disk)
        ThePrefs.DrivePath[0] = path;
    else if (ext == "tap")
        ThePrefs.TapePath = path;
    else if (ext == "crt")
        ThePrefs.CartridgePath = path;
    else if (ext == "prg")
        ThePrefs.LoadProgram = path;
    else if (!path.empty())
    {
        error = "Unknown kind of file";
        return false;
    }
    restarted = true;
    return true;
}

// The first program of a D64 (track 18 sector 1 on: the directory; type 2 = PRG; a sector starts with
// the track and sector of the next one, track 0 = last, then the sector byte is the last one used).
static std::vector<uint8_t> first_program(FILE *f)
{
    auto offset = [](int track, int sector) {
        int n = 0;
        for (int t = 1; t < track; ++t)
            n += t < 18 ? 21 : t < 25 ? 19 : t < 31 ? 18 : 17;
        return (long)(n + sector) * 256;
    };
    std::vector<uint8_t> out;
    uint8_t s[256];
    int track = 18, sector = 1, found_track = 0, found_sector = 0;
    for (int guard = 0; guard < 19 && track == 18 && !found_track; ++guard)
    {
        if (fseek(f, offset(track, sector), SEEK_SET) != 0 || fread(s, 256, 1, f) != 1)
            return out;
        for (int e = 2; e < 256 && !found_track; e += 32)
        {
            if ((s[e] & 0x8f) == 0x82)
                found_track = s[e + 1], found_sector = s[e + 2];
        }
        track = s[0], sector = s[1];
    }
    track = found_track, sector = found_sector;
    for (int guard = 0; guard < 256 && track >= 1 && track <= 40; ++guard)
    {
        if (fseek(f, offset(track, sector), SEEK_SET) != 0 || fread(s, 256, 1, f) != 1)
            break;
        track = s[0], sector = s[1];
        out.insert(out.end(), s + 2, s + (track ? 256 : sector + 1 < 2 ? 2 : sector + 1));
    }
    return out;
}

void c64_media_frame(C64 *c64, int frame)
{
    if (restarted)
    {
        restarted = false;
        // Commodore's BASIC is patched to start the game by itself, and with Commodore's KERNAL disks work.
        // With other ROMs a program file goes straight into memory once BASIC waits for a line.
        const std::string ext = extension(game);
        const bool by_hand = (ext == "prg" && !c64->BasicKnown())
            || (ext == "d64" && !(c64->BasicKnown() && (c64->KernalKnown() || ThePrefs.Emul1541Proc)));
        start_frame = by_hand ? frame + 200 : -1;
    }
    if (start_frame < 0 || frame < start_frame)
        return;
    start_frame = -1;

    std::vector<uint8_t> program;
    if (FILE *f = fopen(game.c_str(), "rb"))
    {
        if (extension(game) == "d64")
            program = first_program(f);
        else
        {
            program.resize(65538);
            program.resize(fread(program.data(), 1, program.size(), f));
        }
        fclose(f);
    }
    if (!c64->StartProgram(program.data(), program.size()))
        c64->ShowNotification("No program to start in this file");
}

void c64_restart(C64 *c64)
{
    if (extension(game) == "crt" || game.empty())
        c64->Reset(true);
    else
        c64->ResetAndAutoStart();
    restarted = true;
}

bool c64_reinsert(C64 *c64, bool true_drive, std::string &error)
{
    // c64_insert() works on ThePrefs, NewPrefs() wants to see the difference
    const Prefs before = ThePrefs;
    const bool ok = c64_insert(std::string(game), true_drive, error);
    const Prefs after = ThePrefs;
    ThePrefs = before;
    c64->NewPrefs(&after);
    ThePrefs = after;
    return ok;
}

void c64_change_disk(C64 *c64, const std::string &path)
{
    ThePrefs.AutoStart = false; // the game goes on, only the disk changes
    c64->MountDrive8(ThePrefs.Emul1541Proc, path.c_str());
}

void c64_change_tape(C64 *c64, const std::string &path)
{
    Prefs prefs = ThePrefs;
    prefs.TapePath = path;
    prefs.AutoStart = false;
    c64->NewPrefs(&prefs);
    ThePrefs = prefs;
    c64->RewindTape();
    c64->SetTapeButtons(TapeState::Play);
}

void c64_set_sid(C64 *c64, int sid_type)
{
    Prefs prefs = ThePrefs;
    prefs.SIDType = sid_type;
    prefs.AutoStart = false;
    c64->NewPrefs(&prefs);
    ThePrefs = prefs;
}

void c64_media_resumed()
{
    restarted = false;
    start_frame = -1;
}
