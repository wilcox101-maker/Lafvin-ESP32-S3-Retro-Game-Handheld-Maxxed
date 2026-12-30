#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

// The text of a chapter, as the pages are made from: UTF-8, one line for each paragraph, and these marks in it
#define MARK_PLAIN   '\1'
#define MARK_BOLD    '\2'
#define MARK_ITALIC  '\3'
#define MARK_HEADING '\4' // first in a paragraph: bold, with room above
#define MARK_BREAK   '\5' // a new line in the same paragraph

// A place in a chapter that a table of contents points to: <h2 id="...">
typedef struct {char id[48]; uint32_t offset;} anchor_t;

// An EPUB chapter (XHTML) becomes text, in the same memory. Returns the length. Fills in where each anchor ended up.
size_t markup_to_text(char *text, size_t length, anchor_t *const *anchors, int count);

// A plain text file: joins lines that were broken at a fixed width, drops empty ones. In the same memory.
size_t plain_to_text(char *text, size_t length, bool joined);
bool plain_is_wrapped(const char *text, size_t length); // most lines end between 40 and 100 characters

// Windows-1252, the usual thing when a text file isn't UTF-8. `out` needs three times the length.
bool is_utf8(const char *text, size_t length, bool cut); // cut: the last character may be incomplete
size_t windows_to_utf8(const char *in, size_t length, char *out);

// Simple XML, for a book's lists. Finds the next <name ...>, or <prefix:name ...>, at or behind *at; *at moves behind it.
bool xml_next(const char **at, const char *name, const char **tag);
bool xml_attribute(const char *tag, const char *name, char *out, size_t size); // unescaped; false when missing or too long
void xml_text(const char *at, char *out, size_t size); // the text up to the next end tag, without inner tags
