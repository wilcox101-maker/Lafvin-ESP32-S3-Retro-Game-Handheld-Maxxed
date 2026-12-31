// Markdown: reads and writes notes in the card's "notes" folder. MIT licence, see extras/LICENCE.txt.
#include "doc.h"
#include "edit.h"
#include "typing.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#define SETTINGS  APP_DATA "/markdown.txt"
#define FILES_MAX 1000
#define NAMES_MAX (128 * 1024)
#define BOTTOM    220

enum {COLOR_LOOK, COLOR_PAPER, COLOR_NIGHT, COLORS};
static struct {int size, color;} set = {1, COLOR_LOOK};

static const char guide[] =
    "# Welcome\n\n"
    "Notes are **Markdown** files in the folder `notes` on the card. Any computer can open them.\n\n"
    "## Reading\n\n"
    "- UP and DOWN move the page, LEFT and RIGHT turn it\n"
    "- A edits, B goes back, OPTION changes the colours\n"
    "- SELECT goes to the next box, A ticks it:\n\n"
    "- [x] Install the app\n"
    "- [ ] Tick this box\n"
    "- [ ] Write a first note\n\n"
    "## Typing\n\n"
    "The arrows move over the letter keys, A types, B deletes. MENU has six tiles instead: they lie like the arrows, "
    "B and A, and every letter is always the same two presses.\n\n"
    "| Button | Does |\n| --- | --- |\n"
    "| START | space |\n| SELECT | delete |\n| OPTION | take the grey word |\n| OPTION + arrows | move the cursor |\n"
    "| OPTION + A | Markdown shortcuts |\n| MENU | save, undo |\n\n"
    "## Markdown\n\n"
    "```\n# Heading\n**bold** _italic_\n- list\n- [ ] to-do\n> quote\n```\n";

static void load_settings(void)
{
    char *cfg = card_load(SETTINGS, NULL, 4096);
    set.size = cfg_int(cfg, "size", 1);
    set.color = cfg_int(cfg, "color", 0);
    typing_grid = cfg_int(cfg, "tiles", 0) != 1; // 1.0 had "keys" here and began with the tiles
    if (set.size < 0 || set.size > 2)
        set.size = 1;
    if (set.color < 0 || set.color >= COLORS)
        set.color = 0;
    free(cfg);
}

static void save_settings(void)
{
    char cfg[64];
    card_save(SETTINGS, cfg, snprintf(cfg, sizeof(cfg), "size=%d\ncolor=%d\ntiles=%d\n", set.size, set.color, !typing_grid));
}

// ---- Reading ----

static note_t note;
static doc_t doc;
static int scroll, box; // box: the block with the marked box, -1 for none

static doc_colors_t page_colors(void)
{
    if (set.color == COLOR_PAPER)
        return (doc_colors_t){KIT_RGB(40, 30, 20), KIT_RGB(244, 236, 216), KIT_RGB(130, 116, 98), KIT_RGB(150, 60, 20), KIT_RGB(226, 214, 188)};
    if (set.color == COLOR_NIGHT)
        return (doc_colors_t){KIT_RGB(190, 120, 50), KIT_RGB(0, 0, 0), KIT_RGB(120, 76, 32), KIT_RGB(230, 150, 60), KIT_RGB(32, 20, 8)};
    return (doc_colors_t){ui_color.text, ui_color.back, ui_color.dim, ui_color.accent, ui_mix(ui_color.back, ui_color.dim, 5)};
}

static void keep_in(void)
{
    const int most = doc.height > BOTTOM ? doc.height - BOTTOM : 0;
    scroll = scroll > most ? most : scroll < 0 ? 0 : scroll;
}

static const char *note_name(void)
{
    const char *name = strrchr(note.path, '/');
    return name ? name + 1 : "New note";
}

static bool boxes(void)
{
    for (int i = 0; i < doc.count; i++)
        if (doc.blocks[i].marker >= MARKER_BOX)
            return true;
    return false;
}

static void draw_page(void)
{
    const doc_colors_t color = page_colors();
    char right[16];
    static bool has_boxes;
    has_boxes = boxes();
    keep_in();
    doc_draw(&doc, scroll, BOTTOM, box, &color);
    if (!doc.count)
        ui_text(ui_font, 12, 60, color.faint, "Nothing written here yet. A edits.");
    ui_box(0, BOTTOM, KIT_WIDTH, KIT_HEIGHT - BOTTOM, color.panel);
    const int most = doc.height - BOTTOM, y = BOTTOM + (KIT_HEIGHT - BOTTOM - ui_font_height(ui_font)) / 2;
    snprintf(right, sizeof(right), "%d %%", most > 0 ? (int)((int64_t)scroll * 100 / most) : 100);
    const int wide = ui_width(ui_font, right);
    ui_text(ui_font, KIT_WIDTH - 8 - wide, y, color.ink, right);
    ui_text_fit(ui_font, 8, y, KIT_WIDTH - 30 - wide, color.ink,
                box >= 0 ? "A tick   SELECT next   B done" : has_boxes ? "A edit   SELECT boxes   MENU" : "A edit   B back   MENU");
}

static bool make_page(void)
{
    ui_busy("Reading ...", -1);
    doc_free(&doc);
    box = -1;
    if (!doc_read(&doc, note.text, note.length))
    {
        doc_free(&doc);
        return false;
    }
    doc_layout(&doc, set.size);
    return true;
}

static void next_box(void) // the next one that is in view or below; behind the last one the first
{
    int from = box >= 0 ? box + 1 : doc_block_at(&doc, scroll);
    for (int round = 0; round < 2; round++, from = 0)
        for (int i = from; i < doc.count; i++)
            if (doc.blocks[i].marker >= MARKER_BOX)
            {
                box = i;
                if (doc.blocks[i].y < scroll || doc.blocks[i].y + 24 > scroll + BOTTOM)
                    scroll = doc.blocks[i].y - BOTTOM / 3;
                return;
            }
}

static void tick(const char *folder)
{
    doc_block_t *block = &doc.blocks[box];
    char *mark = note.text + block->number; // MD4C gave the place of the letter between the brackets
    if (block->number >= note.length || (*mark != ' ' && *mark != 'x' && *mark != 'X'))
        return;
    const char old = *mark;
    *mark = old == ' ' ? 'x' : ' ';
    if (!note_save(&note, folder))
    {
        *mark = old;
        note.changed = false;
        ui_tell("Not saved", "The card can't be written to, or it is full.");
        return;
    }
    block->marker = block->marker == MARKER_BOX ? MARKER_TICKED : MARKER_BOX;
}

static size_t edit_from(void) // the place in the text that is on the screen
{
    if (scroll <= 0)
        return doc.height > BOTTOM ? 0 : note.length;
    for (int i = doc_block_at(&doc, scroll); i < doc.count; i++)
        if (doc.blocks[i].source != ~0u)
            return doc.blocks[i].source;
    return note.length;
}

static void show_place(size_t at)
{
    int found = -1;
    for (int i = 0; i < doc.count; i++)
        if (doc.blocks[i].source != ~0u && doc.blocks[i].source <= at)
            found = i;
    scroll = found < 0 ? 0 : doc.blocks[found].y - BOTTOM / 3;
}

typedef struct {int *block, count;} contents_t;

static void contents_row(int row, int x, int y, int width, bool marked, void *arg)
{
    const contents_t *contents = arg;
    char title[120];
    const int level = doc_heading(&doc, contents->block[row], title, sizeof(title));
    ui_text_fit(ui_font, x + (level - 1) * 10, y, width - (level - 1) * 10, marked ? ui_color.mark_text : ui_color.text, title);
}

static void choose_heading(void)
{
    contents_t contents = {plat_alloc((doc.count + 1) * sizeof(int)), 0};
    int row = 0;
    for (int i = 0; contents.block && i < doc.count; i++)
        if (doc.blocks[i].kind == DOC_HEADING)
        {
            if (doc.blocks[i].y <= scroll + 10)
                row = contents.count;
            contents.block[contents.count++] = i;
        }
    if (!contents.count)
        ui_tell("Contents", "This note has no headings.");
    else if (ui_list("Contents", NULL, "A go there   B back", contents.count, &row, contents_row, &contents) == KIT_A)
        scroll = doc.blocks[contents.block[row]].y - 4;
    free(contents.block);
}

enum {STAY, SHELF, LEAVE};

static int use_menu(void)
{
    static const char *const sizes[] = {"Letters: small", "Letters: medium", "Letters: large"};
    static const char *const color_names[] = {"Colours: as the launcher", "Colours: paper", "Colours: night"};
    int row = 0, step;
    while (true)
    {
        const char *const items[] = {"Contents", sizes[set.size], color_names[set.color], "Close the note", "Exit"};
        row = ui_menu_set(note_name(), items, 5, row, 1 << 1 | 1 << 2, &step);
        if (row == 0)
        {
            choose_heading();
            return STAY;
        }
        if (row == 1)
        {
            const int block = doc_block_at(&doc, scroll);
            const bool begin = scroll == 0;
            set.size = ui_turn(set.size, 3, step);
            doc_layout(&doc, set.size);
            scroll = begin || block >= doc.count ? 0 : doc.blocks[block].y;
        }
        else if (row == 2)
            set.color = ui_turn(set.color, COLORS, step);
        else
            return row == 3 ? SHELF : row == 4 ? LEAVE : STAY;
        draw_page();
    }
}

static int page_menu(void)
{
    const int size = set.size, color = set.color, choice = use_menu();
    if (size != set.size || color != set.color) // once, not at every step
        save_settings();
    return choice;
}

// The open note, first typed if `edit`. True: leave the app
static bool use_note(const char *folder, bool edit)
{
    int choice = STAY;
    size_t at = note.length;
    bool told = false, unread = true;
    scroll = 0;
    while (choice == STAY)
    {
        if (edit)
        {
            const bool grid = typing_grid, new = !note.path[0];
            const bool kept = edit_note(&note, &at, folder);
            if (grid != typing_grid)
                save_settings();
            if (!kept) // back to what the file has
            {
                char path[PATH_SIZE];
                strcpy(path, note.path);
                note_close(&note);
                if (new || note_open(&note, path) != NULL)
                    break;
            }
            edit = false;
            unread = true;
        }
        if (unread)
        {
            const bool first = !doc.text;
            if (!make_page())
            {
                ui_tell("Can't show this note", "Not enough memory.");
                break;
            }
            if (!first)
                show_place(at);
            unread = false;
        }
        draw_page();
        ui_present();
        if (doc.cut && !told)
        {
            told = true;
            ui_tell("Only the beginning", "This note is too much for the kit to show. The file is whole, and can be edited.");
        }
        const uint32_t keys = ui_keys(-1);
        if (keys & KIT_UP)
            scroll -= 44;
        else if (keys & KIT_DOWN)
            scroll += 44;
        else if (keys & KIT_LEFT)
            scroll -= BOTTOM - 30;
        else if (keys & KIT_RIGHT)
            scroll += BOTTOM - 30;
        else if (keys & KIT_SELECT)
            next_box();
        else if ((keys & KIT_A) && box >= 0)
            tick(folder);
        else if (keys & KIT_A)
        {
            keep_in();
            at = edit_from();
            edit = true;
        }
        else if ((keys & KIT_B) && box >= 0)
            box = -1;
        else if (keys & KIT_B)
            choice = SHELF;
        else if (keys & KIT_OPTION)
        {
            set.color = (set.color + 1) % COLORS;
            save_settings();
        }
        else if (keys & KIT_MENU)
            choice = page_menu();
    }
    doc_free(&doc);
    note_close(&note);
    return choice == LEAVE;
}

// ---- The folder ----

typedef struct {char *name; bool folder;} entry_t;
static struct {char path[PATH_SIZE]; entry_t *entries; int count; bool cut; pool_t names;} shelf;

static int by_name(const void *a, const void *b)
{
    const entry_t *x = a, *y = b;
    return x->folder != y->folder ? y->folder - x->folder : strcasecmp(x->name, y->name);
}

static void scan(void)
{
    char path[600];
    struct stat info;
    shelf.names.used = 0;
    shelf.count = 0;
    shelf.cut = false;
    note_repair(shelf.path);
    DIR *dir = opendir(shelf.path);
    for (struct dirent *entry; dir && (entry = readdir(dir));)
    {
        const char *name = entry->d_name;
        if (name[0] == '.')
            continue;
        bool folder = entry->d_type == DT_DIR;
        if (entry->d_type == DT_UNKNOWN)
        {
            snprintf(path, sizeof(path), "%s/%s", shelf.path, name);
            folder = stat(path, &info) == 0 && S_ISDIR(info.st_mode);
        }
        if ((!folder && !note_is_name(name)) || strlen(shelf.path) + strlen(name) + 2 > sizeof(shelf.path))
            continue;
        if (shelf.count >= FILES_MAX || !(shelf.entries[shelf.count].name = pool_copy(&shelf.names, name)))
        {
            shelf.cut = true;
            break;
        }
        shelf.entries[shelf.count++].folder = folder;
    }
    if (dir)
        closedir(dir);
    qsort(shelf.entries, shelf.count, sizeof(entry_t), by_name);
}

static void shelf_row(int row, int x, int y, int width, bool marked, void *arg)
{
    const uint16_t color = marked ? ui_color.mark_text : ui_color.text;
    if (row == 0)
    {
        ui_text(ui_font, x, y, marked ? color : ui_color.accent, "+ New note");
        return;
    }
    const entry_t *entry = &shelf.entries[row - 1];
    ui_text_fit(ui_font, x, y, width - 20, color, entry->name);
    if (entry->folder)
        ui_text(ui_font, x + width - 12, y, marked ? color : ui_color.dim, "\u203A");
}

static int row_of(const char *name)
{
    for (int i = 0; i < shelf.count; i++)
        if (strcmp(shelf.entries[i].name, name) == 0)
            return i + 1;
    return 0;
}

static bool open_and_use(const char *path) // true: leave the app
{
    const char *error = note_open(&note, path);
    if (error)
    {
        ui_tell("Can't open this file", error);
        return false;
    }
    return use_note(shelf.path, false);
}

static bool go_on_with_draft(void) // true: leave the app
{
    static const char *const items[] = {"Go on with it", "Ask me next time", "Throw it away"};
    if (!draft_exists())
        return false;
    ui_page("Notes", NULL, "");
    if (!draft_load(&note))
    {
        draft_remove();
        return false;
    }
    char title[80];
    snprintf(title, sizeof(title), "Not saved: %.50s", note_name());
    const int choice = ui_menu(title, items, 3, 0);
    if (choice == 0)
    {
        if (note.path[0])
            snprintf(shelf.path, sizeof(shelf.path), "%.*s", (int)(strrchr(note.path, '/') - note.path), note.path);
        return use_note(shelf.path, true);
    }
    if (choice == 2 && ui_ask("Throw it away?", "The text that wasn't saved will be gone.", "Throw it away"))
        draft_remove();
    note_close(&note);
    return false;
}

void kit_main(void)
{
    if (!ui_init())
        return;
    shelf.entries = plat_alloc(FILES_MAX * sizeof(entry_t));
    shelf.names = (pool_t){plat_alloc(NAMES_MAX), 0, NAMES_MAX};
    if (!shelf.entries || !shelf.names.data)
        return;
    strcpy(shelf.path, NOTES);
    ui_page("Notes", NULL, "");
    if (!kit_card_ready())
    {
        ui_tell("No card", "The card can't be read. Put it in and start the app again.");
        ui_exit();
        return;
    }
    if (!card_exists(NOTES) && card_folders(NOTES))
        card_save(NOTES "/welcome.md", guide, sizeof(guide) - 1);
    card_folders(APP_DATA);
    load_settings();
    bool leave = go_on_with_draft();
    scan();

    int row = shelf.count ? 1 : 0;
    while (!leave)
    {
        char path[600], right[24];
        const bool main_folder = strcmp(shelf.path, NOTES) == 0;
        snprintf(right, sizeof(right), shelf.cut ? "first %d" : "%d", shelf.count);
        const uint32_t keys = ui_list(main_folder ? "Notes" : strrchr(shelf.path, '/') + 1, right,
                                      main_folder ? "A open   SELECT delete   MENU exit" : "A open   B back   SELECT delete   MENU", shelf.count + 1, &row, shelf_row, NULL);
        entry_t *entry = row > 0 ? &shelf.entries[row - 1] : NULL;
        if (entry)
            snprintf(path, sizeof(path), "%s/%s", shelf.path, entry->name);
        if (keys & KIT_MENU)
        {
            static const char *const items[] = {"Exit"};
            leave = ui_menu("Markdown", items, 1, 0) == 0;
        }
        else if ((keys & KIT_B) && !main_folder)
        {
            char left[PATH_SIZE];
            strlcpy(left, strrchr(shelf.path, '/') + 1, sizeof(left));
            *strrchr(shelf.path, '/') = 0;
            scan();
            row = row_of(left);
        }
        else if ((keys & KIT_SELECT) && entry && !entry->folder)
        {
            char text[400];
            snprintf(text, sizeof(text), "%s will be gone for good.", entry->name);
            if (ui_ask("Delete this note?", text, "Delete"))
            {
                if (remove(path) != 0)
                    ui_tell("Not deleted", "The card can't be written to.");
                else
                {
                    strcat(path, ".new"); // else a leftover would bring it back
                    remove(path);
                }
                scan();
            }
        }
        else if ((keys & KIT_A) && !entry)
        {
            if (!note_new(&note))
                ui_tell("New note", "Not enough memory.");
            else
                leave = use_note(shelf.path, true);
            scan();
        }
        else if (keys & KIT_A)
        {
            if (entry->folder)
            {
                strlcpy(shelf.path, path, sizeof(shelf.path));
                scan();
                row = shelf.count ? 1 : 0;
                continue;
            }
            char name[PATH_SIZE];
            strlcpy(name, entry->name, sizeof(name));
            leave = open_and_use(path);
            scan();
            row = row_of(name);
        }
    }
    ui_exit();
}
