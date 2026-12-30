// MIT licence, see extras/LICENCE.txt.
#include "words.h"

#include <string.h>

#define NEAR (16 * 1024) // so far around the cursor

extern const char word_list[]; // every word with a space behind it, most used first

static bool letter(char c)
{
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static char small(char c)
{
    return c >= 'A' && c <= 'Z' ? c + 32 : c;
}

static bool begins(const char *word, const char *with, size_t length)
{
    for (size_t i = 0; i < length; i++)
        if (small(word[i]) != small(with[i]))
            return false;
    return true;
}

bool words_suggest(const char *text, size_t length, size_t at, char *rest, size_t size)
{
    size_t start = at, best = 0, best_length = 0;
    while (start > 0 && letter(text[start - 1]) && at - start < 24)
        start--;
    const size_t typed = at - start;
    if (typed < 2 || typed >= 24 || (start > 0 && (text[start - 1] & 0x80 || text[start - 1] == '\'')) || (at < length && (letter(text[at]) || text[at] & 0x80)))
        return false;
    const char *found = NULL;
    if (typed >= 3)
    {
        const size_t from = start > NEAR ? start - NEAR : 0, to = length - at > NEAR ? at + NEAR : length;
        for (size_t i = from; i < to;)
        {
            if (!letter(text[i]) && !(text[i] & 0x80))
            {
                i++;
                continue;
            }
            const size_t word = i;
            bool plain = true;
            for (; i < to && (letter(text[i]) || text[i] & 0x80); i++)
                plain = plain && letter(text[i]);
            const size_t far = word > start ? word - start : start - word;
            if (plain && word != start && i < to && i - word >= typed + 2 && i - word < 32 && begins(text + word, text + start, typed) &&
                (!found || far < best))
                found = text + word, best = far, best_length = i - word;
        }
    }
    for (const char *word = word_list; !found && *word; word = strchr(word, ' ') + 1)
        if (begins(word, text + start, typed) && strcspn(word, " ") >= typed + 2)
            found = word, best_length = strcspn(word, " ");
    if (!found || best_length - typed >= size)
        return false;
    const bool capitals = text[start] < 'a' && text[start + 1] < 'a';
    for (size_t i = typed; i < best_length; i++)
        rest[i - typed] = capitals ? small(found[i]) - 32 : small(found[i]);
    rest[best_length - typed] = 0;
    return true;
}
