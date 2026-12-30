// A Markdown text made ready for the screen: MD4C reads it, this keeps blocks of text with styles in it, breaks them
// into lines and draws the part that is in view. MIT licence, see extras/LICENCE.txt.
#pragma once

#include <ui.h>

enum {DOC_TEXT, DOC_HEADING, DOC_CODE, DOC_RULE, DOC_ROW};
enum {MARKER_NONE, MARKER_DOT, MARKER_NUMBER, MARKER_BOX, MARKER_TICKED};
#define DOC_COLUMNS 12

typedef struct
{
    uint32_t start, end;    // in text
    uint32_t number;        // of a list item; for a box where its mark is in the source; for a row its table
    uint32_t source;        // where its first words are in the source
    int y, height, line;    // on the page, and its first line
    uint8_t kind, level;    // level of a heading; 1 for the head of a table
    uint8_t indent, quote;  // how deep in lists and in quotes
    uint8_t marker, gap;    // the dot, number or box in front; space above, in quarters of a line
} doc_block_t;

typedef struct {uint32_t start, end; int y; int16_t x; uint8_t style;} doc_line_t;
typedef struct {uint8_t columns, align[DOC_COLUMNS]; int16_t x[DOC_COLUMNS + 1];} doc_table_t;

typedef struct
{
    char *text;             // UTF-8, with two bytes for every change of style
    doc_block_t *blocks;
    doc_line_t *lines;
    doc_table_t *tables;
    size_t length, text_size;
    int count, block_size, line_count, line_size, table_count, table_size;
    int height;             // of the whole page
    bool cut;               // too much for the memory: what is there is only the beginning
} doc_t;

typedef struct {uint16_t ink, paper, faint, accent, panel;} doc_colors_t;

bool doc_read(doc_t *doc, const char *source, size_t length); // false: not enough memory
void doc_layout(doc_t *doc, int size); // letters 0 small to 2 large
void doc_draw(const doc_t *doc, int scroll, int bottom, int marked, const doc_colors_t *color); // marked: a block, or -1
int doc_block_at(const doc_t *doc, int y); // the first block that ends below y, or count
int doc_heading(const doc_t *doc, int block, char *out, size_t size); // its words without styles; returns the level
void doc_free(doc_t *doc);
