#pragma once

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

// What the games save is in retro-go/saves/<system>/<game>.sav, -1.sav, .sram, .png. A backup is a folder with copies:
// retro-go/backups/<system>/<game>/backup-001, which can also be read on a PC.

typedef struct
{
    const char *key;     // "nes/Game.nes"; "doom/(folder)" for saves that don't carry a game's name
    int files;           // in the save now, 0: only backups are left
    uint32_t size;
    int first;           // of its files, see saves.c
    int backups, newest; // how many, and the highest number
} game_t;

typedef struct {int number, files; uint32_t size; time_t time;} backup_t;

typedef void (*progress_t)(int percent);
typedef enum {BACKUP_DONE, BACKUP_SAME, BACKUP_FAILED} result_t;

bool saves_scan(void);                                    // false: not enough memory
extern game_t *games;
extern int game_count;
extern bool games_cut;                                    // there were too many
void game_title(const game_t *game, char *title, char *system, int size); // for people

int backups_list(const game_t *game, backup_t *out, int max); // newest first
// Copies the save to a new backup, unless the newest one is the same. Every file is read back and compared.
result_t backup_make(game_t *game, progress_t progress, const char **error);
// Puts a backup's files back. NULL when all went well, otherwise the reason.
const char *backup_restore(const game_t *game, int number, progress_t progress);
const char *backup_delete(const game_t *game, int number);
