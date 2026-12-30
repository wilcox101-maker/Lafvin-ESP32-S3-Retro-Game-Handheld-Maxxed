// A note: a Markdown file from the card in memory, and how it gets back there. MIT licence, see extras/LICENCE.txt.
#pragma once

#include <ui.h>

#define NOTES     CARD "/notes"
#define NOTE_MAX  (512 * 1024)
#define PATH_SIZE 300

typedef struct
{
    char path[PATH_SIZE];   // empty: a new note that has no name yet
    char *text;             // always with a 0 behind it, lines end with \n
    size_t length, size;
    bool crlf, bom;         // how the file had it, and gets it back
    bool changed;
} note_t;

const char *note_open(note_t *note, const char *path);  // NULL, or what is wrong
bool note_new(note_t *note);
void note_close(note_t *note);
bool note_change(note_t *note, size_t at, size_t remove, const char *text, size_t length); // false: full, nothing changed
bool note_save(note_t *note, const char *folder);       // a note without a name gets one from its first words
bool note_is_name(const char *name);                    // a file this app opens
void note_repair(const char *folder);                   // finishes a save that lost its power between its last two steps

// What is typed but not saved, for the case that the power goes
void draft_save(const note_t *note);
bool draft_load(note_t *note);
bool draft_exists(void);
void draft_remove(void);
