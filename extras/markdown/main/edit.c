// MIT licence, see extras/LICENCE.txt.
#include "edit.h"
#include "typing.h"
#include "words.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LEFT      8
#define WIDTH     (KIT_WIDTH - 2 * LEFT)
#define TOP       21
#define UNDO_SIZE (64 * 1024)
#define DRAFT_MS  3000

static note_t *note;
static size_t at, top;      // the cursor, and the first line on the screen
#define KEPT 2000
static size_t kept_row;     // see row_start()
static int goal = -1;       // the x that up and down keep to
static unsigned changes;    // counted, to know when the draft is old
static bool full, space_taken; // the space behind the last word came with a suggestion

// ---- Changes, and back again. Newest last: the bytes that were there, then this ----

typedef struct {uint32_t at, removed, added, cursor;} step_t;
static char *undo;
static size_t undo_used;

static bool change(size_t where, size_t remove, const char *text, size_t length)
{
    step_t step = {where, remove, length, at};
    if (where < kept_row + KEPT / 2)
        kept_row = 0;
    const size_t needed = remove + sizeof(step);
    if (needed <= UNDO_SIZE)
    {
        step_t before;
        if (undo_used >= sizeof(before))
            memcpy(&before, undo + undo_used - sizeof(before), sizeof(before));
        // Letters typed one behind the other are one step, up to the end of a word
        if (undo_used && !remove && length == 1 && !before.removed && before.at + before.added == where && *text != ' ' && *text != '\n' && before.added < 200)
        {
            if (!note_change(note, where, remove, text, length))
                return false;
            changes++;
            before.added++;
            memcpy(undo + undo_used - sizeof(before), &before, sizeof(before));
            return true;
        }
        while (undo_used + needed > UNDO_SIZE) // the oldest half goes; steps are found from the end, so walk there
        {
            size_t from = undo_used;
            while (from > undo_used / 2)
            {
                memcpy(&before, undo + from - sizeof(before), sizeof(before));
                from -= sizeof(before) + before.removed;
            }
            if (from == 0)
                from = undo_used;
            memmove(undo, undo + from, undo_used - from);
            undo_used -= from;
        }
    }
    else
        undo_used = 0; // too much to keep, and what was before it no longer fits
    if (needed <= UNDO_SIZE && where <= note->length && remove <= note->length - where)
    {
        memcpy(undo + undo_used, note->text + where, remove);
        memcpy(undo + undo_used + remove, &step, sizeof(step));
    }
    if (!note_change(note, where, remove, text, length))
        return false;
    changes++;
    if (needed <= UNDO_SIZE)
        undo_used += needed;
    return true;
}

static void undo_last(void)
{
    step_t step;
    if (!undo_used)
    {
        ui_tell("Undo", "There is nothing left to undo.");
        return;
    }
    memcpy(&step, undo + undo_used - sizeof(step), sizeof(step));
    undo_used -= sizeof(step) + step.removed;
    kept_row = 0;
    if (note_change(note, step.at, step.added, undo + undo_used, step.removed))
    {
        at = step.cursor <= note->length ? step.cursor : note->length;
        changes++;
    }
}

static void put(size_t where, size_t remove, const char *text, size_t cursor) // cursor: counted from `where`
{
    if (change(where, remove, text, strlen(text)))
        at = where + cursor;
    else
        full = true;
}

// ---- Letters and lines ----

static size_t after(size_t i)
{
    const char *next = note->text + i;
    if (i >= note->length)
        return note->length;
    ui_utf8(&next);
    return next - note->text;
}

static size_t before(size_t i)
{
    for (int back = 4; back > 1; back--)
        if (i >= (size_t)back && after(i - back) == i)
            return i - back;
    return i ? i - 1 : 0;
}

static int width_at(size_t i, size_t *next)
{
    const char *c = note->text + i;
    const uint32_t code = ui_utf8(&c);
    *next = c - note->text;
    return code == '\t' ? 16 : code == '\r' ? 0 : ui_char_width(ui_font, code);
}

static size_t line_start(size_t i)
{
    while (i > 0 && note->text[i - 1] != '\n')
        i--;
    return i;
}

static size_t line_end(size_t i)
{
    const char *end = memchr(note->text + i, '\n', note->length - i);
    return end ? (size_t)(end - note->text) : note->length;
}

// One line as it is on the screen: returns where the next one begins, note->length + 1 when there is none
static size_t next_row(size_t start, size_t *end)
{
    size_t i = start, gap = 0;
    int x = 0;
    while (i < note->length && note->text[i] != '\n')
    {
        size_t next;
        const int wide = width_at(i, &next);
        if (x + wide > WIDTH && i > start && note->text[i] != ' ')
        {
            *end = gap > start ? gap : i;
            return *end;
        }
        x += wide;
        if (note->text[i] == ' ')
            gap = next;
        i = next;
    }
    *end = i;
    return i < note->length ? i + 1 : note->length + 1;
}

// Of the row that holds i. Rows are found from the start of the line. Where a whole file is one line that takes a while, so
// a row a good way in front of the last one asked for is kept: far enough that typing there can't move it.
static size_t row_start(size_t i)
{
    const size_t line = line_start(i);
    size_t row = kept_row <= i && kept_row > line ? kept_row : line, end;
    while (true)
    {
        const size_t next = next_row(row, &end);
        if (next > i || next > note->length)
            return row;
        row = next;
        if (row + KEPT < i)
            kept_row = row;
    }
}

static int x_of(size_t row, size_t i)
{
    int x = 0;
    while (row < i)
        x += width_at(row, &row);
    return x;
}

static size_t at_x(size_t row, int x)
{
    size_t end, next;
    const size_t follows = next_row(row, &end);
    if (follows == end && end > row && end <= note->length) // broken within a line: behind its last letter is the next row
        end = before(end);
    for (int here = 0; row < end; row = next)
    {
        const int wide = width_at(row, &next);
        if (here + wide / 2 >= x)
            break;
        here += wide;
    }
    return row;
}

static void up_or_down(bool up)
{
    size_t row = row_start(at), end;
    if (goal < 0)
        goal = x_of(row, at);
    if (up)
        at = row ? at_x(row_start(row - 1), goal) : 0;
    else
    {
        const size_t next = next_row(row, &end);
        at = next > note->length ? note->length : at_x(next, goal);
    }
}

static bool is_space(char c)
{
    return c == ' ' || c == '\n' || c == '\t' || c == '\r';
}

static size_t word_left(size_t i)
{
    while (i > 0 && is_space(note->text[i - 1]))
        i--;
    while (i > 0 && !is_space(note->text[i - 1]))
        i--;
    return i;
}

static bool capital_here(void) // at the start of a sentence, a heading or a list item
{
    size_t i = line_start(at);
    while (i < at)
    {
        if (note->text[i] == '[' && at - i >= 3 && note->text[i + 2] == ']')
            i += 3;
        else if (strchr(" #>*+-.", note->text[i]) || (note->text[i] >= '0' && note->text[i] <= '9'))
            i++;
        else
            break;
    }
    return i >= at || (at >= 3 && note->text[at - 1] == ' ' && strchr(".!?", note->text[at - 2]) && !strchr(".!? ", note->text[at - 3]));
}

// typing_next() watches the buttons by itself. ui_menu() must not take one that is still held for a new one, nor miss one
// that it last saw held before the typing began.
static void to_menu(void)
{
    ui_release();
    ui_keys(0); // twice, because it believes only what it has seen twice
    ui_keys(0);
}

// ---- Markdown ----

typedef struct {size_t start, text; int number; char bullet; bool box, quote;} front_t; // what a line begins with

static front_t front_of(size_t i)
{
    front_t front = {.start = line_start(i), .number = -1};
    const char *line = note->text + front.start, *c = line;
    while (*c == ' ')
        c++;
    const char *digits = c;
    while (*digits >= '0' && *digits <= '9' && digits - c < 6)
        digits++;
    if (*c == '>' && c[1] == ' ')
        front.quote = true, c += 2;
    else if (*c && strchr("-*+", *c) && c[1] == ' ')
    {
        front.bullet = *c;
        c += 2;
        if (c[0] == '[' && c[1] && strchr(" xX", c[1]) && c[2] == ']' && c[3] == ' ')
            front.box = true, c += 4;
    }
    else if (digits > c && *digits == '.' && digits[1] == ' ')
        front.number = atoi(c), c = digits + 2;
    front.text = c - note->text;
    return front;
}

static size_t spaces_at(size_t start)
{
    return strspn(note->text + start, " ");
}

static void enter(void)
{
    const front_t front = front_of(at);
    const size_t spaces = spaces_at(front.start);
    if (at < front.text || (!front.bullet && !front.quote && front.number < 0))
        put(at, 0, "\n", 1);
    else if (front.text == at && line_end(at) == at) // an empty item ends the list
        put(front.start, at - front.start, "\n", 1); // the empty line keeps what follows out of the last item
    else
    {
        char text[80];
        const int indent = spaces > 40 ? 40 : spaces;
        if (front.number >= 0)
            snprintf(text, sizeof(text), "\n%*s%d. ", indent, "", front.number + 1);
        else
            snprintf(text, sizeof(text), "\n%*s%c %s", indent, "", front.quote ? '>' : front.bullet, front.box ? "[ ] " : "");
        put(at, 0, text, strlen(text));
    }
}

static void begin_line(const char *with) // in place of the list mark that is there; the same one again takes it away
{
    const front_t front = front_of(at);
    const size_t mark = front.start + spaces_at(front.start), old = front.text > mark ? front.text - mark : 0;
    const size_t behind = at > front.text ? at - front.text : 0;
    const bool same = old == strlen(with) && memcmp(note->text + mark, with, old) == 0;
    with = same ? "" : with;
    put(mark, old, with, strlen(with) + behind);
}

static void todo(void) // a box, ticked, and gone again
{
    const front_t front = front_of(at);
    const size_t mark = front.start + spaces_at(front.start);
    if (!front.box)
        begin_line("- [ ] ");
    else if (note->text[mark + 3] == ' ')
    {
        const size_t cursor = at;
        put(mark + 3, 1, "x", 1);
        at = cursor;
    }
    else
        put(mark, front.text - mark, "", at > front.text ? at - front.text : 0);
}

static void heading(void) // one to three, then none
{
    const size_t start = line_start(at), cursor = at - start;
    const size_t signs = strspn(note->text + start, "#");
    if (signs == 0)
        put(start, 0, "# ", cursor + 2);
    else if (signs < 3)
        put(start, 0, "#", cursor + 1);
    else
    {
        const size_t gone = signs + (note->text[start + signs] == ' ');
        put(start, gone, "", cursor > gone ? cursor - gone : 0);
    }
}

static void word_here(size_t *start, size_t *end)
{
    *start = *end = at;
    while (*start > 0 && !is_space(note->text[*start - 1]))
        --*start;
    while (*end < note->length && !is_space(note->text[*end]))
        ++*end;
    while (*end > *start && strchr(".,;:!?", note->text[*end - 1]))
        --*end;
}

static void around(const char *left, const char *right, size_t inside) // the word at the cursor, or nothing yet
{
    size_t start, end;
    const size_t l = strlen(left), r = strlen(right);
    word_here(&start, &end);
    const size_t length = end - start;
    if (length > 400)
        return;
    char text[440];
    if (length >= l + r && l && memcmp(note->text + start, left, l) == 0 && memcmp(note->text + end - r, right, r) == 0) // already: take it away
    {
        snprintf(text, sizeof(text), "%.*s", (int)(length - l - r), note->text + start + l);
        put(start, length, text, strlen(text));
        return;
    }
    snprintf(text, sizeof(text), "%s%.*s%s", left, (int)length, note->text + start, right);
    put(start, length, text, inside ? l + length + inside : length ? strlen(text) : l);
}

static void own_line(const char *text, size_t cursor)
{
    char all[120];
    const bool fresh = at == line_start(at);
    snprintf(all, sizeof(all), "%s%s", fresh ? "" : "\n", text);
    put(at, 0, all, cursor + !fresh);
}

static void more_shortcuts(void)
{
    static const char *const items[] = {"Numbered list", "Quote", "Code", "Code block", "Strike through", "Link", "Table", "Line across", "Today's date",
                                        "Further in", "Further out"};
    const size_t start = line_start(at);
    char date[24];
    const time_t now = plat_time();
    const size_t spaces = spaces_at(start) > 4 ? 4 : spaces_at(start);
    to_menu();
    switch (ui_menu("Markdown", items, 11, 0))
    {
    case 0: begin_line("1. "); break;
    case 1: begin_line("> "); break;
    case 2: around("`", "`", 0); break;
    case 3: own_line("```\n\n```\n", 4); break;
    case 4: around("~~", "~~", 0); break;
    case 5: around("[", "](https://)", 10); break;
    case 6: own_line("\n| One | Two |\n| --- | --- |\n|  |  |\n", 31); break;
    case 7: own_line("\n---\n", 5); break;
    case 8:
        strftime(date, sizeof(date), "%Y-%m-%d", localtime(&now));
        put(at, 0, date, strlen(date));
        break;
    case 9: put(start, 0, "    ", at - start + 4); break; // four are enough for every kind of list
    case 10: put(start, spaces, "", at - start > spaces ? at - start - spaces : 0); break;
    }
}

// ---- The page ----

static void follow(int rows) // keeps the cursor on the screen
{
    size_t row = row_start(at), end;
    top = top > note->length ? row : row_start(top);
    if (row < top)
        top = row;
    size_t here = top;
    int count = 0;
    while (here < row && count < rows * 4)
    {
        here = next_row(here, &end);
        count++;
    }
    if (here < row) // far away: put the cursor's row in the middle
    {
        top = row;
        for (int i = 0; i < rows / 2 && top > 0; i++)
            top = row_start(top - 1);
    }
    else
        for (; count >= rows; count--)
            top = next_row(top, &end);
}

static void draw(bool capital, const char *rest)
{
    const int height = ui_font_height(ui_font), rows = (typing_top() - TOP) / height;
    const char *name = strrchr(note->path, '/');
    char ghost[48] = "";
    follow(rows);
    ui_box(0, 0, KIT_WIDTH, KIT_HEIGHT, ui_color.back);
    const char *state = full ? "The note is full" : note->changed ? "not saved yet" : note->path[0] ? "saved" : "";
    const int right = KIT_WIDTH - LEFT - ui_width(ui_font, state);
    ui_text(ui_font, right, 0, full ? ui_color.accent : ui_color.dim, state);
    ui_text_fit(ui_font, LEFT, 0, right - LEFT - 8, ui_color.dim, name ? name + 1 : "New note");
    ui_box(0, TOP - 2, KIT_WIDTH, 1, ui_color.panel);
    size_t row = top, end;
    for (int r = 0; r < rows && row <= note->length; r++)
    {
        const size_t next = next_row(row, &end);
        const size_t start = line_start(row);
        const front_t front = front_of(row);
        const bool heading = note->text[start] == '#';
        const int y = TOP + r * height;
        int x = LEFT;
        for (size_t i = row; i <= end;)
        {
            if (i == at && (i < end || next != end)) // where a row was broken, the cursor is at the start of the next one
            {
                ui_box(x - 1, y + 1, 2, height - 2, ui_color.accent);
                if (rest && (at == note->length || note->text[at] == '\n'))
                {
                    snprintf(ghost, sizeof(ghost), "%s", rest);
                    ui_text(ui_font, x + 2, y, ui_color.dim, ghost);
                }
            }
            if (i >= end)
                break;
            const char *c = note->text + i;
            const uint32_t code = ui_utf8(&c);
            const bool sign = i < front.text || strchr("*_`~|", note->text[i]);
            size_t after_it;
            const int wide = width_at(i, &after_it);
            if (code != '\t' && code != '\r')
                ui_char(ui_font, x, y, heading ? ui_color.title : sign ? ui_color.accent : ui_color.text, code);
            x += wide;
            i = after_it;
        }
        row = next;
    }
    typing_draw(capital);
}

// ---- Typing ----

static void type(int c)
{
    const char text[2] = {c, 0};
    if (c == '\n')
        enter();
    else if (space_taken && strchr(".,;:!?)", c) && at > 0 && note->text[at - 1] == ' ')
        put(at - 1, 1, text, 1);
    else
        put(at, 0, text, 1);
}

static bool menu(const char *folder, bool *thrown) // true: leave
{
    int row = 0, step;
    to_menu();
    while (true)
    {
        const char *const items[] = {"Save and read", "Undo", typing_grid ? "Typing: letter keys" : "Typing: six tiles", "Go to the start", "Go to the end",
                                     "Throw the changes away"};
        row = ui_menu_set("Editing", items, 6, row, 1 << 2, &step);
        switch (row)
        {
        case 0:
            if (note->changed || !note->path[0])
            {
                ui_busy("Saving ...", -1);
                if (note->length || note->path[0])
                {
                    if (!note_save(note, folder))
                    {
                        ui_tell("Not saved", "The card can't be written to, or it is full. Your text is still here, and the file is as it was.");
                        return false;
                    }
                }
                else
                    *thrown = true; // nothing was typed: no file for it
            }
            draft_remove();
            return true;
        case 1:
            undo_last();
            return false;
        case 2:
            typing_grid = !typing_grid;
            draw(capital_here(), NULL);
            break;
        case 3:
            at = 0;
            return false;
        case 4:
            at = note->length;
            return false;
        case 5:
            if (!note->changed || ui_ask("Throw the changes away?", "What you typed since the last save will be gone.", "Throw them away"))
            {
                draft_remove();
                *thrown = true;
                return true;
            }
            return false;
        default:
            return false;
        }
    }
}

bool edit_note(note_t *edited, size_t *cursor, const char *folder)
{
    bool thrown = false, leave = false, undrafted = false;
    unsigned drafted = changes;
    char rest[40];
    note = edited;
    at = *cursor > note->length ? note->length : *cursor;
    at = at ? after(before(at)) : 0; // never within a letter
    top = kept_row = 0;
    goal = -1;
    full = space_taken = false;
    undo_used = 0;
    undo = plat_alloc(UNDO_SIZE);
    if (!undo)
    {
        ui_tell("Can't edit", "Not enough memory.");
        return true;
    }
    typing_reset();
    bool look = true;
    while (!leave)
    {
        const bool capital = capital_here(), suggested = words_suggest(note->text, note->length, at, rest, sizeof(rest));
        if (look)
        {
            draw(capital, suggested ? rest : NULL);
            ui_present();
        }
        look = true;
        const int typed = typing_next(undrafted ? DRAFT_MS : 60000, capital);
        bool vertical = false, took = false;
        if (typed == TYPED_NOTHING)
        {
            look = false;
            if (undrafted)
                draft_save(note);
            drafted = changes;
            undrafted = false;
            continue;
        }
        if (typed != TYPED_LOOK)
            full = false;
        switch (typed)
        {
        case TYPED_LOOK: continue;
        case TYPED_BACK:
            if (at)
                put(before(at), at - before(at), "", 0);
            break;
        case TYPED_BACK_WORD:
            put(word_left(at), at - word_left(at), "", 0);
            break;
        case TYPED_TAKE:
            if (suggested)
            {
                const bool gap = at < note->length && note->text[at] == ' ';
                char all[sizeof(rest) + 1];
                snprintf(all, sizeof(all), "%s%s", rest, gap ? "" : " ");
                put(at, 0, all, strlen(all));
                took = !gap;
            }
            break;
        case TYPED_UP:
        case TYPED_DOWN:
            up_or_down(typed == TYPED_UP);
            vertical = true;
            break;
        case TYPED_LEFT: at = before(at); break;
        case TYPED_RIGHT: at = after(at); break;
        case TYPED_WORD_LEFT: at = word_left(at); break;
        case TYPED_LINE_END: at = line_end(at); break;
        case TYPED_HEADING: heading(); break;
        case TYPED_BOLD: around("**", "**", 0); break;
        case TYPED_ITALIC: around("_", "_", 0); break;
        case TYPED_TODO: todo(); break;
        case TYPED_LIST: begin_line("- "); break;
        case TYPED_MORE:
            draw(capital, NULL);
            ui_present();
            more_shortcuts();
            typing_begin();
            break;
        case TYPED_MENU:
            leave = menu(folder, &thrown);
            typing_begin();
            break;
        default:
            type(typed);
        }
        if (!vertical)
            goal = -1;
        space_taken = took;
        undrafted = note->changed && changes != drafted;
    }
    free(undo);
    undo = NULL;
    *cursor = at;
    return !thrown;
}
