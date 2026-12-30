// The rest of a word that has been begun. MIT licence, see extras/LICENCE.txt.
#pragma once

#include <stdbool.h>
#include <stddef.h>

// Looks at the letters in front of `at`: first for a word that is already in the text nearby, then in the word list.
bool words_suggest(const char *text, size_t length, size_t at, char *rest, size_t size);
