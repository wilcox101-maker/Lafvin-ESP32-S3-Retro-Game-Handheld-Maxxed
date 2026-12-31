// Random reads and writes through the pager of x86.c, against a plain copy of the same memory:
// gcc -O2 -I$C pager_test.c $C/x86.c -o /tmp/pager -lm && /tmp/pager
#include "x86.h"
#include <stdlib.h>
#include <string.h>

void x86_hle(x86_t *c, uint32_t n) { (void)c; (void)n; }
static uint32_t seed = 1;
static uint32_t rnd(uint32_t n) { seed = seed * 1103515245u + 12345u; return (seed >> 8 ^ seed << 13 ^ seed >> 21) % n; }

int main(void)
{
    enum { SIZE = 2 << 20 };
    static uint8_t plain[SIZE], a[9000], b[9000];
    if (!x86_mem_init(SIZE, 256 << 10, 128 << 10, 0)) return puts("no memory"), 1;
    if (!x86_mem_pool(200 << 10)) return puts("no pool"), 1;
    uint32_t base = 0;
    for (long i = 0; i < 3000000; i++)
    {
        if (!rnd(4000)) base = rnd(SIZE - 600000);           // most accesses near each other, as in a program
        uint32_t n = rnd(50) ? 1 + rnd(64) : 1 + rnd(sizeof a - 1), at = rnd(8) ? base + rnd(590000) : rnd(SIZE - n);
        switch (rnd(8))
        {
        case 0: case 1: case 2:
            for (uint32_t k = 0; k < n; k++) a[k] = at >> 18 & 1 ? rnd(256) : i >> 3 & 7;        // half of it can be packed
            x86_copy_in(X86_BASE + at, a, n); memcpy(plain + at, a, n); break;
        case 3: if (!rnd(20)) { x86_zero(X86_BASE + at, n); memset(plain + at, 0, n); } break;
        case 4: { uint32_t v = rnd(1u << 30); at = at > SIZE - 4 ? 0 : at; x86_w32(X86_BASE + at, v); memcpy(plain + at, &v, 4); break; }
        case 5: { uint32_t v; at = at > SIZE - 4 ? 0 : at; memcpy(&v, plain + at, 4); if (x86_r32(X86_BASE + at) != v) return printf("word at %x after %ld\n", at, i), 1; break; }
        default: x86_copy_out(b, X86_BASE + at, n); if (memcmp(b, plain + at, n)) return printf("%u bytes at %x after %ld\n", n, at, i), 1;
        }
        if (!rnd(5000)) x86_mem_lend(rnd(2));
        if (x86m.error) return puts(x86m.error), 1;
    }
    printf("same; %u pages read, %u written, %u frames; pool: %u tried, %u back, %u bytes a page\n", x86m.page_reads, x86m.page_writes,
           x86m.frames, x86m.packs, x86m.unpacks, (uint32_t)(x86m.packed_bytes / x86m.packs));
    x86_mem_free();
    return 0;
}
