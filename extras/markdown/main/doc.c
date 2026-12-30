// MIT licence, see extras/LICENCE.txt.
#include "doc.h"
#include "entity.h"
#include "md4c.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

UI_FONT(book0); UI_FONT(bookb0); UI_FONT(booki0);
UI_FONT(book1); UI_FONT(bookb1); UI_FONT(booki1);
UI_FONT(book2); UI_FONT(bookb2); UI_FONT(booki2);
UI_FONT(mono);

// A file from anywhere may try to be more than the kit can hold; from here on the page is cut, and says so
#define TEXT_MAX   (1536 * 1024)
#define BLOCKS_MAX 20000
#define LINES_MAX  60000
#define TABLES_MAX 1000

#define STYLE 1     // in text: this byte, then STYLE_ZERO + the styles that hold from here on
#define CELL  2     // the next cell of a table
#define STYLE_ZERO 0x40
enum {BOLD = 1, ITALIC = 2, CODE = 4, LINK = 8, STRUCK = 16, FAINT = 32};

#define LEFT   10
#define RIGHT  (KIT_WIDTH - 10)
#define INDENT 18
#define QUOTE  10

static const ui_font_t *const fonts[3][3] = {
    {&font_book0, &font_bookb0, &font_booki0}, {&font_book1, &font_bookb1, &font_booki1}, {&font_book2, &font_bookb2, &font_booki2}};
static const int line_heights[3] = {18, 22, 27};
static int letters = 1;

// ---- From MD4C to blocks ----

typedef struct
{
    doc_t *doc;
    doc_block_t *open;  // the block that text goes to
    int quote, list;    // how deep
    struct {bool ordered, tight; uint32_t number;} lists[16];
    int marker;         // waits for the first text of its list item
    uint32_t number;
    int count[6];       // how many spans of each style are open
    int cell, head;
    bool tag, comment;  // inside an HTML tag or comment
    bool failed;
    const char *source;
    size_t length;
} reader_t;

static void *more(void *old, int *size, int most, size_t each)
{
    const int wanted = *size ? *size * 2 : 256;
    if (*size >= most)
        return NULL;
    void *new = plat_alloc((size_t)(wanted > most ? most : wanted) * each);
    if (!new)
        return NULL;
    if (old)
        memcpy(new, old, *size * each);
    free(old);
    *size = wanted > most ? most : wanted;
    return new;
}

static bool add(reader_t *in, const char *text, size_t size)
{
    doc_t *doc = in->doc;
    if (size >= doc->text_size - doc->length)
    {
        in->failed = true;
        return false;
    }
    memcpy(doc->text + doc->length, text, size);
    doc->length += size;
    return true;
}

static void add_style(reader_t *in)
{
    int style = 0;
    for (int i = 0; i < 6; i++)
        style |= in->count[i] ? 1 << i : 0;
    const char mark[2] = {STYLE, STYLE_ZERO + style};
    if (in->open)
        add(in, mark, 2);
}

static void end_block(reader_t *in)
{
    doc_t *doc = in->doc;
    if (!in->open)
        return;
    while (in->open->kind == DOC_CODE && doc->length > in->open->start && doc->text[doc->length - 1] == '\n')
        doc->length--;
    in->open->end = doc->length;
    in->open = NULL;
}

static doc_block_t *begin_block(reader_t *in, int kind, int gap)
{
    doc_t *doc = in->doc;
    end_block(in);
    if (doc->count >= doc->block_size)
    {
        doc_block_t *blocks = more(doc->blocks, &doc->block_size, BLOCKS_MAX, sizeof(doc_block_t));
        if (!blocks)
        {
            in->failed = true;
            return NULL;
        }
        doc->blocks = blocks;
    }
    doc_block_t *block = &doc->blocks[doc->count];
    if (gap < 2 && doc->count && in->list > 0 && block[-1].indent == 0) // a list begins
        gap = 2;
    *block = (doc_block_t){.start = doc->length, .end = doc->length, .source = ~0u, .kind = kind, .gap = doc->count ? gap : 0, .marker = in->marker, .number = in->number,
                           .indent = in->list > 200 ? 200 : in->list, .quote = in->quote > 200 ? 200 : in->quote};
    doc->count++;
    in->marker = MARKER_NONE;
    in->open = block;
    if (kind != DOC_RULE)
        add_style(in);
    return block;
}

// An item whose first content is another list, or that has none, still shows its own dot
static void flush_marker(reader_t *in)
{
    if (in->marker != MARKER_NONE)
        begin_block(in, DOC_TEXT, 1);
    end_block(in);
}

static int gap_here(const reader_t *in) // above a paragraph
{
    if (in->list == 0)
        return 2;
    const int at = in->list > 16 ? 15 : in->list - 1;
    return in->lists[at].tight ? 0 : 1;
}

static int enter_block(MD_BLOCKTYPE type, void *detail, void *arg)
{
    reader_t *in = arg;
    doc_t *doc = in->doc;
    doc_block_t *block;
    if (type != MD_BLOCK_DOC && type != MD_BLOCK_TH && type != MD_BLOCK_TD)
        end_block(in);
    switch (type)
    {
    case MD_BLOCK_QUOTE:
        flush_marker(in);
        in->quote++;
        break;
    case MD_BLOCK_UL:
    case MD_BLOCK_OL:
        flush_marker(in);
        if (in->list < 16)
        {
            in->lists[in->list].ordered = type == MD_BLOCK_OL;
            in->lists[in->list].tight = type == MD_BLOCK_OL ? ((MD_BLOCK_OL_DETAIL *)detail)->is_tight : ((MD_BLOCK_UL_DETAIL *)detail)->is_tight;
            in->lists[in->list].number = type == MD_BLOCK_OL ? ((MD_BLOCK_OL_DETAIL *)detail)->start : 0;
        }
        in->list++;
        break;
    case MD_BLOCK_LI:
    {
        const MD_BLOCK_LI_DETAIL *item = detail;
        flush_marker(in);
        const int at = in->list > 16 ? 15 : in->list - 1;
        in->marker = MARKER_DOT;
        in->number = 0;
        if (item->is_task)
        {
            in->marker = item->task_mark == ' ' ? MARKER_BOX : MARKER_TICKED;
            in->number = item->task_mark_offset;
        }
        else if (at >= 0 && in->lists[at].ordered)
        {
            in->marker = MARKER_NUMBER;
            in->number = in->lists[at].number++;
        }
        break;
    }
    case MD_BLOCK_HR:
        flush_marker(in);
        begin_block(in, DOC_RULE, 2);
        end_block(in);
        break;
    case MD_BLOCK_H:
        block = begin_block(in, DOC_HEADING, 3);
        if (block)
            block->level = ((MD_BLOCK_H_DETAIL *)detail)->level;
        break;
    case MD_BLOCK_CODE:
        flush_marker(in);
        begin_block(in, DOC_CODE, 2);
        break;
    case MD_BLOCK_P:
        begin_block(in, DOC_TEXT, gap_here(in));
        break;
    case MD_BLOCK_HTML:
        in->tag = in->comment = false;
        break;
    case MD_BLOCK_TABLE:
        flush_marker(in);
        if (doc->table_count >= doc->table_size)
        {
            doc_table_t *tables = more(doc->tables, &doc->table_size, TABLES_MAX, sizeof(doc_table_t));
            if (!tables)
            {
                in->failed = true;
                break;
            }
            doc->tables = tables;
        }
        doc->tables[doc->table_count++] = (doc_table_t){0};
        break;
    case MD_BLOCK_THEAD:
        in->head = 1;
        break;
    case MD_BLOCK_TBODY:
        in->head = 0;
        break;
    case MD_BLOCK_TR:
        in->cell = 0;
        block = begin_block(in, DOC_ROW, in->head ? 2 : 0);
        if (block)
        {
            block->number = doc->table_count - 1;
            block->level = in->head;
        }
        break;
    case MD_BLOCK_TH:
    case MD_BLOCK_TD:
    {
        doc_table_t *table = &doc->tables[doc->table_count - 1];
        if (in->cell >= DOC_COLUMNS) // all that are too many share the last one
            add(in, " | ", 3);
        else
        {
            if (in->cell > 0)
                add(in, (const char[]){CELL}, 1);
            table->align[in->cell] = ((MD_BLOCK_TD_DETAIL *)detail)->align;
            if (in->cell >= table->columns)
                table->columns = in->cell + 1;
        }
        in->cell++;
        break;
    }
    default:
        break;
    }
    return in->failed;
}

static int leave_block(MD_BLOCKTYPE type, void *detail, void *arg)
{
    reader_t *in = arg;
    if (type == MD_BLOCK_TH || type == MD_BLOCK_TD)
        return in->failed;
    if (type == MD_BLOCK_LI)
        flush_marker(in);
    end_block(in);
    if (type == MD_BLOCK_QUOTE)
        in->quote--;
    if (type == MD_BLOCK_UL || type == MD_BLOCK_OL)
        in->list--;
    return in->failed;
}

static int style_of(MD_SPANTYPE type)
{
    return type == MD_SPAN_STRONG ? 0 : type == MD_SPAN_EM ? 1 : type == MD_SPAN_CODE ? 2 : type == MD_SPAN_A ? 3 : type == MD_SPAN_DEL ? 4 : type == MD_SPAN_IMG ? 5 : -1;
}

static void need_block(reader_t *in) // text of a tight list comes without a paragraph
{
    if (!in->open)
        begin_block(in, DOC_TEXT, gap_here(in));
}

static int enter_span(MD_SPANTYPE type, void *detail, void *arg)
{
    reader_t *in = arg;
    const int style = style_of(type);
    need_block(in);
    if (style >= 0)
    {
        in->count[style]++;
        add_style(in);
    }
    if (type == MD_SPAN_IMG)
        add(in, "[picture: ", 10);
    return in->failed;
}

static int leave_span(MD_SPANTYPE type, void *detail, void *arg)
{
    reader_t *in = arg;
    const int style = style_of(type);
    if (type == MD_SPAN_IMG)
        add(in, "]", 1);
    if (style >= 0)
    {
        in->count[style]--;
        add_style(in);
    }
    return in->failed;
}

static void add_code_point(reader_t *in, uint32_t code)
{
    char out[4];
    int size = 1;
    if (code < 32 || code == 127 || code > 0x10FFFF || (code >= 0xD800 && code < 0xE000))
        code = 0xFFFD;
    if (code < 0x80)
        out[0] = code;
    else if (code < 0x800)
        size = 2, out[0] = 0xC0 | code >> 6;
    else if (code < 0x10000)
        size = 3, out[0] = 0xE0 | code >> 12;
    else
        size = 4, out[0] = 0xF0 | code >> 18;
    for (int i = 1; i < size; i++)
        out[i] = 0x80 | (code >> 6 * (size - 1 - i) & 0x3F);
    add(in, out, size);
}

// Control characters never get through: the ones in doc->text are ours
static void add_text(reader_t *in, const char *text, size_t size)
{
    while (size)
    {
        size_t plain = 0;
        while (plain < size && ((uint8_t)text[plain] >= 32 || text[plain] == '\n'))
            plain++;
        if (plain && !add(in, text, plain))
            return;
        text += plain;
        size -= plain;
        if (size)
        {
            if (!add(in, *text == '\t' ? "    " : " ", *text == '\t' ? 4 : 1))
                return;
            text++;
            size--;
        }
    }
}

static void add_html(reader_t *in, const char *text, size_t size) // only the words between the tags
{
    for (size_t i = 0; i < size; i++)
    {
        if (in->comment)
        {
            if (text[i] == '>' && i >= 2 && text[i - 1] == '-' && text[i - 2] == '-')
                in->comment = false;
        }
        else if (in->tag)
            in->tag = text[i] != '>';
        else if (size - i >= 4 && memcmp(text + i, "<!--", 4) == 0)
            in->comment = true;
        else if (text[i] == '<')
            in->tag = true;
        else if (in->open || (text[i] != '\n' && text[i] != ' ' && text[i] != '\t'))
        {
            need_block(in);
            add_text(in, text[i] == '\n' ? " " : text + i, 1);
        }
    }
}

static int text(MD_TEXTTYPE type, const MD_CHAR *text, MD_SIZE size, void *arg)
{
    reader_t *in = arg;
    if (type == MD_TEXT_HTML)
    {
        if (size >= 3 && text[0] == '<' && (text[1] | 32) == 'b' && (text[2] | 32) == 'r' && (size == 3 || strchr(" />", text[3])))
        {
            if (in->open && in->open->kind != DOC_ROW)
                add(in, "\n", 1);
        }
        else
            add_html(in, text, size);
        return in->failed;
    }
    need_block(in);
    if (!in->open)
        return in->failed;
    if (in->open->source == ~0u && text >= in->source && text < in->source + in->length) // md4c may hand out a copy
        in->open->source = text - in->source;
    if (type == MD_TEXT_NULLCHAR)
        add_code_point(in, 0xFFFD);
    else if (type == MD_TEXT_BR && in->open->kind != DOC_ROW)
        add(in, "\n", 1);
    else if (type == MD_TEXT_BR || type == MD_TEXT_SOFTBR)
        add(in, " ", 1);
    else if (type == MD_TEXT_ENTITY)
    {
        if (size > 2 && text[1] == '#')
        {
            const bool hex = (text[2] | 32) == 'x';
            char number[12];
            snprintf(number, sizeof(number), "%.*s", (int)size - 2 - hex, text + 2 + hex);
            add_code_point(in, strtoul(number, NULL, hex ? 16 : 10));
        }
        else
        {
            const ENTITY *entity = entity_lookup(text, size);
            if (!entity)
                add_text(in, text, size);
            else
                for (int i = 0; i < 2 && entity->codepoints[i]; i++)
                    add_code_point(in, entity->codepoints[i] == 0xA0 ? ' ' : entity->codepoints[i]);
        }
    }
    else if (type == MD_TEXT_CODE && in->open->kind != DOC_CODE && size == 1 && *text == '\n')
        add(in, " ", 1);
    else
        add_text(in, text, size);
    return in->failed;
}

bool doc_read(doc_t *doc, const char *source, size_t length)
{
    static reader_t in; // too big for the stack while MD4C is on it too
    const MD_PARSER parser = {
        .flags = MD_FLAG_TABLES | MD_FLAG_STRIKETHROUGH | MD_FLAG_TASKLISTS | MD_FLAG_PERMISSIVEAUTOLINKS | MD_FLAG_COLLAPSEWHITESPACE,
        .enter_block = enter_block, .leave_block = leave_block, .enter_span = enter_span, .leave_span = leave_span, .text = text,
    };
    memset(doc, 0, sizeof(*doc));
    memset(&in, 0, sizeof(in));
    in.doc = doc;
    in.source = source;
    in.length = length;
    doc->text_size = length * 2 + 4096 < TEXT_MAX ? length * 2 + 4096 : TEXT_MAX;
    doc->text = plat_alloc(doc->text_size);
    if (!doc->text)
        return false;
    const int result = md_parse(source, length, &parser, &in);
    if (doc->count && in.open)
        end_block(&in);
    doc->cut = result != 0;
    return result >= 0 || doc->count > 0;
}

void doc_free(doc_t *doc)
{
    free(doc->text);
    free(doc->blocks);
    free(doc->lines);
    free(doc->tables);
    memset(doc, 0, sizeof(*doc));
}

// ---- Lines ----

static const ui_font_t *font_for(int size, int style)
{
    return style & CODE ? &font_mono : fonts[size][style & BOLD ? 1 : style & ITALIC ? 2 : 0];
}

static int heading_size(int level)
{
    const int size = letters + (level == 1 ? 1 : level == 2 && letters == 0 ? 1 : 0);
    return size > 2 ? 2 : size;
}

// Where the line that begins at `at` ends (*end) and the next one begins (returned). *style goes from line to line.
static uint32_t break_line(const char *text, uint32_t at, uint32_t stop, int width, int size, int extra, uint8_t *style, uint32_t *end, bool words)
{
    int x = 0;
    uint32_t gap_end = 0, gap_next = 0;
    uint8_t gap_style = 0;
    bool any = false, gap = false;
    while (at < stop && text[at] != '\n' && text[at] != CELL)
    {
        if (text[at] == STYLE)
        {
            *style = text[at + 1] - STYLE_ZERO;
            at += 2;
            continue;
        }
        const char *in = text + at;
        const uint32_t code = ui_utf8(&in);
        const uint32_t next = in - text > stop ? stop : in - text;
        const int wide = ui_char_width(font_for(size, *style | extra), code);
        if (code == ' ' && words)
            gap = true, gap_end = at, gap_next = next, gap_style = *style;
        else if (x + wide > width && any)
        {
            *end = gap ? gap_end : at;
            if (gap)
                *style = gap_style;
            return gap ? gap_next : at;
        }
        x += wide;
        any = true;
        if (code == '-' && words && x <= width)
            gap = true, gap_end = gap_next = next, gap_style = *style;
        at = next;
    }
    *end = at;
    return at < stop && text[at] == '\n' ? at + 1 : at;
}

static bool add_line(doc_t *doc, uint32_t start, uint32_t end, int x, int y, int style)
{
    if (doc->line_count >= doc->line_size)
    {
        doc_line_t *lines = more(doc->lines, &doc->line_size, LINES_MAX, sizeof(doc_line_t));
        if (!lines)
            return false;
        doc->lines = lines;
    }
    doc->lines[doc->line_count++] = (doc_line_t){start, end, y, x, style};
    return true;
}

static int width_of(const char *text, uint32_t at, uint32_t end, int size, int style, int extra, int most)
{
    int x = 0;
    while (at < end && x < most)
    {
        if (text[at] == STYLE)
        {
            style = text[at + 1] - STYLE_ZERO;
            at += 2;
            continue;
        }
        const char *in = text + at;
        x += ui_char_width(font_for(size, style | extra), ui_utf8(&in));
        at = in - text;
    }
    return x;
}

static uint32_t cell_end(const doc_t *doc, const doc_block_t *block, uint32_t at)
{
    const char *end = memchr(doc->text + at, CELL, block->end - at);
    return end ? end - doc->text : block->end;
}

static int block_left(const doc_block_t *block)
{
    const int left = LEFT + (block->quote > 6 ? 6 : block->quote) * QUOTE + (block->indent > 7 ? 7 : block->indent) * INDENT;
    return left;
}

#define CELL_GAP 10

static void table_columns(doc_t *doc, int first, int size) // from its first row on
{
    const doc_block_t *head = &doc->blocks[first];
    doc_table_t *table = &doc->tables[head->number];
    int want[DOC_COLUMNS] = {0}, total = 0;
    const int left = block_left(head), columns = table->columns ? table->columns : 1, room = RIGHT - left - (columns - 1) * CELL_GAP;
    for (int i = first; i < doc->count && doc->blocks[i].kind == DOC_ROW && doc->blocks[i].number == head->number; i++)
    {
        const doc_block_t *row = &doc->blocks[i];
        uint32_t at = row->start;
        for (int c = 0; c < columns; c++)
        {
            const uint32_t end = cell_end(doc, row, at);
            const int wide = width_of(doc->text, at, end, size, 0, row->level ? BOLD : 0, room);
            if (wide > want[c])
                want[c] = wide;
            if (end >= row->end)
                break;
            at = end + 1;
        }
    }
    for (int c = 0; c < columns; c++)
        total += want[c];
    if (total > room) // the narrow ones keep what they need, the wide ones share the rest
    {
        int rest = room, sharing = columns;
        bool fixed[DOC_COLUMNS] = {false};
        for (bool again = true; again && sharing;)
        {
            again = false;
            const int share = rest / sharing;
            for (int c = 0; c < columns; c++)
                if (!fixed[c] && want[c] <= share)
                {
                    fixed[c] = again = true;
                    rest -= want[c];
                    sharing--;
                }
        }
        for (int c = 0; c < columns; c++)
            if (!fixed[c])
                want[c] = rest / (sharing ? sharing : 1);
    }
    table->x[0] = left;
    for (int c = 0; c < columns; c++)
        table->x[c + 1] = table->x[c] + want[c] + CELL_GAP;
}

void doc_layout(doc_t *doc, int size)
{
    int y = 6, table = -1;
    letters = size;
    doc->line_count = 0;
    for (int i = 0; i < doc->count; i++)
    {
        doc_block_t *block = &doc->blocks[i];
        const bool code = block->kind == DOC_CODE;
        const int own = block->kind == DOC_HEADING ? heading_size(block->level) : block->kind == DOC_ROW && size > 1 ? 1 : size;
        const int height = code ? ui_font_height(&font_mono) : line_heights[own], left = block_left(block);
        const int extra = block->kind == DOC_HEADING || (block->kind == DOC_ROW && block->level) ? BOLD : code ? CODE : 0;
        bool full = false;
        y += block->gap * line_heights[size] / 4;
        block->y = y;
        block->line = doc->line_count;
        uint8_t style = 0;
        uint32_t at = block->start, end = at;
        if (block->kind == DOC_RULE)
            y += 7;
        else if (block->kind == DOC_ROW)
        {
            if ((int)block->number != table)
                table_columns(doc, i, own);
            table = block->number;
            const doc_table_t *columns = &doc->tables[table];
            int lowest = y + height;
            for (int c = 0; c < columns->columns && !full; c++)
            {
                const uint32_t stop = cell_end(doc, block, at);
                const int wide = columns->x[c + 1] - columns->x[c] - CELL_GAP;
                int line_y = y + 2;
                style = 0;
                while (at < stop && !full)
                {
                    const uint8_t before = style;
                    const uint32_t next = break_line(doc->text, at, stop, wide, own, extra, &style, &end, true);
                    int x = columns->x[c];
                    if (columns->align[c] == MD_ALIGN_RIGHT || columns->align[c] == MD_ALIGN_CENTER)
                    {
                        const int spare = wide - width_of(doc->text, at, end, own, before, extra, wide);
                        x += spare > 0 ? columns->align[c] == MD_ALIGN_RIGHT ? spare : spare / 2 : 0;
                    }
                    full = !add_line(doc, at, end, x, line_y, before);
                    line_y += height;
                    at = next;
                }
                if (line_y > lowest)
                    lowest = line_y;
                if (stop >= block->end)
                    break;
                at = stop + 1;
            }
            y = lowest + 3;
        }
        else
        {
            const int inside = code ? 6 : 0;
            y += code ? 4 : 0;
            do
            {
                const uint8_t before = style;
                const uint32_t next = break_line(doc->text, at, block->end, RIGHT - left - 2 * inside, own, extra, &style, &end, !code);
                full = !add_line(doc, at, end, left + inside, y, before);
                y += height;
                at = next;
            } while (at < block->end && !full);
            y += code ? 4 : 0;
            if (block->kind == DOC_HEADING && block->level <= 2)
                y += 3;
        }
        block->height = y - block->y;
        if (full)
        {
            doc->cut = true;
            doc->count = i + 1;
        }
    }
    doc->height = y + 6;
}

// ---- Drawing ----

int doc_block_at(const doc_t *doc, int y)
{
    int low = 0, high = doc->count;
    while (low < high)
    {
        const int middle = (low + high) / 2;
        if (doc->blocks[middle].y + doc->blocks[middle].height > y)
            high = middle;
        else
            low = middle + 1;
    }
    return low;
}

static void part(int x, int y, int width, int height, int bottom, uint16_t color) // a box that ends where the footer begins
{
    if (y + height > bottom)
        height = bottom - y;
    if (height > 0 && y < bottom)
        ui_box(x, y, width, height, color);
}

static void draw_marker(const doc_block_t *block, int x, int y, int height, int bottom, bool marked, const doc_colors_t *color)
{
    const int middle = y + height / 2;
    char number[16];
    if (block->marker == MARKER_DOT)
        part(x - 12, middle - 2, 5, 5, bottom, color->accent);
    else if (block->marker == MARKER_NUMBER)
    {
        snprintf(number, sizeof(number), "%u.", (unsigned)block->number);
        const int left = x - 5 - ui_width(fonts[0][0], number), top = middle - ui_font_height(fonts[0][0]) / 2;
        ui_text(fonts[0][0], left < 1 ? 1 : left, top, color->accent, number);
    }
    else if (block->marker != MARKER_NONE)
    {
        const uint16_t edge = marked ? color->accent : color->faint;
        part(x - 17, middle - 6, 13, 13, bottom, edge);
        part(x - 16, middle - 5, 11, 11, bottom, color->paper);
        if (block->marker == MARKER_TICKED)
            part(x - 14, middle - 3, 7, 7, bottom, color->accent);
    }
}

void doc_draw(const doc_t *doc, int scroll, int bottom, int marked, const doc_colors_t *color)
{
    ui_box(0, 0, KIT_WIDTH, KIT_HEIGHT, color->paper);
    for (int i = doc_block_at(doc, scroll); i < doc->count && doc->blocks[i].y - scroll < bottom; i++)
    {
        const doc_block_t *block = &doc->blocks[i];
        const bool code = block->kind == DOC_CODE, heading = block->kind == DOC_HEADING;
        const int y = block->y - scroll, left = block_left(block);
        const int own = heading ? heading_size(block->level) : block->kind == DOC_ROW && letters > 1 ? 1 : letters;
        const int height = code ? ui_font_height(&font_mono) : line_heights[own];
        const int extra = heading || (block->kind == DOC_ROW && block->level) ? BOLD : code ? CODE : 0;
        const int above = i > 0 && doc->blocks[i - 1].quote ? block->y - doc->blocks[i - 1].y - doc->blocks[i - 1].height : 0;
        for (int q = 0; q < block->quote && q < 6; q++) // one line down the side for each quote
            part(LEFT + q * QUOTE, y - (i > 0 && q < doc->blocks[i - 1].quote ? above : 0), 3,
                 block->height + (i > 0 && q < doc->blocks[i - 1].quote ? above : 0), bottom, color->accent);
        if (i == marked)
            part(left - 19, y, RIGHT - left + 23, block->height, bottom, color->panel);
        if (code)
            part(left, y, RIGHT - left, block->height, bottom, color->panel);
        if (block->kind == DOC_RULE)
            part(left, y + 3, RIGHT - left, 1, bottom, color->faint);
        if (block->kind == DOC_ROW)
            part(left, y + block->height - 1, doc->tables[block->number].x[doc->tables[block->number].columns] - CELL_GAP - left, 1, bottom,
                 block->level ? color->accent : color->panel);
        if (heading && block->level <= 2)
            part(left, y + block->height - 2, RIGHT - left, 1, bottom, color->panel);
        draw_marker(block, left, y, height, bottom, i == marked, color);

        const int stop = i + 1 < doc->count ? doc->blocks[i + 1].line : doc->line_count;
        for (int l = block->line; l < stop; l++)
        {
            const doc_line_t *line = &doc->lines[l];
            const int top = line->y - scroll;
            if (top >= bottom && block->kind != DOC_ROW)
                break;
            if (top + height <= 0 || top >= bottom)
                continue;
            int x = line->x;
            uint8_t style = line->style;
            const int base = top + (height - ui_font_height(fonts[own][0])) / 2 + ui_font_ascent(fonts[own][0]);
            for (uint32_t at = line->start; at < line->end && x < KIT_WIDTH;)
            {
                if (doc->text[at] == STYLE)
                {
                    style = doc->text[at + 1] - STYLE_ZERO;
                    at += 2;
                    continue;
                }
                const char *in = doc->text + at;
                const uint32_t letter = ui_utf8(&in);
                const ui_font_t *font = font_for(own, style | extra);
                const uint16_t ink = heading ? color->accent : style & LINK ? color->accent : style & FAINT || block->quote ? color->faint
                                   : block->marker == MARKER_TICKED ? color->faint : color->ink;
                const int wide = ui_char_width(font, letter);
                if (style & CODE && !code)
                    part(x, top + 2, wide, height - 4, bottom, color->panel);
                ui_char(font, x, code ? top : base - ui_font_ascent(font), ink, letter);
                if (style & LINK)
                    part(x, base + 2, wide, 1, bottom, ink);
                if (style & STRUCK)
                    part(x, base - 5, wide, 1, bottom, ink);
                x += wide;
                at = in - doc->text;
            }
        }
    }
}

int doc_heading(const doc_t *doc, int block, char *out, size_t size)
{
    size_t used = 0;
    if (doc->blocks[block].kind != DOC_HEADING)
        return 0;
    for (uint32_t at = doc->blocks[block].start; at < doc->blocks[block].end && used + 5 < size;)
    {
        if (doc->text[at] == STYLE)
        {
            at += 2;
            continue;
        }
        const char *in = doc->text + at;
        ui_utf8(&in);
        const size_t length = in - doc->text - at;
        memcpy(out + used, doc->text + at, length);
        used += length;
        at += length;
    }
    out[used] = 0;
    return doc->blocks[block].level;
}
