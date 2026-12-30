// Finds, copies and puts back what games save. No screen in here. MIT licence, see extras/LICENCE.txt.
// Which files belong to a game: docs/lafvin/extra-apps.md, from rg_emu_get_path() of the launcher's firmware, as far as names go.
#include "saves.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <ui.h>
#include <unistd.h>

#define SAVES     CARD "/retro-go/saves"
#define BACKUPS   CARD "/retro-go/backups"
#define GAMES_MAX 2000
#define FILES_MAX 6000
#define NAMES_MAX (768 * 1024)
#define DEPTH_MAX 6
#define PATH_SIZE 400
#define STEP      (8 * 1024)
#define UNFINISHED "unfinished"

typedef struct {const char *name; uint32_t size; int next;} file_t; // name without its folder; next file of the same game, -1

game_t *games;
int game_count;
bool games_cut;
static file_t *files;
static int file_count;
static pool_t names;

static bool ends_with(const char *name, size_t length, const char *ending)
{
    const size_t size = strlen(ending);
    return length > size && strncasecmp(name + length - size, ending, size) == 0;
}

// "Game.nes-1.sav" belongs to "Game.nes". 0: the name says nothing about a game. -1: no save at all.
static int game_length(const char *name)
{
    size_t length = strlen(name);
    if (ends_with(name, length, ".new") || name[0] == '.')
        return -1; // a save that was never finished
    if (ends_with(name, length, ".bak")) // left when saving failed; at times the only good one
        length -= 4;
    const bool numbered = ends_with(name, length, ".sav") || ends_with(name, length, ".png");
    if (numbered)
        length -= 4;
    else if (ends_with(name, length, ".sram"))
        return length - 5;
    else
        return 0;
    size_t digits = length;
    while (digits && name[digits - 1] >= '0' && name[digits - 1] <= '9')
        digits--;
    // A slot has one or two digits, and a game's file name a dot before them: "R-1.nes-1", but not "Area-51"
    if (digits > 1 && digits < length && length - digits < 3 && name[digits - 1] == '-' && memchr(name, '.', digits))
        length = digits - 1;
    return length;
}

static game_t *find_game(const char *key, bool add)
{
    for (int i = 0; i < game_count; i++)
        if (strcmp(games[i].key, key) == 0)
            return &games[i];
    const char *copy = add && game_count < GAMES_MAX ? pool_copy(&names, key) : NULL;
    if (!copy)
    {
        games_cut |= add;
        return NULL;
    }
    games[game_count] = (game_t){.key = copy, .first = -1};
    return &games[game_count++];
}

static void add_file(const char *folder, const char *name, uint32_t size)
{
    char key[PATH_SIZE];
    const int length = game_length(name);
    if (length < 0 || !*folder) // nothing belongs into the top folder
        return;
    if (snprintf(key, sizeof(key), "%s/%.*s", folder, length ? length : 8, length ? name : "(folder)") >= (int)sizeof(key))
        return;
    game_t *game = find_game(key, true);
    const char *copy = game && file_count < FILES_MAX ? pool_copy(&names, name) : NULL;
    if (!copy)
    {
        games_cut = true;
        return;
    }
    files[file_count] = (file_t){copy, size, game->first};
    game->first = file_count++;
    game->files++;
    game->size += size;
}

static int backup_number(const char *name)
{
    int number = 0, used = 0;
    return sscanf(name, "backup-%d%n", &number, &used) == 1 && !name[used] && number > 0 && number < 100000 ? number : 0;
}

// folder: path below SAVES or BACKUPS, "" at the top
static void scan(const char *top, const char *folder, int depth)
{
    char path[PATH_SIZE];
    struct stat info;
    if (snprintf(path, sizeof(path), "%s%s%s", top, *folder ? "/" : "", folder) >= (int)sizeof(path))
        return;
    const bool saves = strcmp(top, SAVES) == 0;
    DIR *dir = opendir(path);
    for (struct dirent *entry; dir && (entry = readdir(dir));)
    {
        const char *name = entry->d_name;
        if (name[0] == '.' || snprintf(path, sizeof(path), "%s%s%s/%s", top, *folder ? "/" : "", folder, name) >= (int)sizeof(path) ||
            stat(path, &info) != 0)
            continue;
        if (!S_ISDIR(info.st_mode))
        {
            if (saves)
                add_file(folder, name, info.st_size);
            continue;
        }
        const int number = saves ? 0 : backup_number(name);
        if (number)
        {
            game_t *game = *folder ? find_game(folder, true) : NULL;
            if (game)
            {
                game->backups++;
                game->newest = number > game->newest ? number : game->newest;
            }
        }
        else if (depth < DEPTH_MAX && (saves || strcmp(name, UNFINISHED) != 0))
            scan(top, path + strlen(top) + 1, depth + 1);
    }
    if (dir)
        closedir(dir);
}

static int by_title(const void *a, const void *b)
{
    char x[96], y[96];
    game_title(a, x, NULL, sizeof(x));
    game_title(b, y, NULL, sizeof(y));
    const int order = strcasecmp(x, y);
    return order ? order : strcmp(((const game_t *)a)->key, ((const game_t *)b)->key);
}

bool saves_scan(void)
{
    if (!games)
        games = plat_alloc(GAMES_MAX * sizeof(game_t));
    if (!files)
        files = plat_alloc(FILES_MAX * sizeof(file_t));
    if (!names.data)
        names = (pool_t){plat_alloc(NAMES_MAX), 0, NAMES_MAX};
    if (!games || !files || !names.data)
        return false;
    names.used = 0;
    game_count = file_count = 0;
    games_cut = false;
    scan(SAVES, "", 0);
    scan(BACKUPS, "", 0);
    qsort(games, game_count, sizeof(game_t), by_title);
    return true;
}

void game_title(const game_t *game, char *title, char *system, int size)
{
    const char *name = strrchr(game->key, '/') + 1;
    const int folder = name - 1 - game->key;
    if (strcmp(name, "(folder)") == 0)
        snprintf(title, size, "%.*s", folder, game->key);
    else
    {
        const char *dot = strrchr(name, '.');
        snprintf(title, size, "%.*s", (int)(dot && dot > name && strlen(dot) < 6 ? dot - name : (int)strlen(name)), name);
    }
    if (system)
        snprintf(system, size, "%.*s", strcmp(name, "(folder)") == 0 ? 0 : (int)strcspn(game->key, "/"), game->key);
}

// ---- Copies ----

static struct {progress_t show; uint64_t done, all; int percent;} progress;

static void progress_start(progress_t show, uint64_t all)
{
    progress.show = show;
    progress.done = 0;
    progress.all = all ? all : 1;
    progress.percent = -1;
}

static void progress_add(size_t size)
{
    progress.done += size;
    const int percent = progress.done * 100 / progress.all;
    if (progress.show && percent != progress.percent)
        progress.show(progress.percent = percent);
}

static uint8_t *buffers(void)
{
    static uint8_t *memory;
    if (!memory)
        memory = plat_alloc(2 * STEP);
    return memory;
}

static bool same_files(const char *a, const char *b)
{
    uint8_t *one = buffers(), *two = one ? one + STEP : NULL;
    FILE *x = fopen(a, "rb"), *y = fopen(b, "rb");
    bool same = one && x && y;
    while (same)
    {
        const size_t have = fread(one, 1, STEP, x);
        same = fread(two, 1, STEP, y) == have && memcmp(one, two, have) == 0 && !ferror(x) && !ferror(y);
        progress_add(have);
        if (have < STEP)
            break;
    }
    if (x)
        fclose(x);
    if (y)
        fclose(y);
    return same;
}

// The copy is read back from the card, so what is reported as kept is kept
static bool copy_file(const char *from, const char *to)
{
    uint8_t *data = buffers();
    FILE *in = fopen(from, "rb"), *out = in && data ? fopen(to, "wb") : NULL;
    bool ok = out != NULL;
    while (ok)
    {
        const size_t have = fread(data, 1, STEP, in);
        ok = !ferror(in) && fwrite(data, 1, have, out) == have;
        progress_add(have);
        if (have < STEP)
            break;
    }
    if (out)
    {
        ok = fflush(out) == 0 && ok;
        ok = fsync(fileno(out)) == 0 && ok;
        ok = fclose(out) == 0 && ok;
    }
    if (in)
        fclose(in);
    if (ok)
        ok = same_files(from, to);
    if (!ok && out)
        remove(to);
    return ok;
}

static void backup_path(char *out, const game_t *game, int number)
{
    snprintf(out, PATH_SIZE, BACKUPS "/%s/backup-%03d", game->key, number);
}

static void save_folder(char *out, const game_t *game)
{
    snprintf(out, PATH_SIZE, SAVES "/%.*s", (int)(strrchr(game->key, '/') - game->key), game->key);
}

static bool join(char *out, const char *folder, const char *name)
{
    return snprintf(out, PATH_SIZE, "%s/%s", folder, name) < PATH_SIZE;
}

// Calls visit() for every file of a backup but info.txt. False when the folder can't be read or a visit() says so.
static bool each_file(const char *folder, bool (*visit)(const char *path, const char *name, uint32_t size, void *arg), void *arg)
{
    char path[PATH_SIZE];
    struct stat info;
    DIR *dir = opendir(folder);
    bool ok = dir != NULL;
    for (struct dirent *entry; ok && (entry = readdir(dir));)
        if (entry->d_name[0] != '.' && strcmp(entry->d_name, "info.txt") != 0 && join(path, folder, entry->d_name) &&
            stat(path, &info) == 0 && S_ISREG(info.st_mode))
            ok = visit(path, entry->d_name, info.st_size, arg);
    if (dir)
        closedir(dir);
    return ok;
}

static bool count_file(const char *path, const char *name, uint32_t size, void *arg)
{
    backup_t *backup = arg;
    backup->files++;
    backup->size += size;
    return true;
}

static backup_t look_at(const char *folder)
{
    backup_t backup = {0};
    char path[PATH_SIZE];
    each_file(folder, count_file, &backup);
    char *info = join(path, folder, "info.txt") && card_exists(path) ? card_load(path, NULL, 1024) : NULL;
    if (info && strncmp(info, "time=", 5) == 0)
        backup.time = atoll(info + 5);
    free(info);
    return backup;
}

static int newest_first(const void *a, const void *b)
{
    return ((const backup_t *)b)->number - ((const backup_t *)a)->number;
}

int backups_list(const game_t *game, backup_t *out, int max)
{
    char path[PATH_SIZE];
    int count = 0;
    snprintf(path, sizeof(path), BACKUPS "/%s", game->key);
    DIR *dir = opendir(path);
    for (struct dirent *entry; dir && count < max && (entry = readdir(dir));)
        if (backup_number(entry->d_name))
            out[count++].number = backup_number(entry->d_name);
    if (dir)
        closedir(dir);
    qsort(out, count, sizeof(backup_t), newest_first);
    for (int i = 0; i < count; i++)
    {
        const int number = out[i].number;
        backup_path(path, game, number);
        out[i] = look_at(path);
        out[i].number = number;
    }
    return count;
}

static bool remove_file(const char *path, const char *name, uint32_t size, void *arg)
{
    return remove(path) == 0;
}

static bool remove_backup(const char *folder)
{
    char path[PATH_SIZE];
    // FATFS and Linux both allow removing the file that readdir() has just named
    if (!each_file(folder, remove_file, NULL) || !join(path, folder, "info.txt"))
        return false;
    remove(path);
    return rmdir(folder) == 0;
}

const char *backup_delete(const game_t *game, int number)
{
    char path[PATH_SIZE];
    backup_path(path, game, number);
    return remove_backup(path) ? NULL : "The card can't be written to.";
}

static bool enough_room(uint64_t size)
{
    uint64_t total, free;
    return !plat_card_space(&total, &free) || free > size + 1024 * 1024;
}

result_t backup_make(game_t *game, progress_t show, const char **error)
{
    char from[PATH_SIZE], to[PATH_SIZE], folder[PATH_SIZE], source[PATH_SIZE];
    save_folder(source, game);
    *error = "";

    if (game->newest)
    {
        backup_path(folder, game, game->newest);
        const backup_t last = look_at(folder);
        bool same = last.files == game->files && last.size == game->size;
        progress_start(show, game->size);
        for (int i = game->first; i >= 0 && same; i = files[i].next)
            same = join(from, source, files[i].name) && join(to, folder, files[i].name) && same_files(from, to);
        if (same)
            return BACKUP_SAME;
    }

    if (!enough_room(game->size))
        return *error = "The card is full.", BACKUP_FAILED;
    // The folder gets its name only when everything is in it
    snprintf(folder, sizeof(folder), BACKUPS "/%s/" UNFINISHED, game->key);
    if (card_exists(folder) && !remove_backup(folder)) // the power went in the middle of one
        return *error = "The card can't be written to.", BACKUP_FAILED;
    bool ok = card_folders(folder);
    progress_start(show, game->size * 2ull);
    for (int i = game->first; i >= 0 && ok; i = files[i].next)
        ok = join(from, source, files[i].name) && join(to, folder, files[i].name) && copy_file(from, to);
    char info[64];
    const int size = snprintf(info, sizeof(info), "time=%lld\n", (long long)plat_time());
    ok = ok && join(to, folder, "info.txt") && card_save(to, info, size);
    if (ok)
    {
        backup_path(to, game, game->newest + 1);
        ok = rename(folder, to) == 0;
    }
    if (!ok)
    {
        remove_backup(folder);
        return *error = "A file could not be copied. The card may be full or damaged.", BACKUP_FAILED;
    }
    game->newest++;
    game->backups++;
    return BACKUP_DONE;
}

typedef struct {const char *target; bool finish;} restore_t;

static bool restore_file(const char *path, const char *name, uint32_t size, void *arg)
{
    const restore_t *restore = arg;
    char to[PATH_SIZE], beside[PATH_SIZE];
    if (!join(to, restore->target, name) || snprintf(beside, sizeof(beside), "%s.new", to) >= (int)sizeof(beside))
        return false;
    if (!restore->finish)
        return copy_file(path, beside);
    remove(to); // FAT can't rename over a file
    return rename(beside, to) == 0;
}

static bool drop_new(const char *path, const char *name, uint32_t size, void *arg)
{
    char beside[PATH_SIZE];
    if (snprintf(beside, sizeof(beside), "%s/%s.new", (const char *)arg, name) < (int)sizeof(beside))
        remove(beside);
    return true;
}

const char *backup_restore(const game_t *game, int number, progress_t show)
{
    char folder[PATH_SIZE], target[PATH_SIZE];
    backup_path(folder, game, number);
    save_folder(target, game);
    const backup_t backup = look_at(folder);
    if (!backup.files)
        return "The backup is empty or can't be read.";
    if (!enough_room(backup.size))
        return "The card is full.";
    progress_start(show, backup.size * 2ull);
    // All copies are made and compared before the first save is replaced
    restore_t restore = {target, false};
    if (!card_folders(target) || !each_file(folder, restore_file, &restore))
    {
        each_file(folder, drop_new, target);
        return "A file could not be copied. Your save is as it was.";
    }
    restore.finish = true;
    if (!each_file(folder, restore_file, &restore))
        return "Not every file could be put back. Try it again.";
    return NULL;
}
