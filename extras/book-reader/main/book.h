#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "markup.h"

// A book is a row of sections: the chapters of an EPUB, or pieces of about 32 KB of a text file
typedef struct
{
    char title[96], author[64];
    int sections, chapters;
    struct {char title[64]; int section; anchor_t place;} *chapter; // the table of contents, may be empty; the offsets
                             // of a section's chapters are known once it has been read
    uint32_t *before;        // how much of the book lies before a section; one more than there are sections
    // for book.c only
    struct zip *zip;
    char path[300];
    int *file;               // of an EPUB: its chapters in the archive
    bool wrapped, windows;   // of a text file
} book_t;

book_t *book_open(const char *path, const char **error);
void book_close(book_t *book);
char *book_section(book_t *book, int section, size_t *length); // see markup.h for what is in it; free() it. NULL: can't be read
