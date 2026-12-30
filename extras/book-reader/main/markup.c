// EPUB chapters and text files to plain paragraphs. Nothing here can make a text longer than it was, except
// windows_to_utf8(), so the work is done in place. MIT licence, see extras/LICENCE.txt.
#include "markup.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <ui.h>

static const struct {const char *name; uint16_t code;} entities[] = { // from the HTML standard's list; those that books use
    {"amp", '&'}, {"lt", '<'}, {"gt", '>'}, {"quot", '"'}, {"apos", '\''}, {"nbsp", 0xA0}, {"iexcl", 0xA1}, {"cent", 0xA2},
    {"pound", 0xA3}, {"yen", 0xA5}, {"sect", 0xA7}, {"copy", 0xA9}, {"laquo", 0xAB}, {"shy", 0xAD}, {"reg", 0xAE}, {"deg", 0xB0},
    {"plusmn", 0xB1}, {"sup2", 0xB2}, {"sup3", 0xB3}, {"para", 0xB6}, {"middot", 0xB7}, {"raquo", 0xBB}, {"frac14", 0xBC},
    {"frac12", 0xBD}, {"frac34", 0xBE}, {"iquest", 0xBF}, {"Agrave", 0xC0}, {"Aacute", 0xC1}, {"Acirc", 0xC2}, {"Atilde", 0xC3},
    {"Auml", 0xC4}, {"Aring", 0xC5}, {"AElig", 0xC6}, {"Ccedil", 0xC7}, {"Egrave", 0xC8}, {"Eacute", 0xC9}, {"Ecirc", 0xCA},
    {"Euml", 0xCB}, {"Igrave", 0xCC}, {"Iacute", 0xCD}, {"Icirc", 0xCE}, {"Iuml", 0xCF}, {"Ntilde", 0xD1}, {"Ograve", 0xD2},
    {"Oacute", 0xD3}, {"Ocirc", 0xD4}, {"Otilde", 0xD5}, {"Ouml", 0xD6}, {"times", 0xD7}, {"Oslash", 0xD8}, {"Ugrave", 0xD9},
    {"Uacute", 0xDA}, {"Ucirc", 0xDB}, {"Uuml", 0xDC}, {"szlig", 0xDF}, {"agrave", 0xE0}, {"aacute", 0xE1}, {"acirc", 0xE2},
    {"atilde", 0xE3}, {"auml", 0xE4}, {"aring", 0xE5}, {"aelig", 0xE6}, {"ccedil", 0xE7}, {"egrave", 0xE8}, {"eacute", 0xE9},
    {"ecirc", 0xEA}, {"euml", 0xEB}, {"igrave", 0xEC}, {"iacute", 0xED}, {"icirc", 0xEE}, {"iuml", 0xEF}, {"ntilde", 0xF1},
    {"ograve", 0xF2}, {"oacute", 0xF3}, {"ocirc", 0xF4}, {"otilde", 0xF5}, {"ouml", 0xF6}, {"divide", 0xF7}, {"oslash", 0xF8},
    {"ugrave", 0xF9}, {"uacute", 0xFA}, {"ucirc", 0xFB}, {"uuml", 0xFC}, {"yuml", 0xFF}, {"OElig", 0x152}, {"oelig", 0x153},
    {"ensp", ' '}, {"emsp", ' '}, {"thinsp", ' '}, {"ndash", 0x2013}, {"mdash", 0x2014}, {"lsquo", 0x2018}, {"rsquo", 0x2019},
    {"sbquo", 0x201A}, {"ldquo", 0x201C}, {"rdquo", 0x201D}, {"bdquo", 0x201E}, {"dagger", 0x2020}, {"bull", 0x2022},
    {"hellip", 0x2026}, {"prime", 0x2032}, {"lsaquo", 0x2039}, {"rsaquo", 0x203A}, {"euro", 0x20AC}, {"trade", 0x2122},
};

static int put_utf8(char *out, uint32_t code)
{
    if (code < 0x80)
        return out[0] = code, 1;
    if (code < 0x800)
        return out[0] = 0xC0 | code >> 6, out[1] = 0x80 | (code & 63), 2;
    if (code < 0x10000)
        return out[0] = 0xE0 | code >> 12, out[1] = 0x80 | (code >> 6 & 63), out[2] = 0x80 | (code & 63), 3;
    return out[0] = 0xF0 | code >> 18, out[1] = 0x80 | (code >> 12 & 63), out[2] = 0x80 | (code >> 6 & 63), out[3] = 0x80 | (code & 63), 4;
}

// "&...;" at `in`. Returns how long it is, 0 when it is no entity. The character is never longer than its entity.
static int entity(const char *in, const char *end, uint32_t *code)
{
    int length = 1;
    while (in + length < end && length < 12 && in[length] != ';')
        length++;
    if (in + length >= end || in[length] != ';' || length < 2)
        return 0;
    if (in[1] == '#')
    {
        const bool hex = in[2] == 'x' || in[2] == 'X';
        char *stop;
        const unsigned long value = strtoul(in + (hex ? 3 : 2), &stop, hex ? 16 : 10);
        if (stop != in + length)
            return 0;
        // &#1; is no character. Neither may anything pass for one of our marks
        *code = value < 32 || value > 0x10FFFF || (value >= 0xD800 && value < 0xE000) ? ' ' : value;
        return length + 1;
    }
    for (size_t i = 0; i < sizeof(entities) / sizeof(entities[0]); i++)
        if (strlen(entities[i].name) == (size_t)length - 1 && memcmp(entities[i].name, in + 1, length - 1) == 0)
            return *code = entities[i].code, length + 1;
    return 0;
}

static bool one_of(const char *name, size_t length, const char *list)
{
    for (const char *at = list; *at; at += strcspn(at, " "), at += *at == ' ')
        if (strcspn(at, " ") == length && strncasecmp(at, name, length) == 0)
            return true;
    return false;
}

typedef struct {char *start, *out; bool space, empty;} text_t; // empty: nothing in this paragraph yet

static void paragraph(text_t *t, char mark)
{
    if (!t->empty)
    {
        *t->out++ = '\n';
        t->empty = true;
    }
    else
        while (t->out > t->start && t->out[-1] != '\n') // marks of a paragraph that stayed empty
            t->out--;
    t->space = false;
    if (mark)
        *t->out++ = mark;
}

size_t markup_to_text(char *text, size_t length, anchor_t *const *anchors, int count)
{
    const char *in = text, *end = text + length;
    text_t t = {text, text, false, true};
    int bold = 0, italic = 0;
    const char *body = NULL;
    for (const char *c = text; c + 5 < end && !body; c++)
        if (*c == '<' && strncasecmp(c, "<body", 5) == 0)
            body = c;
    if (body)
        in = body;

    while (in < end && *in)
    {
        if (*in == '<')
        {
            const char *skip = NULL;
            if (end - in > 4 && memcmp(in, "<!--", 4) == 0)
                skip = "-->";
            else if (end - in > 9 && memcmp(in, "<![CDATA[", 9) == 0)
            {
                in += 9; // rare; what is inside is taken as it is, "]]>" shows up as text
                continue;
            }
            if (skip)
            {
                const char *stop = strstr(in, skip);
                in = stop ? stop + strlen(skip) : end;
                continue;
            }
            const bool closing = in[1] == '/';
            const char *name = in + 1 + closing;
            const size_t size = strcspn(name, " \t\r\n/>");
            const char *stop = name + size;
            char quote = 0;
            while (stop < end && *stop && (quote || *stop != '>')) // a ">" may be in an attribute
            {
                quote = quote ? (*stop == quote ? 0 : quote) : *stop == '"' || *stop == '\'' ? *stop : 0;
                stop++;
            }
            const bool alone = stop < end && stop[-1] == '/';
            const char *next = stop < end ? stop + 1 : end;
            anchor_t *here = NULL;
            char id[sizeof(anchors[0]->id)];
            if (count && !closing && xml_attribute(name + size, "id", id, sizeof(id)))
                for (int i = 0; i < count && !here; i++)
                    here = strcmp(anchors[i]->id, id) == 0 ? anchors[i] : NULL;
            const int turn = closing ? -1 : alone ? 0 : 1;

            // Every tag is at least three characters long, which is the most that is written for one
            if (one_of(name, size, "head style script title svg math") && !closing && !alone)
            {
                char ending[12] = "</";
                strncat(ending, name, size);
                const char *over = strcasestr(next, ending);
                in = over ? over : end;
                continue;
            }
            if (one_of(name, size, "h1 h2 h3 h4 h5 h6"))
            {
                paragraph(&t, closing ? 0 : MARK_HEADING);
                bold = italic = 0;
            }
            else if (one_of(name, size, "p div li tr dt dd blockquote ul ol table section article pre hr body figure figcaption header footer aside nav"))
            {
                const bool list = one_of(name, size, "li") && !closing, line = one_of(name, size, "hr") && !closing;
                paragraph(&t, 0);
                bold = italic = 0;
                if (list || line)
                {
                    *t.out++ = line ? '*' : '-'; // "<li>" and "<hr>" are four long
                    if (!line)
                        *t.out++ = ' ';
                    t.empty = false;
                }
                if (line)
                    paragraph(&t, 0);
            }
            else if (one_of(name, size, "br") && !closing)
            {
                if (!t.empty)
                    *t.out++ = MARK_BREAK;
                t.space = false;
            }
            else if (one_of(name, size, "td th") && !closing)
                t.space = !t.empty;
            else if (one_of(name, size, "b strong i em cite"))
            {
                int *style = one_of(name, size, "b strong") ? &bold : &italic;
                *style = *style + turn < 0 ? 0 : *style + turn;
                if (t.space) // the gap belongs before the mark; at least "<b>" makes room for both
                    *t.out++ = ' ';
                t.space = false;
                *t.out++ = bold ? MARK_BOLD : italic ? MARK_ITALIC : MARK_PLAIN;
            }
            if (here)
                here->offset = t.out - text;
            in = next;
            continue;
        }

        uint32_t code = (uint8_t)*in;
        int used = 0;
        if (*in == '&')
            used = entity(in, end, &code);
        if (!used && (*in == ' ' || *in == '\n' || *in == '\r' || *in == '\t'))
        {
            t.space = !t.empty && t.out > t.start && t.out[-1] != MARK_BREAK && t.out[-1] != ' ';
            in++;
            continue;
        }
        if (used && code == 0xAD) // a place to divide a word, which isn't done here
        {
            in += used;
            continue;
        }
        if (!used && code < 32)
        {
            in++;
            continue;
        }
        if (t.space)
            *t.out++ = ' ';
        t.space = false;
        t.empty = false;
        if (used)
        {
            in += used;
            t.out += put_utf8(t.out, code);
        }
        else
            *t.out++ = *in++;
    }
    paragraph(&t, 0);
    return t.out - text;
}

bool plain_is_wrapped(const char *text, size_t length)
{
    int lines = 0, wrapped = 0, longer = 0;
    for (const char *at = text, *end = text + length; at < end;)
    {
        const char *stop = memchr(at, '\n', end - at);
        const size_t size = (stop ? stop : end) - at;
        if (size > 1)
            lines++;
        wrapped += size >= 40 && size <= 100;
        longer += size > 130;
        at += size + 1;
    }
    return lines > 5 && wrapped * 2 > lines && longer * 20 < lines;
}

size_t plain_to_text(char *text, size_t length, bool joined)
{
    char *out = text;
    size_t last = 0; // length of the line before, 0: a paragraph begins
    for (const char *at = text, *end = text + length; at < end;)
    {
        const char *stop = memchr(at, '\n', end - at);
        stop = stop ? stop : end;
        const char *from = at, *to = stop;
        while (from < to && (*from == ' ' || *from == '\t' || *from == '\r'))
            from++;
        while (to > from && (to[-1] == ' ' || to[-1] == '\t' || to[-1] == '\r'))
            to--;
        const size_t size = to - from;
        if (size && last)
            *out++ = joined && last >= 40 && from - at < 2 ? ' ' : '\n'; // in place of the line end before
        for (; from < to; from++)
            *out++ = (uint8_t)*from < 32 ? ' ' : *from;
        if (size)
            last = size;
        else if (last)
        {
            *out++ = '\n';
            last = 0;
        }
        at = stop + 1;
    }
    return out - text;
}

bool is_utf8(const char *text, size_t length, bool cut)
{
    const char *end = text + length;
    while (text < end)
    {
        const char *before = text;
        if (cut && end - text < 4 && (uint8_t)*text >= 0xC2)
            return true;
        if (ui_utf8(&text) == 0xFFFD && text - before == 1)
            return false;
    }
    return true;
}

size_t windows_to_utf8(const char *in, size_t length, char *out)
{
    // 0x80 to 0x9F, from the Unicode Consortium's CP1252.TXT; the rest is the same as Unicode
    static const uint16_t upper[] = {
        0x20AC, ' ', 0x201A, 0x192, 0x201E, 0x2026, 0x2020, 0x2021, 0x2C6, 0x2030, 0x160, 0x2039, 0x152, ' ', 0x17D, ' ',
        ' ', 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, 0x2DC, 0x2122, 0x161, 0x203A, 0x153, ' ', 0x17E, 0x178};
    char *start = out;
    for (size_t i = 0; i < length; i++)
    {
        const uint8_t c = in[i];
        out += put_utf8(out, c >= 0x80 && c < 0xA0 ? upper[c - 0x80] : c);
    }
    return out - start;
}

// ---- XML ----

bool xml_next(const char **at, const char *name, const char **tag)
{
    const size_t length = strlen(name);
    for (const char *c = *at; (c = strchr(c, '<')); c++)
    {
        const char *begin = c + 1;
        const size_t size = strcspn(begin, " \t\r\n/>");
        const char *colon = memchr(begin, ':', size);
        const char *local = colon ? colon + 1 : begin;
        if ((size_t)(begin + size - local) != length || memcmp(local, name, length) != 0)
            continue;
        *tag = begin + size;
        const char *stop = strchr(begin, '>');
        *at = stop ? stop + 1 : begin + strlen(begin);
        return true;
    }
    return false;
}

static void unescape(char *text)
{
    char *out = text;
    const char *end = text + strlen(text);
    for (const char *in = text; in < end;)
    {
        uint32_t code;
        const int used = *in == '&' ? entity(in, end, &code) : 0;
        if (used)
            out += put_utf8(out, code), in += used;
        else
            *out++ = *in++;
    }
    *out = 0;
}

bool xml_attribute(const char *tag, const char *name, char *out, size_t size)
{
    const size_t length = strlen(name);
    for (const char *c = tag; *c && *c != '>';)
    {
        c += strspn(c, " \t\r\n/");
        const size_t here = strcspn(c, "= \t\r\n/>");
        const char *value = c + here;
        value += strspn(value, " \t\r\n");
        if (*value != '=')
        {
            if (!here)
                break;
            c += here;
            continue;
        }
        value++;
        value += strspn(value, " \t\r\n");
        if (*value != '"' && *value != '\'')
            return false;
        const char *stop = strchr(value + 1, *value);
        if (!stop)
            return false;
        if (here == length && memcmp(c, name, length) == 0)
        {
            const size_t used = stop - value - 1;
            if (used >= size)
                return false;
            memcpy(out, value + 1, used);
            out[used] = 0;
            unescape(out);
            return true;
        }
        c = stop + 1;
    }
    return false;
}

void xml_text(const char *at, char *out, size_t size)
{
    size_t used = 0;
    bool space = false;
    while (*at && !(at[0] == '<' && at[1] == '/' && used))
    {
        if (*at == '<')
        {
            at += strcspn(at, ">");
            at += *at == '>';
            continue;
        }
        if ((uint8_t)*at <= ' ')
            space = used > 0;
        else
        {
            if (used + 6 > size) // room for the space, the character and the 0
                break;
            if (space)
                out[used++] = ' ';
            space = false;
            out[used++] = *at;
        }
        at++;
    }
    while (used && (out[used - 1] & 0xC0) == 0x80 && !is_utf8(out, used, false)) // cut within a character
        used--;
    if (used && (uint8_t)out[used - 1] >= 0xC2)
        used--;
    out[used] = 0;
    unescape(out);
}
