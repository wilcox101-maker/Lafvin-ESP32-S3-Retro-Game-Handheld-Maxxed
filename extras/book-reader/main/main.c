// Book reader: EPUB books and text files from the card's "books" folder. MIT licence, see extras/LICENCE.txt.
#include "book.h"
#include "markup.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <ui.h>

UI_FONT(book0); UI_FONT(bookb0); UI_FONT(booki0);
UI_FONT(book1); UI_FONT(bookb1); UI_FONT(booki1);
UI_FONT(book2); UI_FONT(bookb2); UI_FONT(booki2);

#define BOOKS     CARD "/books"
#define SETTINGS  APP_DATA "/book-reader.txt"
#define PLACES    APP_DATA "/book-reader"
#define FILES_MAX 1000
#define NAMES_MAX (128 * 1024)
#define PIECE     (32 * 1024) // pages are counted anew at the first paragraph behind each of these
#define PAGES_MAX 1000        // in one piece
#define LEFT      12
#define TOP       5
#define BOTTOM    219

static const ui_font_t *const fonts[3][3] = {
    {&font_book0, &font_bookb0, &font_booki0}, {&font_book1, &font_bookb1, &font_booki1}, {&font_book2, &font_bookb2, &font_booki2}};
static const int line_heights[3] = {18, 22, 27};

enum {COLOR_LOOK, COLOR_PAPER, COLOR_NIGHT, COLORS};
static struct {int size, color, dark; char last[300];} set = {1, COLOR_LOOK, COLOR_LOOK, ""}; // dark: where OPTION goes back to

typedef struct {uint32_t start; uint8_t style, no_indent;} page_t; // what holds at the first character of a page

static struct
{
    book_t *book;
    int section;
    char *text;
    size_t length;
    uint32_t piece, piece_end;
    page_t *pages;
    int page_count, page;
    char place[64];  // file with the place in this book
    bool damaged;    // a chapter could not be read
} now;

// ---- What is kept ----

static void load_settings(void)
{
    char *cfg = card_load(SETTINGS, NULL, 4096);
    set.size = cfg_int(cfg, "size", 1);
    set.color = cfg_int(cfg, "color", 0);
    if (set.size < 0 || set.size > 2)
        set.size = 1;
    if (set.color < 0 || set.color >= COLORS)
        set.color = 0;
    set.dark = cfg_int(cfg, "dark", 0) == COLOR_NIGHT ? COLOR_NIGHT : COLOR_LOOK;
    const char *last = cfg ? strstr(cfg, "last=") : NULL;
    if (last)
        snprintf(set.last, sizeof(set.last), "%.*s", (int)strcspn(last + 5, "\n"), last + 5);
    free(cfg);
}

static bool save_settings(void)
{
    char cfg[400];
    const int size = snprintf(cfg, sizeof(cfg), "size=%d\ncolor=%d\ndark=%d\nlast=%s\n", set.size, set.color, set.dark, set.last);
    return card_save(SETTINGS, cfg, size);
}

// A book's place is kept under a checksum of its path, because the path itself may be too long for a file name
static void place_path(char *out, size_t size, const char *book)
{
    uint64_t sum = 14695981039346656037u; // FNV-1a
    for (const char *c = book; *c; c++)
        sum = (sum ^ (uint8_t)*c) * 1099511628211u;
    snprintf(out, size, PLACES "/%08x%08x.txt", (unsigned)(sum >> 32), (unsigned)sum);
}

static int percent_read(void)
{
    const uint32_t *before = now.book->before, all = before[now.book->sections];
    const uint32_t start = now.page_count ? now.pages[now.page].start : 0;
    const uint32_t here = before[now.section] + (now.length ? (uint64_t)(before[now.section + 1] - before[now.section]) * start / now.length : 0);
    if (now.section == now.book->sections - 1 && now.piece_end >= now.length && now.page >= now.page_count - 1)
        return 100;
    return all ? (uint64_t)here * 100 / all : 0;
}

static bool save_place(void)
{
    char cfg[128];
    const int size = snprintf(cfg, sizeof(cfg), "section=%d\noffset=%u\npercent=%d\n", now.section, (unsigned)now.pages[now.page].start, percent_read());
    return card_save(now.place, cfg, size);
}

// ---- Pages ----

static uint16_t ink, faint, paper;

static void choose_colors(void) // lists and menus turn light with the page
{
    static const ui_colors_t light = {KIT_RGB(244, 236, 216), KIT_RGB(228, 217, 192), KIT_RGB(40, 30, 20), KIT_RGB(125, 112, 94),
                                      KIT_RGB(122, 58, 16), KIT_RGB(122, 58, 16), KIT_RGB(122, 58, 16), KIT_RGB(255, 250, 240)};
    static ui_colors_t look;
    static bool kept;
    if (!kept)
        look = ui_color;
    kept = true;
    ui_color = set.color == COLOR_PAPER ? light : look;
    if (set.color != COLOR_PAPER)
        set.dark = set.color;
    ink = set.color == COLOR_PAPER ? light.text : set.color == COLOR_NIGHT ? KIT_RGB(190, 120, 50) : ui_color.text;
    paper = set.color == COLOR_PAPER ? light.back : set.color == COLOR_NIGHT ? KIT_RGB(0, 0, 0) : ui_color.back;
    faint = set.color == COLOR_LOOK ? ui_color.dim : ui_mix(paper, ink, 8);
}

static void light_or_dark(void)
{
    set.color = set.color == COLOR_PAPER ? set.dark : COLOR_PAPER;
    choose_colors();
    save_settings();
}

// Lays out one page, and draws it if asked. *page is where it begins; becomes where the next one does.
static void one_page(page_t *page, bool draw)
{
    uint32_t at = page->start;
    int y = TOP;
    uint8_t style = page->style, no_indent = page->no_indent;
    while (at < now.piece_end)
    {
        const bool begins = at == now.piece || now.text[at - 1] == '\n';
        bool heading = now.text[at] == MARK_HEADING;
        if (!begins && !heading) // within a paragraph: which kind is it?
        {
            uint32_t first = at;
            while (first > now.piece && now.text[first - 1] != '\n')
                first--;
            heading = now.text[first] == MARK_HEADING;
        }
        if (begins)
            style = 0;
        const int size = heading && set.size < 2 ? set.size + 1 : set.size, height = line_heights[size];
        const ui_font_t *const *family = fonts[size];
        if (begins && heading && y > TOP)
        {
            if (y + height / 2 + height + 2 * line_heights[set.size] > BOTTOM) // no heading at the foot of a page
                break;
            y += height / 2;
        }
        if (y + height > BOTTOM)
            break;

        // One line: up to where it is full, then back to the last gap
        const int from = LEFT + (begins && !heading && !no_indent ? 14 : 0);
        int x = from;
        const char *in = now.text + at, *stop = now.text + now.piece_end, *line_end = NULL, *next = NULL;
        uint8_t now_style = style, end_style = style;
        bool any = false;
        while (true)
        {
            if (in >= stop || *in == '\n' || *in == MARK_BREAK)
            {
                line_end = in;
                next = in < stop ? in + 1 : in;
                end_style = now_style;
                break;
            }
            if ((uint8_t)*in < 32)
            {
                now_style = *in == MARK_BOLD ? 1 : *in == MARK_ITALIC ? 2 : *in == MARK_PLAIN ? 0 : now_style;
                in++;
                continue;
            }
            const char *before = in;
            const uint32_t code = ui_utf8(&in);
            const int width = ui_char_width(family[heading ? 1 : now_style], code);
            if (code == ' ')
                line_end = before, next = in, end_style = now_style;
            else if (x + width > KIT_WIDTH - LEFT && any)
            {
                if (!line_end)
                    line_end = next = before, end_style = now_style; // a word longer than the line
                break;
            }
            x += width;
            any = true;
            if ((code == '-' || code == 0x2010 || code == 0x2013 || code == 0x2014) && x <= KIT_WIDTH - LEFT)
                line_end = next = in, end_style = now_style;
        }
        if (draw)
        {
            x = from;
            uint8_t s = style;
            const int top = y + (height - ui_font_height(family[0])) / 2;
            for (const char *c = now.text + at; c < line_end;)
            {
                if ((uint8_t)*c < 32)
                    s = *c == MARK_BOLD ? 1 : *c == MARK_ITALIC ? 2 : *c == MARK_PLAIN ? 0 : s, c++;
                else
                {
                    const uint32_t code = ui_utf8(&c);
                    x = ui_char(family[heading ? 1 : s], x, top, ink, code);
                }
            }
        }
        const bool ended = *line_end == '\n' || next >= stop;
        style = ended ? 0 : end_style;
        at = next - now.text;
        y += height;
        if (ended)
        {
            no_indent = heading;
            if (heading)
                y += height / 4;
        }
    }
    if (at == page->start) // can't happen with lines this low, but must never hang
        at = now.piece_end;
    *page = (page_t){at, style, no_indent};
}

static uint32_t piece_from(uint32_t wanted) // the first paragraph behind it
{
    if (wanted == 0 || wanted >= now.length)
        return wanted ? now.length : 0;
    const char *end = memchr(now.text + wanted, '\n', now.length - wanted);
    return end ? end + 1 - now.text : now.length;
}

// Makes the pages of the piece that holds `offset`, and opens the page with it
static void open_at(uint32_t offset)
{
    uint32_t number = offset / PIECE;
    offset = offset >= now.length && now.length ? now.length - 1 : offset;
    while (number > 0 && piece_from(number * PIECE) > offset)
        number--;
    now.piece = piece_from(number * PIECE);
    now.piece_end = piece_from((number + 1) * PIECE);
    while (now.piece_end == now.piece && now.piece_end < now.length) // a paragraph longer than a piece
        now.piece_end = piece_from((++number + 1) * PIECE);
    page_t page = {now.piece, 0, now.piece == 0};
    now.page_count = now.page = 0;
    while (now.page_count < PAGES_MAX && (page.start < now.piece_end || !now.page_count))
    {
        if (page.start <= offset)
            now.page = now.page_count;
        now.pages[now.page_count++] = page;
        if (page.start >= now.piece_end)
            break;
        one_page(&page, false);
    }
}

static bool open_section(int section, uint32_t offset) // offset ~0: the last page
{
    size_t length = 0;
    char *text = book_section(now.book, section, &length);
    if (!text)
    {
        now.damaged = true;
        return false;
    }
    free(now.text);
    now.text = text;
    now.length = length;
    now.section = section;
    open_at(offset == ~0u ? (length ? length - 1 : 0) : offset < length ? offset : 0);
    if (offset == ~0u)
        now.page = now.page_count - 1;
    return true;
}

static bool turn(int step) // false: there are no more pages
{
    if (now.page + step >= 0 && now.page + step < now.page_count)
        now.page += step;
    else if (step > 0 && now.piece_end < now.length)
        open_at(now.piece_end);
    else if (step < 0 && now.piece > 0)
    {
        open_at(now.piece - 1);
        now.page = now.page_count - 1;
    }
    else
    {
        // Chapters without a word, a cover for one, are passed over; so are damaged ones
        for (int section = now.section + step; section >= 0 && section < now.book->sections; section += step)
            if (open_section(section, step > 0 ? 0 : ~0u) && now.length)
                return true;
        return false;
    }
    return true;
}

// The chapter this page is in, by the table of contents. -1: before the first one, or there is no table
static int chapter_here(void)
{
    const uint32_t end = now.page + 1 < now.page_count ? now.pages[now.page + 1].start : now.piece_end;
    int found = -1;
    for (int i = 0; i < now.book->chapters; i++)
        if (now.book->chapter[i].section < now.section ||
            (now.book->chapter[i].section == now.section && (now.book->chapter[i].place.offset < end || !now.length)))
            found = i;
    return found;
}

static bool open_chapter(int chapter)
{
    if (!open_section(now.book->chapter[chapter].section, 0))
        return false;
    open_at(now.book->chapter[chapter].place.offset); // known since the section was read
    return true;
}

static const char *chapter_title(void)
{
    const int chapter = chapter_here();
    return chapter < 0 ? now.book->title : now.book->chapter[chapter].title;
}

static void next_chapter(void)
{
    const int chapter = chapter_here() + 1;
    if (chapter < now.book->chapters)
        open_chapter(chapter);
    else if (!now.book->chapters)
        for (int i = now.section + 1; i < now.book->sections; i++)
            if (open_section(i, 0) && now.length)
                break;
}

static void chapter_before(void) // first to the start of this one
{
    const int chapter = chapter_here();
    const uint32_t start = now.pages[now.page].start;
    if (chapter < 0)
    {
        if (now.piece > 0 || now.page > 0 || turn(-1))
            open_at(0);
    }
    else if (now.book->chapter[chapter].section < now.section || now.book->chapter[chapter].place.offset < start || chapter == 0)
        open_chapter(chapter);
    else
        open_chapter(chapter - 1);
}

static void draw_page(void)
{
    char text[16];
    ui_box(0, 0, KIT_WIDTH, KIT_HEIGHT, paper);
    page_t page = now.pages[now.page];
    if (now.length)
        one_page(&page, true);
    else
        ui_text(ui_font, LEFT, 100, faint, "(a page without text)");
    snprintf(text, sizeof(text), "%d %%", percent_read());
    const int width = ui_width(ui_font, text), y = KIT_HEIGHT - 1 - ui_font_height(ui_font);
    ui_text(ui_font, KIT_WIDTH - LEFT - width, y, faint, text);
    ui_text_fit(ui_font, LEFT, y, KIT_WIDTH - 2 * LEFT - width - 10, faint, chapter_title());
}

// ---- Menus ----

static void chapter_row(int row, int x, int y, int width, bool marked, void *arg)
{
    ui_text_fit(ui_font, x, y, width, marked ? ui_color.mark_text : ui_color.text, now.book->chapter[row].title);
}

static bool choose_chapter(void)
{
    int row = chapter_here();
    return ui_list("Chapters", now.book->author, "A open   B back", now.book->chapters, &row, chapter_row, NULL) == KIT_A && open_chapter(row);
}

static bool go_to(void)
{
    char texts[21][8];
    const char *items[21];
    for (int i = 0; i < 21; i++)
    {
        snprintf(texts[i], sizeof(texts[i]), "%d %%", i * 5);
        items[i] = texts[i];
    }
    const int chosen = ui_menu("Go to", items, 21, percent_read() / 5);
    if (chosen < 0)
        return false;
    const uint32_t *before = now.book->before;
    if (chosen == 20)
        return open_section(now.book->sections - 1, ~0u);
    const uint32_t wanted = (uint64_t)before[now.book->sections] * chosen / 20;
    int section = 0;
    while (section + 1 < now.book->sections && before[section + 1] <= wanted)
        section++;
    if (!open_section(section, 0))
        return false;
    open_at((uint64_t)now.length * (wanted - before[section]) / (before[section + 1] - before[section] ? before[section + 1] - before[section] : 1));
    return true;
}

enum {STAY, LIBRARY, LEAVE};

static int use_menu(void)
{
    static const char *const sizes[] = {"Letters: small", "Letters: medium", "Letters: large"};
    static const char *const color_names[] = {"Colours: as the launcher", "Colours: light", "Colours: night"};
    int row = 0, step;
    while (true)
    {
        char light[24];
        snprintf(light, sizeof(light), "Light: %d %%", ui_light);
        const char *const all[] = {"Chapters", "Go to ...", sizes[set.size], color_names[set.color], light, "Close the book", "Exit"};
        const int hidden = now.book->chapters ? 0 : 1; // no list of chapters, no line for it
        row = ui_menu_set(now.book->title, all + hidden, 7 - hidden, row, (1 << 2 | 1 << 3 | 1 << 4) >> hidden, &step);
        switch (row < 0 ? -1 : row + hidden)
        {
        case 0:
            if (choose_chapter())
                return STAY;
            break;
        case 1:
            if (go_to())
                return STAY;
            break;
        case 2:
            set.size = ui_turn(set.size, 3, step);
            open_at(now.pages[now.page].start);
            break;
        case 3:
            set.color = ui_turn(set.color, COLORS, step);
            choose_colors();
            break;
        case 4:
            ui_change_light(step);
            break;
        case 5:
            return LIBRARY;
        case 6:
            return LEAVE;
        default:
            return STAY;
        }
        draw_page();
    }
}

static int menu(void)
{
    const int size = set.size, color = set.color, choice = use_menu();
    if (size != set.size || color != set.color) // once, not at every step
        save_settings();
    return choice;
}

// ---- Reading ----

static bool read_book(const char *path) // true: leave the app
{
    const char *error;
    bool leave = false, unsaved = true, warned = false, told = false;
    ui_busy("Opening the book ...", -1);
    memset(&now, 0, sizeof(now));
    now.book = book_open(path, &error);
    now.pages = now.book ? plat_alloc(PAGES_MAX * sizeof(page_t)) : NULL;
    if (!now.pages)
    {
        book_close(now.book);
        ui_tell("Can't open this book", now.book ? "Not enough memory." : error);
        return false;
    }
    place_path(now.place, sizeof(now.place), path);
    char *place = card_load(now.place, NULL, 1024);
    const int section = cfg_int(place, "section", 0), offset = cfg_int(place, "offset", 0);
    free(place);

    bool open = section >= 0 && section < now.book->sections && open_section(section, offset > 0 ? offset : 0);
    for (int i = 0; i < now.book->sections && (!open || (!now.length && section == 0 && offset == 0)); i++)
        open = open_section(i, 0) || open;
    if (!open)
        ui_tell("Can't open this book", "None of its chapters can be read. The file may be damaged.");
    else
    {
        strlcpy(set.last, path, sizeof(set.last));
        card_folders(PLACES);
        save_settings();
        choose_colors();
    }
    while (open)
    {
        draw_page();
        ui_present();
        if (now.damaged && !told)
        {
            told = true;
            ui_tell("Something is missing", "A chapter of this book can't be read and is left out. The file is damaged; copy it to the card again.");
        }
        const uint32_t keys = ui_keys(unsaved ? 1000 : -1);
        if (!keys) // the page has been open for a second: this is where the reader is
        {
            unsaved = false;
            if (!save_place() && !warned)
            {
                warned = true;
                ui_tell("Place not saved", "The card can't be written to. The book will open at the old place next time.");
            }
            continue;
        }
        if (keys & KIT_OPTION)
        {
            light_or_dark();
            continue;
        }
        unsaved = true;
        if (keys & (KIT_A | KIT_RIGHT | KIT_DOWN))
            turn(1);
        else if (keys & (KIT_LEFT | KIT_UP))
            turn(-1);
        else if (keys & KIT_START)
            next_chapter();
        else if (keys & KIT_SELECT)
            chapter_before();
        else if (keys & KIT_MENU)
        {
            const int choice = menu();
            if (choice != STAY)
            {
                leave = choice == LEAVE;
                break;
            }
        }
        else if (keys & KIT_B)
            break;
    }
    if (open)
        save_place();
    free(now.text);
    free(now.pages);
    book_close(now.book);
    memset(&now, 0, sizeof(now));
    return leave;
}

// ---- Library ----

typedef struct {char *name; bool folder; int percent;} entry_t; // percent -2: not looked up yet, -1: never opened
static struct {char path[300]; entry_t *entries; int count; bool resume, cut; pool_t names;} shelf;

static int by_name(const void *a, const void *b)
{
    const entry_t *x = a, *y = b;
    return x->folder != y->folder ? y->folder - x->folder : strcasecmp(x->name, y->name);
}

static bool is_book(const char *name)
{
    const char *dot = strrchr(name, '.');
    return dot && (strcasecmp(dot, ".epub") == 0 || strcasecmp(dot, ".txt") == 0);
}

static void scan(void)
{
    char path[600];
    struct stat info;
    shelf.names.used = 0;
    shelf.count = 0;
    shelf.cut = false;
    shelf.resume = strcmp(shelf.path, BOOKS) == 0 && set.last[0] && card_exists(set.last);
    DIR *dir = opendir(shelf.path);
    for (struct dirent *entry; dir && (entry = readdir(dir));)
    {
        const char *name = entry->d_name;
        if (name[0] == '.') // hidden, and what a Mac leaves behind
            continue;
        bool folder = entry->d_type == DT_DIR;
        if (entry->d_type == DT_UNKNOWN)
        {
            snprintf(path, sizeof(path), "%s/%s", shelf.path, name);
            folder = stat(path, &info) == 0 && S_ISDIR(info.st_mode);
        }
        if ((!folder && !is_book(name)) || strlen(shelf.path) + strlen(name) + 2 > sizeof(shelf.path))
            continue;
        if (shelf.count >= FILES_MAX || !(shelf.entries[shelf.count].name = pool_copy(&shelf.names, name)))
        {
            shelf.cut = true;
            break;
        }
        shelf.entries[shelf.count].folder = folder;
        shelf.entries[shelf.count++].percent = -2;
    }
    if (dir)
        closedir(dir);
    qsort(shelf.entries, shelf.count, sizeof(entry_t), by_name);
}

static void shelf_row(int row, int x, int y, int width, bool marked, void *arg)
{
    const uint16_t color = marked ? ui_color.mark_text : ui_color.text, weak = marked ? ui_color.mark_text : ui_color.dim;
    char text[340];
    if (shelf.resume && row == 0)
    {
        const char *name = strrchr(set.last, '/') + 1, *dot = strrchr(name, '.');
        snprintf(text, sizeof(text), "Go on: %.*s", dot ? (int)(dot - name) : 200, name);
        ui_text_fit(ui_font, x, y, width, marked ? color : ui_color.accent, text);
        return;
    }
    entry_t *entry = &shelf.entries[row - shelf.resume];
    if (entry->folder)
    {
        ui_text_fit(ui_font, x, y, width - 20, color, entry->name);
        ui_text(ui_font, x + width - 12, y, weak, "\u203A");
        return;
    }
    if (entry->percent == -2)
    {
        char place[80];
        snprintf(text, sizeof(text), "%s/%s", shelf.path, entry->name);
        place_path(place, sizeof(place), text);
        char *cfg = card_exists(place) ? card_load(place, NULL, 1024) : NULL;
        entry->percent = cfg_int(cfg, "percent", -1);
        free(cfg);
    }
    int end = x + width;
    if (entry->percent >= 0)
    {
        snprintf(text, sizeof(text), entry->percent >= 100 ? "read" : "%d %%", entry->percent);
        end -= ui_width(ui_font, text);
        ui_text(ui_font, end, y, weak, text);
        end -= 8;
    }
    snprintf(text, sizeof(text), "%.*s", (int)(strrchr(entry->name, '.') - entry->name), entry->name);
    ui_text_fit(ui_font, x, y, end - x, color, text);
}

void kit_main(void)
{
    if (!ui_init())
        return;
    shelf.entries = plat_alloc(FILES_MAX * sizeof(entry_t));
    shelf.names = (pool_t){plat_alloc(NAMES_MAX), 0, NAMES_MAX};
    if (!shelf.entries || !shelf.names.data)
        return;
    strcpy(shelf.path, BOOKS);
    ui_page("Books", NULL, "");
    if (!kit_card_ready())
    {
        ui_tell("No card", "The card can't be read. Put it in and start the app again.");
        ui_exit();
        return;
    }
    card_folders(BOOKS);
    card_folders(PLACES);
    load_settings();
    choose_colors();
    scan();

    int row = 0;
    while (true)
    {
        char path[600], right[24];
        const int rows = shelf.count + shelf.resume;
        const bool top = strcmp(shelf.path, BOOKS) == 0;
        snprintf(right, sizeof(right), shelf.cut ? "first %d" : "%d", shelf.count);
        uint32_t keys;
        if (rows)
            keys = ui_list(top ? "Books" : strrchr(shelf.path, '/') + 1, right, top ? "A open   OPTION light/dark   MENU" : "A open   B back   OPTION light/dark", rows, &row, shelf_row, NULL);
        else
        {
            ui_page(top ? "Books" : strrchr(shelf.path, '/') + 1, NULL, top ? "MENU exit" : "B back   MENU exit");
            ui_text_wrap(ui_font, 16, 60, 288, ui_color.text,
                "No books here yet.\n\nPut EPUB books or text files (.epub, .txt) into the folder \"books\" on the card. "
                "Thousands of free ones are at gutenberg.org and standardebooks.org.");
            ui_present();
            keys = ui_keys(-1);
        }
        if (keys & KIT_OPTION)
            light_or_dark();
        else if (keys & KIT_MENU)
        {
            const char *const items[] = {"Exit"};
            if (ui_menu("Book reader", items, 1, 0) == 0)
                break;
        }
        else if ((keys & KIT_B) && !top)
        {
            char left[300];
            strlcpy(left, strrchr(shelf.path, '/') + 1, sizeof(left));
            *strrchr(shelf.path, '/') = 0;
            scan();
            row = 0;
            for (int i = 0; i < shelf.count; i++)
                if (shelf.entries[i].folder && strcmp(shelf.entries[i].name, left) == 0)
                    row = i + shelf.resume;
        }
        else if ((keys & KIT_A) && rows)
        {
            if (shelf.resume && row == 0)
                strlcpy(path, set.last, sizeof(path));
            else
                snprintf(path, sizeof(path), "%s/%s", shelf.path, shelf.entries[row - shelf.resume].name);
            if (!(shelf.resume && row == 0) && shelf.entries[row - shelf.resume].folder)
            {
                strlcpy(shelf.path, path, sizeof(shelf.path));
                scan();
                row = 0;
                continue;
            }
            if (read_book(path))
                break;
            const bool resumed = shelf.resume;
            scan();
            row += shelf.resume - resumed;
        }
    }
    ui_exit();
}
