// The page where a note is typed. MIT licence, see extras/LICENCE.txt.
#pragma once

#include "note.h"

// Starts with the cursor at *at and leaves it where it was last. False: the changes were thrown away.
bool edit_note(note_t *note, size_t *at, const char *folder);
