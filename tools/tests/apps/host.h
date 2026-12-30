// In front of every file of the PC build: what ESP-IDF's C library has and an older one on the PC lacks. MIT licence.
#pragma once
#include <string.h>
#if defined(__GLIBC__) && !__GLIBC_PREREQ(2, 38)
static inline size_t strlcpy(char *to, const char *from, size_t size)
{
    const size_t length = strlen(from);
    if (size)
    {
        const size_t n = length < size ? length : size - 1;
        memcpy(to, from, n);
        to[n] = 0;
    }
    return length;
}
#endif
