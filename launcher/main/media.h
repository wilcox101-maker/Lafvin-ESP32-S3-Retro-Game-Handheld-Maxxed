#pragma once

#include "gui.h"

// A tab that lists the files with these extensions in a folder of the card. what: their name for people ("MP3").
// play is called with the file's place in tab->listbox.
void media_add_tab(const char *name, const char *desc, const char *root, const char *what, const char *extensions,
                   void (*play)(tab_t *tab, int index));

// Adds a first row to the tab's own folder that does something else than play. action returns the name of the file it made,
// for free(), or NULL, and sets *play_it when that should start right away.
void media_add_action(const char *tab_name, const char *label, char *(*action)(bool *play_it));

const char *media_name(const tab_t *tab, int index);
void media_title(const tab_t *tab, int index, char *out, size_t size); // the name without its extension
void media_path(const tab_t *tab, int index, char *out, size_t size);
int media_find(const tab_t *tab, int index, int direction); // next file from this place on (itself included), or -1
int media_count(const tab_t *tab, int last);                // files up to and including this place

// Fast memory if there is enough of it, or else PSRAM, or NULL. Wi-Fi, a safe connection (33 KB for one, seen on a kit) and
// the card reader need fast memory too and fail without it, so that some always stays free.
void *media_alloc_fast(size_t size);

// The players' keys. Fill in held and swallow with rg_input_read_gamepad() first, so that the key that started the player
// does nothing in it.
typedef struct
{
    uint32_t held;     // now down
    uint32_t swallow;  // keys that count for nothing until they are let go
    uint32_t pressed;  // went down just now
    uint32_t repeat;   // the same, and again and again while held
    uint32_t released; // let go just now
    bool was_held;     // the last key was held long enough to repeat
    int64_t since;     // when the last key went down
    int64_t next_repeat;
} media_keys_t;

void media_read_keys(media_keys_t *keys);
