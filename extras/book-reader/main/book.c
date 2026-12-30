// Opens EPUB books and text files. EPUB: the W3C's "EPUB 3.3" and the older OPF 2.0.1 with its toc.ncx.
// MIT licence, see extras/LICENCE.txt.
#include "book.h"
#include "markup.h"
#include "zip.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ui.h>

#define SECTIONS_MAX 3000
#define CHAPTERS_MAX 500
#define LIST_MAX     (1024 * 1024)      // a book's own lists
#define CHAPTER_MAX  (3 * 1024 * 1024)  // one chapter; whole books come in one file at times
#define PIECE        (32 * 1024)        // of a text file
#define SEARCH       4096               // how far behind the end of a piece a paragraph may end

void book_close(book_t *book)
{
    if (!book)
        return;
    zip_close(book->zip);
    free(book->chapter);
    free(book->before);
    free(book->file);
    free(book);
}

// ---- Text files ----

// Where piece `number` begins: behind the first empty line after its round number, or else the first line or character
static uint32_t piece_start(FILE *fp, int number, uint32_t size, char *buffer)
{
    const uint32_t from = (uint32_t)number * PIECE;
    if (number == 0 || from >= size)
        return number == 0 ? 0 : size;
    const size_t have = fseek(fp, from, SEEK_SET) == 0 ? fread(buffer, 1, SEARCH, fp) : 0;
    int line = -1, character = -1;
    for (size_t i = 0; i < have; i++)
    {
        if (character < 0 && ((uint8_t)buffer[i] & 0xC0) != 0x80)
            character = i;
        if (buffer[i] != '\n')
            continue;
        if (line < 0)
            line = i + 1;
        const size_t next = i + 1 < have && buffer[i + 1] == '\r' ? i + 2 : i + 1;
        if (next < have && buffer[next] == '\n')
            return from + next + 1;
    }
    const uint32_t start = from + (line >= 0 ? line : character >= 0 ? character : 0);
    return start < size ? start : size;
}

static const char *open_text(book_t *book)
{
    FILE *fp = fopen(book->path, "rb");
    if (!fp || fseek(fp, 0, SEEK_END) != 0)
        return fp ? fclose(fp), "The file can't be read." : "The file can't be opened.";
    const long size = ftell(fp);
    char *buffer = plat_alloc(PIECE + 1);
    const char *error = NULL;
    if (size <= 0)
        error = "The file is empty.";
    else if (size > SECTIONS_MAX * PIECE)
        error = "The file is too long.";
    else if (!buffer || fseek(fp, 0, SEEK_SET) != 0)
        error = "Not enough memory.";
    else
    {
        const size_t have = fread(buffer, 1, PIECE, fp);
        if (have >= 2 && (memcmp(buffer, "\xFF\xFE", 2) == 0 || memcmp(buffer, "\xFE\xFF", 2) == 0))
            error = "This text is saved as UTF-16. Save it as UTF-8 on a PC first.";
        else if (!have || memchr(buffer, 0, have))
            error = "This is not a text file.";
        book->windows = !is_utf8(buffer, have, true);
        book->wrapped = plain_is_wrapped(buffer, have);
        book->sections = (size + PIECE - 1) / PIECE;
        book->before = plat_alloc((book->sections + 1) * sizeof(uint32_t));
        if (!book->before && !error)
            error = "Not enough memory.";
        for (int i = 0; i <= book->sections && !error; i++)
            book->before[i] = i < book->sections ? piece_start(fp, i, size, buffer) : size;
    }
    free(buffer);
    fclose(fp);
    return error;
}

static char *text_section(book_t *book, int section, size_t *length)
{
    const uint32_t start = book->before[section], size = book->before[section + 1] - start;
    char *text = plat_alloc((size_t)size * (book->windows ? 4 : 1) + 1);
    FILE *fp = text ? fopen(book->path, "rb") : NULL;
    char *raw = book->windows && text ? text + size * 3 : text; // the converted text never overtakes the raw one
    const bool ok = fp && fseek(fp, start, SEEK_SET) == 0 && fread(raw, 1, size, fp) == size;
    if (fp)
        fclose(fp);
    if (!ok)
    {
        free(text);
        return NULL;
    }
    *length = size;
    if (book->windows)
        *length = windows_to_utf8(raw, size, text);
    else if (section == 0 && size >= 3 && memcmp(text, "\xEF\xBB\xBF", 3) == 0)
        memmove(text, text + 3, *length = size - 3);
    *length = plain_to_text(text, *length, book->wrapped);
    text[*length] = 0;
    return text;
}

// ---- EPUB ----

// "folder/of/list.opf" + "../text/a%20b.html#here" = "folder/text/a b.html"
static bool resolve(char *out, size_t size, const char *base, const char *link)
{
    const char *slash = strrchr(base, '/');
    size_t used = slash ? slash - base + 1 : 0;
    if (*link == '/')
        used = 0, link++;
    if (used >= size)
        return false;
    memcpy(out, base, used);
    while (*link && *link != '#')
    {
        if (strncmp(link, "../", 3) == 0 && (!used || out[used - 1] == '/'))
        {
            if (used)
                used--;
            while (used && out[used - 1] != '/')
                used--;
            link += 3;
            continue;
        }
        if (strncmp(link, "./", 2) == 0 && (!used || out[used - 1] == '/'))
        {
            link += 2;
            continue;
        }
        unsigned code;
        if (used + 1 >= size)
            return false;
        if (*link == '%' && link[1] && link[2] && sscanf(link + 1, "%2x", &code) == 1)
            out[used++] = code, link += 3;
        else
            out[used++] = *link++;
    }
    out[used] = 0;
    return used > 0;
}

static int section_of(const book_t *book, int file)
{
    for (int i = 0; i < book->sections && file >= 0; i++)
        if (book->file[i] == file)
            return i;
    return -1;
}

static void add_chapter(book_t *book, const char *list_path, const char *link, const char *title)
{
    char path[300];
    if (!*title || book->chapters >= CHAPTERS_MAX || !resolve(path, sizeof(path), list_path, link))
        return;
    const int section = section_of(book, zip_find(book->zip, path));
    if (section < 0)
        return;
    const char *anchor = strchr(link, '#');
    if (anchor && strlen(anchor + 1) < sizeof(((anchor_t *)0)->id))
        strcpy(book->chapter[book->chapters].place.id, anchor + 1);
    book->chapter[book->chapters].section = section;
    strlcpy(book->chapter[book->chapters++].title, title, sizeof(book->chapter[0].title));
}

static void read_contents(book_t *book, const char *path, bool ncx)
{
    char *list = zip_read(book->zip, zip_find(book->zip, path), LIST_MAX, NULL);
    const char *at = list, *tag;
    char title[64], link[300];
    book->chapter = list ? plat_alloc(CHAPTERS_MAX * sizeof(book->chapter[0])) : NULL;
    if (!book->chapter)
    {
        free(list);
        return;
    }
    if (ncx)
    {
        while (xml_next(&at, "navPoint", &tag))
        {
            const char *label = at, *content = at;
            if (!xml_next(&label, "text", &tag))
                break;
            xml_text(label, title, sizeof(title));
            if (xml_next(&content, "content", &tag) && xml_attribute(tag, "src", link, sizeof(link)))
                add_chapter(book, path, link, title);
        }
    }
    else if (xml_next(&at, "nav", &tag)) // the first one is the table of contents, page lists come later
    {
        char *over = strstr(at, "</nav>");
        if (over)
            *over = 0;
        while (xml_next(&at, "a", &tag))
        {
            xml_text(at, title, sizeof(title));
            if (xml_attribute(tag, "href", link, sizeof(link)))
                add_chapter(book, path, link, title);
        }
    }
    free(list);
}

static bool item_link(const char *manifest, const char *id, char *link, size_t size)
{
    const char *tag;
    char value[128];
    while (xml_next(&manifest, "item", &tag))
        if (xml_attribute(tag, "id", value, sizeof(value)) && strcmp(value, id) == 0)
            return xml_attribute(tag, "href", link, size);
    return false;
}

static const char *open_epub(book_t *book)
{
    const char *error, *tag, *at;
    char opf_path[300], link[300], path[300], value[128];
    book->zip = zip_open(book->path, &error);
    if (!book->zip)
        return error;

    char *text = zip_read(book->zip, zip_find(book->zip, "META-INF/encryption.xml"), LIST_MAX, NULL);
    // Hidden fonts are named there as well, and do no harm. A locked text is AES (XML Encryption 1.1)
    const bool locked = text && strstr(text, "xmlenc") && strstr(text, "#aes");
    free(text);
    if (locked)
        return "This book is copy protected. Only the shop's own readers can open it.";

    text = zip_read(book->zip, zip_find(book->zip, "META-INF/container.xml"), LIST_MAX, NULL);
    at = text;
    const bool found = text && xml_next(&at, "rootfile", &tag) && xml_attribute(tag, "full-path", opf_path, sizeof(opf_path));
    free(text);
    if (!found)
        return "The file is not an EPUB book, or it is damaged.";
    char *opf = zip_read(book->zip, zip_find(book->zip, opf_path), LIST_MAX, NULL);
    if (!opf)
        return "The book's description is damaged.";

    at = opf;
    if (xml_next(&at, "title", &tag))
        xml_text(at, book->title, sizeof(book->title));
    at = opf;
    if (xml_next(&at, "creator", &tag))
        xml_text(at, book->author, sizeof(book->author));

    // The spine names the chapters in reading order, the manifest says which files they are
    char toc_id[128] = "";
    const char *spine = opf, *manifest = opf;
    error = "The book has no chapters.";
    if (xml_next(&manifest, "manifest", &tag) && xml_next(&spine, "spine", &tag))
    {
        xml_attribute(tag, "toc", toc_id, sizeof(toc_id));
        book->file = plat_alloc(SECTIONS_MAX * sizeof(int));
        book->before = plat_alloc((SECTIONS_MAX + 1) * sizeof(uint32_t));
        if (!book->file || !book->before)
            error = "Not enough memory.";
        else
            while (book->sections < SECTIONS_MAX && xml_next(&spine, "itemref", &tag))
            {
                if (!xml_attribute(tag, "idref", value, sizeof(value)) || !item_link(manifest, value, link, sizeof(link)) ||
                    !resolve(path, sizeof(path), opf_path, link))
                    continue;
                const int file = zip_find(book->zip, path);
                if (file < 0)
                    continue;
                book->file[book->sections] = file;
                book->before[book->sections + 1] = book->before[book->sections] + zip_size(book->zip, file);
                book->sections++;
            }
    }

    if (book->sections)
    {
        error = NULL;
        at = manifest;
        bool contents = false;
        while (!contents && xml_next(&at, "item", &tag)) // EPUB 3
            if (xml_attribute(tag, "properties", value, sizeof(value)) && strstr(value, "nav") && xml_attribute(tag, "href", link, sizeof(link)) &&
                resolve(path, sizeof(path), opf_path, link))
            {
                read_contents(book, path, false);
                contents = book->chapters > 0;
                break;
            }
        if (!contents && *toc_id && item_link(manifest, toc_id, link, sizeof(link)) && resolve(path, sizeof(path), opf_path, link))
        {
            free(book->chapter);
            read_contents(book, path, true);
        }
    }
    free(opf);
    return error;
}

// ---- Both ----

book_t *book_open(const char *path, const char **error)
{
    book_t *book = plat_alloc(sizeof(book_t));
    if (!book)
        return *error = "Not enough memory.", NULL;
    strlcpy(book->path, path, sizeof(book->path));
    const char *name = strrchr(path, '/') ? strrchr(path, '/') + 1 : path, *dot = strrchr(name, '.');
    const bool epub = dot && strcasecmp(dot, ".epub") == 0;
    *error = epub ? open_epub(book) : open_text(book);
    if (*error)
    {
        book_close(book);
        return NULL;
    }
    if (!book->title[0])
        snprintf(book->title, sizeof(book->title), "%.*s", dot && dot - name < 90 ? (int)(dot - name) : 90, name);
    return book;
}

char *book_section(book_t *book, int section, size_t *length)
{
    if (section < 0 || section >= book->sections)
        return NULL;
    if (!book->zip)
        return text_section(book, section, length);
    char *text = zip_read(book->zip, book->file[section], CHAPTER_MAX, length);
    if (!text)
        return NULL;
    if (!is_utf8(text, *length, false)) // old books at times
    {
        char *better = plat_alloc(*length * 3 + 1);
        if (better)
        {
            *length = windows_to_utf8(text, *length, better);
            free(text);
            text = better;
        }
    }
    anchor_t **anchors = plat_alloc(book->chapters * sizeof(anchor_t *) + 1);
    int count = 0;
    for (int i = 0; i < book->chapters && anchors; i++)
        if (book->chapter[i].section == section && book->chapter[i].place.id[0])
            anchors[count++] = &book->chapter[i].place;
    *length = markup_to_text(text, *length, anchors, count);
    free(anchors);
    text[*length] = 0;
    return text;
}
