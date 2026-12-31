// 32-bit x86 user-mode interpreter, see x86.h.
#include "x86.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

x86_mem_t x86m;

enum { F_NONE, F_ADD, F_SUB, F_LOGIC, F_INC, F_DEC, F_ADC, F_SBB, F_EXPL, F_RAW };

static void fail(const char *why, uint32_t at)
{
    if (!x86m.error)
    {
        x86m.error = why;
        x86m.error_at = at;
    }
    x86m.stop = true;
}

// Built with -DX86_WATCH, every memory access is reported to the host (used by the memory tools)
#ifdef X86_WATCH
void x86_watch(uint32_t addr, uint32_t len);
#define WATCH(a, n) x86_watch(a, n)
#else
#define WATCH(a, n)
#endif

// ---- memory: the program's address space is cut into 4 KB pages. Only `frames` of them are held in memory; the
// rest wait in a swap file and are fetched when touched (clock / second chance). With enough frames for every
// page nothing is ever swapped and page n simply lives at mem + n * 4096.
//
// map[page] is where the page is in memory. Frames start at multiples of 4096, so the low bits are free: NOREAD and
// NOWRITE send an access to touch() first, which fetches the page, notes that it is in use or changed, and clears
// them. Every other access costs one look at the map.

#define PG X86_PAGE
// P_NEW: written since x86_changed last asked. P_TIGHT: does not get smaller, as long as it is not written.
// P_DIRTY: the working file has no copy, or an old one
enum { P_SWAPPED = 1, P_DIRTY = 2, P_NEW = 4, P_TIGHT = 8 };
enum { NOREAD = 1, NOWRITE = 2, ABSENT = NOREAD | NOWRITE };
#define FRAME(e) ((uint8_t *)((e) & ~(uintptr_t)3))
#define NO_PAGE 0xFFFFFFFFu

// ---- the working file, read and written a page at a time.
//
// On the kit this goes to FATFS itself instead of through fopen, for three things ESP-IDF's sources show (5.3.2):
// fread fetches 128 bytes at a time (Kconfig FATFS_VFS_FSTAT_BLKSIZE); a file open for writing gets no table of its
// clusters, so every step back walks the card's allocation table from the start (vfs_fat.c, "fast-seek is only allowed in
// read mode": because such a file could grow, which this one never does); and the card driver splits a transfer to or
// from PSRAM into single 512-byte blocks (sdmmc_cmd.c, sdmmc_read_sectors), hence the page of internal memory between.
#define MARGIN 64                                        // see unpack
static uint8_t bounce[PG + MARGIN] __attribute__((aligned(16)));
#ifdef ESP_PLATFORM
#include <ff.h>
#include <esp_heap_caps.h>
#define LINKS 130                                        // room for a file in 64 pieces; in more, seeks are slow again
typedef struct { FIL file; DWORD links[LINKS]; FILE *plain; } swap_t;   // plain: the slow way, should FATFS not find the file

static bool swap_attach(const char *path, uint32_t size)
{
    const char *inside = strchr(path + 1, '/');          // the name without the mount point
    swap_t *w = heap_caps_calloc(1, sizeof *w, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    char name[300];
    for (int drive = 0; w && inside && drive < FF_VOLUMES; drive++)
    {
        snprintf(name, sizeof name, "%d:%s", drive, inside);
        if (f_open(&w->file, name, FA_READ | FA_WRITE | FA_OPEN_EXISTING) != FR_OK) continue;
        if (f_size(&w->file) < size) { f_close(&w->file); continue; }
        w->links[0] = LINKS;
        w->file.cltbl = w->links;
        if (f_lseek(&w->file, CREATE_LINKMAP) != FR_OK) w->file.cltbl = 0;
        x86m.swap = w;
        x86m.swap_direct = true;
        return true;
    }
    if (w && (w->plain = fopen(path, "r+b"))) { x86m.swap = w; return true; }
    free(w);
    return false;
}
static void swap_detach(void)
{
    swap_t *w = x86m.swap;
    if (w && w->plain) fclose(w->plain);
    else if (w) f_close(&w->file);
    free(w);
}
static bool plain_seek(uint32_t page) { FILE *f = ((swap_t *)x86m.swap)->plain; return f && !fseek(f, (long)page * PG, SEEK_SET); }
static bool swap_read(uint32_t page, uint8_t *to)
{
    FIL *f = &((swap_t *)x86m.swap)->file;
    UINT n = 0;
    if (!x86m.swap_direct) return plain_seek(page) && fread(to, 1, PG, ((swap_t *)x86m.swap)->plain) == PG;
    if (f_lseek(f, page * PG) != FR_OK || f_read(f, bounce, PG, &n) != FR_OK || n != PG) return false;
    memcpy(to, bounce, PG);
    return true;
}
static bool swap_write(uint32_t page, const uint8_t *from)
{
    FIL *f = &((swap_t *)x86m.swap)->file;
    UINT n = 0;
    if (!x86m.swap_direct) return plain_seek(page) && fwrite(from, 1, PG, ((swap_t *)x86m.swap)->plain) == PG;
    if (from != bounce) memcpy(bounce, from, PG);
    return f_lseek(f, page * PG) == FR_OK && f_write(f, bounce, PG, &n) == FR_OK && n == PG;
}
#else
static bool swap_attach(const char *path, uint32_t size) { (void)size; return (x86m.swap = path ? fopen(path, "r+b") : tmpfile()) != 0; }
static void swap_detach(void) { if (x86m.swap) fclose(x86m.swap); }
static bool swap_read(uint32_t page, uint8_t *to) { return !fseek(x86m.swap, (long)page * PG, SEEK_SET) && fread(to, 1, PG, x86m.swap) == PG; }
static bool swap_write(uint32_t page, const uint8_t *from) { return !fseek(x86m.swap, (long)page * PG, SEEK_SET) && fwrite(from, 1, PG, x86m.swap) == PG; }
#endif

// The frames lie in two pieces of memory; the second can be given back for a while (x86_mem_lend)
static inline uint8_t *frame_at(uint32_t f)
{
    return f < x86m.frames_kept ? x86m.mem + (size_t)f * PG : x86m.spare + (size_t)(f - x86m.frames_kept) * PG;
}

// ---- the pool: pages that leave their frame are packed and stay in memory a while longer, before they go to the card.
// Packing a page takes the kit a fraction of a millisecond, the card some. The pool is cut into slots of 256 bytes, a
// page has a chain of them, and the page that went in first goes out first.
//
// The packed form is LZ4's block format (lz4_Block_format.md): a byte with two lengths, the bytes to copy as they are, and
// how far back the repeated ones are. Own code, for blocks of one page. A page that does not shrink by a quarter goes in
// as it is: without a place in the pool such pages would go to the card first, however often they are wanted.

#define SLOT 256u
#define NO_SLOT 0xFFFFu
#define PACKED_MOST (PG * 3 / 4)

static uint8_t *put_length(uint8_t *to, uint32_t n) { for (; n >= 255; n -= 255) *to++ = 255; *to++ = n; return to; }

static uint32_t pack(const uint8_t *from, uint8_t *to)   // returns the size, or 0 when it is over PACKED_MOST
{
    static uint16_t seen[512];
    const uint8_t *in = from, *done = from, *end = from + PG, *limit = end - 12;
    uint8_t *out = to, *most = to + PACKED_MOST;
    memset(seen, 0, sizeof seen);
    for (uint32_t missed = 0;;)
    {
        uint32_t v = 0;
        const uint8_t *back = 0;
        for (; in < limit; in += 1 + (missed++ >> 5))
        {
            memcpy(&v, in, 4);
            uint32_t h = v * 2654435761u >> 23, w;
            back = from + seen[h];
            seen[h] = in - from;
            if (back >= in) continue;
            memcpy(&w, back, 4);
            if (v == w) break;
        }
        bool last = in >= limit;
        uint32_t plain = (last ? end : in) - done;
        if (out + plain + plain / 255 + 8 > most) return 0;
        uint8_t *token = out++;
        *token = (plain < 15 ? plain : 15) << 4;
        if (plain >= 15) out = put_length(out, plain - 15);
        memcpy(out, done, plain);
        out += plain;
        if (last) return out - to;
        uint32_t n = 4, far = in - back;
        while (in + n < end - 5 && in[n] == back[n]) n++;
        *out++ = far; *out++ = far >> 8;
        *token |= n - 4 < 15 ? n - 4 : 15;
        if (n - 4 >= 15) out = put_length(out, n - 19);
        in += n;
        done = in;
        missed = 0;
    }
}

// The packed bytes may lie at the end of the room for the page and MARGIN bytes more: what is written never catches up
// with what is read, as pack() leaves anything alone that would not shrink by a quarter
static bool unpack(const uint8_t *in, uint32_t size, uint8_t *to)
{
    if (size == PG) { memmove(to, in, PG); return true; }
    const uint8_t *end = in + size;
    uint8_t *out = to, *stop = to + PG;
    while (in < end)
    {
        uint32_t token = *in++, n = token >> 4, k;
        if (n == 15) do { k = *in++; n += k; } while (k == 255);
        if (n > (uint32_t)(stop - out)) return false;
        memmove(out, in, n);
        out += n; in += n;
        if (in >= end) break;
        uint32_t far = in[0] | in[1] << 8;
        in += 2;
        n = (token & 15) + 4;
        if (n == 19) do { k = *in++; n += k; } while (k == 255);
        if (!far || far > (uint32_t)(out - to) || n > (uint32_t)(stop - out)) return false;
        for (const uint8_t *back = out - far; n; n--) *out++ = *back++;
    }
    return out == stop;
}

static struct
{
    uint8_t *mem;
    uint16_t *next, *first, *size;                       // slot -> next slot; page -> its first slot, its packed size
    uint16_t *line;                                      // the pages in the order they came, 0xFFFF: gone since
    uint32_t slots, free_slots, free_first, head, count; // line holds `count` places from `head` on
} pool;

static void pool_free(void)
{
    free(pool.mem); free(pool.next); free(pool.first); free(pool.size); free(pool.line);
    memset(&pool, 0, sizeof pool);
}

bool x86_mem_pool(uint32_t bytes)
{
    uint32_t pages = x86m.size / PG, n = bytes / SLOT;
    pool_free();
    if (x86m.flat || n < 64 || n >= NO_SLOT || pages >= 0xFFFF) return false;
    pool.mem = malloc(n * SLOT);
    pool.next = malloc(n * 2); pool.line = malloc(n * 2);
    pool.first = malloc(pages * 2); pool.size = malloc(pages * 2);
    if (!pool.mem || !pool.next || !pool.line || !pool.first || !pool.size) { pool_free(); return false; }
    for (uint32_t i = 0; i < n; i++) pool.next[i] = i + 1 < n ? i + 1 : NO_SLOT;
    memset(pool.first, 0xFF, pages * 2);
    pool.slots = pool.free_slots = n;
    return true;
}

static bool pooled(uint32_t page) { return pool.mem && pool.first[page] != NO_SLOT; }

// Takes a page out of the pool: its packed bytes go to the end of `bounce`, unless nobody wants them any more
static const uint8_t *pool_take(uint32_t page, bool wanted)
{
    uint32_t left = pool.size[page], slot = pool.first[page], last = slot;
    uint8_t *to = bounce + sizeof bounce - left;
    for (uint32_t at = slot; at != NO_SLOT; at = pool.next[at])
    {
        uint32_t k = left < SLOT ? left : SLOT;
        if (wanted) memcpy(to, pool.mem + at * SLOT, k);
        to += k; left -= k;
        last = at;
        pool.free_slots++;
    }
    pool.next[last] = pool.free_first;
    pool.free_first = slot;
    pool.first[page] = NO_SLOT;
    return bounce + sizeof bounce - pool.size[page];
}

static void pool_unline(uint32_t page)
{
    for (uint32_t i = 0; i < pool.count; i++)
    {
        uint16_t *p = &pool.line[(pool.head + i) % pool.slots];
        if (*p == page) { *p = 0xFFFF; break; }
    }
}

static void pool_forget(uint32_t page)                   // its bytes don't matter any more
{
    if (!pooled(page)) return;
    pool_take(page, false);
    pool_unline(page);
}

static bool pool_drop_first(void)                        // makes room: the page that waited longest goes to the card
{
    uint32_t page = pool.line[pool.head];
    pool.head = (pool.head + 1) % pool.slots;
    pool.count--;
    if (page == 0xFFFF) return true;
    bool dirty = x86m.state[page] & P_DIRTY;
    const uint8_t *packed = pool_take(page, dirty);
    if (!dirty) return true;
    if (!unpack(packed, pool.size[page], bounce)) { fail("a packed page is damaged", page * PG); return false; }
    if (!swap_write(page, bounce)) { fail("swap file write failed", page * PG); return false; }
    x86m.state[page] = P_SWAPPED | (x86m.state[page] & (P_NEW | P_TIGHT));
    x86m.page_writes++;
    return true;
}

static bool pool_put(uint32_t page, const uint8_t *from)
{
    if (!pool.mem) return false;
    const uint32_t most = PG / SLOT;
    while (pool.free_slots < most || pool.count == pool.slots) if (!pool.count || !pool_drop_first()) return false;
    uint32_t size = x86m.state[page] & P_TIGHT ? 0 : pack(from, bounce);
    x86m.packs++;
    if (size) from = bounce;
    else { size = PG; x86m.state[page] |= P_TIGHT; }
    uint32_t slot = pool.free_first, last = slot;
    pool.first[page] = slot;
    pool.size[page] = size;
    for (uint32_t done = 0; done < size; done += SLOT)
    {
        memcpy(pool.mem + slot * SLOT, from + done, size - done < SLOT ? size - done : SLOT);
        last = slot;
        slot = pool.next[slot];
        pool.free_slots--;
    }
    pool.next[last] = NO_SLOT;
    pool.free_first = slot;
    pool.line[(pool.head + pool.count++) % pool.slots] = page;
    x86m.packed_bytes += size;
    return true;
}

static void put_out(uint32_t f)                          // sends the page in a frame away
{
    x86_mem_t *m = &x86m;
    uint32_t v = m->frame_page[f];
    if (!pool_put(v, frame_at(f)) && m->state[v] & P_DIRTY)
    {
        if (!swap_write(v, frame_at(f))) fail("swap file write failed", v * PG);
        m->state[v] = P_SWAPPED | (m->state[v] & (P_NEW | P_TIGHT));
        m->page_writes++;
    }
    m->map[v] = ABSENT;
}

static void fault(uint32_t page)
{
    x86_mem_t *m = &x86m;
    uint32_t f;
    if (m->frames_used < m->frames) f = m->frames_used++;
    else
    {
        for (;; m->hand = (m->hand + 1) % m->frames)
        {
            uint32_t v = m->frame_page[m->hand];
            if (v == m->code_page) continue;            // x86_run holds a pointer into it
            if (m->map[v] & NOREAD) break;              // not used since the hand came by last
            m->map[v] |= ABSENT;
        }
        f = m->hand;
        m->hand = (m->hand + 1) % m->frames;
        put_out(f);
    }
    uint8_t *p = frame_at(f);
    if (pooled(page))
    {
        const uint8_t *packed = pool_take(page, true);
        if (!unpack(packed, pool.size[page], bounce)) fail("a packed page is damaged", page * PG);
        memcpy(p, bounce, PG);
        pool_unline(page);
        m->unpacks++;
    }
    else if (m->state[page] & P_SWAPPED)
    {
        if (!swap_read(page, p)) fail("swap file read failed", page * PG);
        m->page_reads++;
    }
    else memset(p, 0, PG);
    m->frame_page[f] = page;
    m->map[page] = (uintptr_t)p | ABSENT;
}

static __attribute__((noinline)) uint8_t *touch(uint32_t page, bool write)
{
    if (!FRAME(x86m.map[page])) fault(page);
    if (write) x86m.state[page] = (x86m.state[page] & ~P_TIGHT) | P_DIRTY | P_NEW;
    uint8_t *p = FRAME(x86m.map[page]);
    x86m.map[page] = (uintptr_t)p | ((x86m.state[page] & (P_DIRTY | P_NEW)) == (P_DIRTY | P_NEW) && !(x86m.state[page] & P_TIGHT) ? 0 : NOWRITE);
    return p;
}

// The swap file gets its full size and is closed before anything uses it, and keeps that size from then on. So its
// entry on the card is right at any moment, and a reset or power cut in the middle of a table loses nothing. The
// next table uses the same file again if it is large enough (pages are only read back after they were written, so old ones don't matter).
static bool open_swap(const char *path, uint32_t size)
{
    if (!path) return swap_attach(0, size);
    for (int fresh = 0; fresh < 2; fresh++)
    {
        FILE *f = fopen(path, "rb");
        if (f)
        {
            bool whole = !fseek(f, 0, SEEK_END) && ftell(f) >= (long)size;
            fclose(f);
            if (whole && swap_attach(path, size)) return true;
        }
        if (fresh || !(f = fopen(path, "wb"))) break;
        bool ok = !fseek(f, size - 1, SEEK_SET) && fputc(0, f) != EOF;
        if (fclose(f) || !ok) break;
    }
    remove(path);                       // no room for it
    return false;
}

// A piece of memory whose first whole page is at *page
static uint8_t *pages_alloc(uint32_t frames, uint8_t **page)
{
    uint8_t *block = calloc(frames + 1, PG);
    *page = (uint8_t *)(((uintptr_t)block + PG - 1) & ~(uintptr_t)(PG - 1));
    return block;
}

bool x86_mem_init(uint32_t size, uint32_t resident, uint32_t spare, const char *swap_path)
{
    x86_mem_t *m = &x86m;
    x86_mem_free();
    uint32_t pages = size / PG;
    m->frames = resident / PG;
    if (m->frames >= pages) { m->frames = pages; m->flat = true; spare = 0; }
    else if (m->frames < 16) return false;
    m->frames_kept = m->frames;
    m->block = pages_alloc(m->frames, &m->mem);
    m->frames_spare = spare / PG;
    if (m->frames + m->frames_spare > pages) m->frames_spare = pages - m->frames;
    m->map = calloc(pages, sizeof *m->map);
    m->state = calloc(pages, 1);
    m->frame_page = calloc(m->frames + m->frames_spare, sizeof *m->frame_page);
    if (!m->block || !m->map || !m->state || !m->frame_page) return false;
    for (uint32_t i = 0; i < pages; i++) m->map[i] = ABSENT;
    m->code_page = NO_PAGE;
    if (m->flat)
    {
        for (uint32_t i = 0; i < pages; i++) { m->map[i] = (uintptr_t)(m->mem + (size_t)i * PG); m->frame_page[i] = i; }
        m->frames_used = pages;
    }
    else
    {
        if (!open_swap(swap_path, size)) { m->no_swap = true; return false; }
        x86_mem_lend(false);
    }
    m->size = size;
    return true;
}

// Not while x86_run is at work: it may hold a pointer into any frame
void x86_mem_lend(bool away)
{
    x86_mem_t *m = &x86m;
    if (away && m->spare_block)
    {
        for (uint32_t f = m->frames_kept; f < m->frames_used; f++) put_out(f);
        if (m->frames_used > m->frames_kept) m->frames_used = m->frames_kept;
        m->frames = m->frames_kept;
        m->hand = 0;
        m->code_page = NO_PAGE;
        free(m->spare_block);
        m->spare_block = 0;
    }
    else if (!away && !m->spare_block && m->frames_spare && (m->spare_block = pages_alloc(m->frames_spare, &m->spare)))
        m->frames = m->frames_kept + m->frames_spare;    // filled one by one as pages are wanted
}

void x86_mem_free(void)
{
    x86_mem_t *m = &x86m;
    swap_detach();
    pool_free();
    free(m->block); free(m->spare_block); free(m->map); free(m->state); free(m->frame_page);
    memset(m, 0, sizeof *m);
}

bool x86_valid(uint32_t a, uint32_t n)
{
    uint32_t o = a - X86_BASE;
    return n <= x86m.size && o <= x86m.size - n;
}

// A pointer the host may use for `n` bytes right now: only when they lie in one page (always, when nothing swaps)
void *x86_ptr(uint32_t a, uint32_t n)
{
    if (!x86_valid(a, n) || (!x86m.flat && (a - X86_BASE) % PG + n > PG)) return 0;
    WATCH(a, n);
    return touch((a - X86_BASE) / PG, true) + (a - X86_BASE) % PG;
}

const uint8_t *x86_see(uint32_t a, uint32_t n)
{
    uint32_t o = a - X86_BASE;
    if (o >= x86m.size || n > PG - o % PG) return 0;
    WATCH(a, n);
    return (x86m.map[o / PG] & NOREAD ? touch(o / PG, false) : FRAME(x86m.map[o / PG])) + o % PG;
}

bool x86_changed(uint32_t a)
{
    uint32_t page = (a - X86_BASE) / PG;
    if (page >= x86m.size / PG) return false;
    // Without a swap file pages start out open for writing, so there an open page counts as written
    bool changed = (x86m.state[page] & P_NEW) || !(x86m.map[page] & NOWRITE);
    x86m.state[page] &= ~P_NEW;
    x86m.map[page] |= NOWRITE;          // the next write comes through touch(), which notes it
    return changed;
}

bool x86_get16(uint32_t a, int16_t *v)
{
    WATCH(a, 2);
    uint32_t o = a - X86_BASE;
    if (o < x86m.size && o % PG < PG - 1 && !(x86m.map[o / PG] & NOREAD)) { *v = *(const int16_t *)(FRAME(x86m.map[o / PG]) + o % PG); return true; }
    return x86_copy_out(v, a, 2);
}

bool x86_copy_out(void *to, uint32_t a, uint32_t n)
{
    uint32_t at = a - X86_BASE;
    if (at < x86m.size && n <= PG - at % PG && !(x86m.map[at / PG] & NOREAD))      // nearly always: within one page
    {
        WATCH(a, n);
        memcpy(to, FRAME(x86m.map[at / PG]) + at % PG, n);
        return true;
    }
    if (!x86_valid(a, n)) return false;
    WATCH(a, n);
    for (uint8_t *d = to; n;)
    {
        uint32_t o = a - X86_BASE, page = o / PG, in = o % PG, k = PG - in < n ? PG - in : n;
        const uint8_t *p = x86m.map[page] & NOREAD ? touch(page, false) : FRAME(x86m.map[page]);
        memcpy(d, p + in, k);
        d += k; a += k; n -= k;
    }
    return true;
}

bool x86_copy_in(uint32_t a, const void *from, uint32_t n)
{
    if (!x86_valid(a, n)) return false;
    WATCH(a, n);
    for (const uint8_t *s = from; n;)
    {
        uint32_t o = a - X86_BASE, page = o / PG, in = o % PG, k = PG - in < n ? PG - in : n;
        if (k == PG && !FRAME(x86m.map[page])) { pool_forget(page); x86m.state[page] = 0; }     // the whole page is replaced: nothing to fetch
        uint8_t *p = x86m.map[page] & NOWRITE ? touch(page, true) : FRAME(x86m.map[page]);
        if (s) { memcpy(p + in, s, k); s += k; } else memset(p + in, 0, k);
        a += k; n -= k;
    }
    return true;
}

// Fresh, zeroed memory: pages that are not in memory are simply forgotten
bool x86_zero(uint32_t a, uint32_t n)
{
    if (!x86_valid(a, n)) return false;
    while (n)
    {
        uint32_t o = a - X86_BASE, page = o / PG, in = o % PG, k = PG - in < n ? PG - in : n;
        if (k == PG && !FRAME(x86m.map[page])) { pool_forget(page); x86m.state[page] = 0; }
        else x86_copy_in(a, 0, k);
        a += k; n -= k;
    }
    return true;
}

// The way for bytes that lie across two pages or outside the program's memory
static __attribute__((noinline)) uint32_t read_far(uint32_t a, uint32_t n)
{
    uint32_t v = 0;
    if (!x86_copy_out(&v, a, n)) fail("bad address", a);
    return v;
}
static __attribute__((noinline)) void write_far(uint32_t a, uint32_t v, uint32_t n)
{
    if (!x86_copy_in(a, &v, n)) fail("bad address", a);
}

// x86 is little-endian and does not mind odd addresses; the same goes for the ESP32-S3 (core-isa.h:
// XCHAL_UNALIGNED_LOAD_HW), but its compiler does not know that and would go byte by byte
#ifdef __XTENSA__
static inline uint32_t load32(const void *p) { uint32_t v; __asm__("l32i %0, %1, 0" : "=a"(v) : "a"(p), "m"(*(const char (*)[4])p)); return v; }
static inline uint32_t load16(const void *p) { uint32_t v; __asm__("l16ui %0, %1, 0" : "=a"(v) : "a"(p), "m"(*(const char (*)[2])p)); return v; }
static inline void store32(void *p, uint32_t v) { __asm__("s32i %2, %1, 0" : "=m"(*(char (*)[4])p) : "a"(p), "a"(v)); }
static inline void store16(void *p, uint32_t v) { __asm__("s16i %2, %1, 0" : "=m"(*(char (*)[2])p) : "a"(p), "a"(v)); }
#else
static inline uint32_t load32(const void *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static inline uint32_t load16(const void *p) { uint16_t v; memcpy(&v, p, 2); return v; }
static inline void store32(void *p, uint32_t v) { memcpy(p, &v, 4); }
static inline void store16(void *p, uint32_t v) { uint16_t x = v; memcpy(p, &x, 2); }
#endif

#define FAR(o, n) __builtin_expect((o) >= x86m.size || ((n) > 1 && (o) % PG > PG - (n)), 0)
static inline const uint8_t *for_read(uint32_t o)
{
    uintptr_t e = x86m.map[o / PG];
    return (__builtin_expect(e & NOREAD, 0) ? touch(o / PG, false) : (uint8_t *)(e & ~(uintptr_t)NOWRITE)) + o % PG;
}
static inline uint8_t *for_write(uint32_t o)
{
    uintptr_t e = x86m.map[o / PG];
    return (__builtin_expect(e & NOWRITE, 0) ? touch(o / PG, true) : (uint8_t *)e) + o % PG;
}
static inline uint32_t R8(uint32_t a) { WATCH(a, 1); uint32_t o = a - X86_BASE; return FAR(o, 1) ? read_far(a, 1) : *for_read(o); }
static inline uint32_t R16(uint32_t a) { WATCH(a, 2); uint32_t o = a - X86_BASE; return FAR(o, 2) ? read_far(a, 2) : load16(for_read(o)); }
static inline uint32_t R32(uint32_t a) { WATCH(a, 4); uint32_t o = a - X86_BASE; return FAR(o, 4) ? read_far(a, 4) : load32(for_read(o)); }
static inline void W8(uint32_t a, uint32_t v) { WATCH(a, 1); uint32_t o = a - X86_BASE; if (FAR(o, 1)) write_far(a, v, 1); else *for_write(o) = v; }
static inline void W16(uint32_t a, uint32_t v) { WATCH(a, 2); uint32_t o = a - X86_BASE; if (FAR(o, 2)) write_far(a, v, 2); else store16(for_write(o), v); }
static inline void W32(uint32_t a, uint32_t v) { WATCH(a, 4); uint32_t o = a - X86_BASE; if (FAR(o, 4)) write_far(a, v, 4); else store32(for_write(o), v); }
uint32_t x86_r32(uint32_t a) { return R32(a); }
void x86_w32(uint32_t a, uint32_t v) { W32(a, v); }

static inline uint32_t RM(uint32_t a, int s) { return s == 4 ? R32(a) : s == 1 ? R8(a) : R16(a); }
static inline void WM(uint32_t a, uint32_t v, int s) { if (s == 4) W32(a, v); else if (s == 1) W8(a, v); else W16(a, v); }

static inline uint32_t RR(x86_t *c, int i, int s)
{
    if (s == 4) return c->r[i];
    if (s == 2) return c->r[i] & 0xffff;
    return i < 4 ? c->r[i] & 0xff : (c->r[i - 4] >> 8) & 0xff;
}
static inline void WR(x86_t *c, int i, uint32_t v, int s)
{
    if (s == 4) c->r[i] = v;
    else if (s == 2) c->r[i] = (c->r[i] & 0xffff0000u) | (v & 0xffff);
    else if (i < 4) c->r[i] = (c->r[i] & 0xffffff00u) | (v & 0xff);
    else c->r[i - 4] = (c->r[i - 4] & 0xffff00ffu) | ((v & 0xff) << 8);
}

static inline uint32_t mask(int s) { return s == 4 ? 0xffffffffu : s == 2 ? 0xffffu : 0xffu; }
static inline uint32_t sbit(int s) { return 1u << (s * 8 - 1); }
static inline int32_t sx(uint32_t v, int s) { return s == 4 ? (int32_t)v : s == 2 ? (int16_t)v : (int8_t)v; }

// ---- flags

static inline bool CF(x86_t *c)
{
    switch (c->fop)
    {
    case F_ADD: return c->fr < c->fa;
    case F_SUB: return c->fa < c->fb;
    case F_LOGIC: return 0;
    default: return c->cf;
    }
}
static inline bool ZF(x86_t *c) { return c->fr == 0; }
static inline bool SF(x86_t *c) { return (c->fr & sbit(c->fsize)) != 0; }
static bool OF(x86_t *c)
{
    uint32_t sb = sbit(c->fsize);
    switch (c->fop)
    {
    case F_ADD: case F_ADC: return ((~(c->fa ^ c->fb) & (c->fa ^ c->fr)) & sb) != 0;
    case F_SUB: case F_SBB: return (((c->fa ^ c->fb) & (c->fa ^ c->fr)) & sb) != 0;
    case F_LOGIC: return 0;
    case F_INC: return c->fr == sb;
    case F_DEC: return c->fr == sb - 1;
    default: return c->of;
    }
}
// For F_RAW (SAHF, POPF, FCOMI) zero, sign and parity cannot be derived from one result, so fb holds
// parity and fr is chosen to give the right zero and sign.
static bool PF(x86_t *c)
{
    if (c->fop == F_RAW) return c->fb;
    return !(__builtin_popcount(c->fr & 0xff) & 1);
}
static bool AF(x86_t *c)
{
    switch (c->fop)
    {
    case F_ADD: case F_SUB: case F_ADC: case F_SBB: return ((c->fa ^ c->fb ^ c->fr) >> 4) & 1;
    case F_INC: return (c->fr & 15) == 0;
    case F_DEC: return (c->fr & 15) == 15;
    default: return 0;
    }
}
static uint32_t get_flags(x86_t *c)
{
    return CF(c) | 2 | PF(c) << 2 | AF(c) << 4 | ZF(c) << 6 | SF(c) << 7 | 0x200 | c->df << 10 | OF(c) << 11;
}
uint32_t x86_flags(x86_t *c) { return get_flags(c); }
static void set_flags(x86_t *c, uint32_t f, bool with_of)
{
    if (with_of) { c->of = (f >> 11) & 1; c->df = (f >> 10) & 1; }
    else c->of = OF(c);
    c->cf = f & 1;
    c->fb = (f >> 2) & 1;
    c->fsize = 4;
    c->fr = (f & 0x40) ? 0 : (f & 0x80) ? 0x80000000u : 1;
    c->fop = F_RAW;
}

static bool cond(x86_t *c, int n)
{
    bool v;
    if (c->fkind == (F_SUB | 4 << 8))                    // after CMP or SUB of 32 bits, by far the most common
    {
        switch (n >> 1)
        {
        case 1: return (c->fa < c->fb) ^ (n & 1);
        case 2: return (c->fr == 0) ^ (n & 1);
        case 3: return (c->fa <= c->fb) ^ (n & 1);
        case 4: return ((int32_t)c->fr < 0) ^ (n & 1);
        case 6: return ((int32_t)c->fa < (int32_t)c->fb) ^ (n & 1);
        case 7: return ((int32_t)c->fa <= (int32_t)c->fb) ^ (n & 1);
        }
    }
    switch (n >> 1)
    {
    case 0: v = OF(c); break;
    case 1: v = CF(c); break;
    case 2: v = ZF(c); break;
    case 3: v = CF(c) || ZF(c); break;
    case 4: v = SF(c); break;
    case 5: v = PF(c); break;
    case 6: v = SF(c) != OF(c); break;
    default: v = ZF(c) || SF(c) != OF(c); break;
    }
    return v ^ (n & 1);
}

static inline uint32_t setf(x86_t *c, int op, uint32_t a, uint32_t b, uint32_t r, int s)
{
    c->fkind = op | s << 8; c->fa = a; c->fb = b; c->fr = r;
    return r;
}

static inline __attribute__((always_inline)) uint32_t alu_op(x86_t *c, int op, uint32_t a, uint32_t b, int s)
{
    uint32_t m = mask(s);
    switch (op)
    {
    case 0: return setf(c, F_ADD, a, b, (a + b) & m, s);
    case 1: return setf(c, F_LOGIC, a, b, a | b, s);
    case 2: { uint32_t cy = CF(c); uint64_t t = (uint64_t)a + b + cy; c->cf = t > m; return setf(c, F_ADC, a, b, t & m, s); }
    case 3: { uint32_t cy = CF(c); c->cf = (uint64_t)a < (uint64_t)b + cy; return setf(c, F_SBB, a, b, (a - b - cy) & m, s); }
    case 4: return setf(c, F_LOGIC, a, b, a & b, s);
    case 5: case 7: return setf(c, F_SUB, a, b, (a - b) & m, s);
    default: return setf(c, F_LOGIC, a, b, a ^ b, s);
    }
}

static uint32_t alu(x86_t *c, int op, uint32_t a, uint32_t b, int s) { return alu_op(c, op, a, b, s); }

static inline uint32_t incdec(x86_t *c, uint32_t a, bool dec, int s)
{
    c->cf = CF(c);
    return dec ? setf(c, F_DEC, a, 1, (a - 1) & mask(s), s) : setf(c, F_INC, a, 1, (a + 1) & mask(s), s);
}

static uint32_t shift(x86_t *c, int op, uint32_t a, uint32_t n, int s)
{
    uint32_t bits = s * 8, m = mask(s), r = a, cf = CF(c), of = 0;
    n &= 31;
    if (!n) return a;
    if (op < 4) // rotates leave zero, sign and parity alone
    {
        uint32_t f = get_flags(c);
        if (op == 0) { n %= bits; if (n) r = ((a << n) | (a >> (bits - n))) & m; cf = r & 1; of = ((r >> (bits - 1)) ^ cf) & 1; }
        else if (op == 1) { n %= bits; if (n) r = ((a >> n) | (a << (bits - n))) & m; cf = (r >> (bits - 1)) & 1; of = ((r >> (bits - 1)) ^ (r >> (bits - 2))) & 1; }
        else if (op == 2) { n %= bits + 1; while (n--) { uint32_t o = (r >> (bits - 1)) & 1; r = ((r << 1) | cf) & m; cf = o; } of = ((r >> (bits - 1)) ^ cf) & 1; }
        else { n %= bits + 1; of = ((r >> (bits - 1)) ^ cf) & 1; while (n--) { uint32_t o = r & 1; r = (r >> 1) | (cf << (bits - 1)); cf = o; } }
        set_flags(c, (f & ~0x801u) | cf | of << 11, true);
        return r;
    }
    if (op == 5) { cf = (a >> (n - 1)) & 1; r = a >> n; of = (a >> (bits - 1)) & 1; if (n > bits) cf = r = 0; }
    else if (op == 7) { int32_t v = sx(a, s); cf = (v >> (n - 1)) & 1; r = (v >> n) & m; }
    else { cf = n <= bits ? (uint32_t)(((uint64_t)a << n) >> bits) & 1 : 0; r = ((uint64_t)a << n) & m; of = ((r >> (bits - 1)) ^ cf) & 1; }
    c->cf = cf; c->of = of;
    return setf(c, F_EXPL, a, n, r, s);
}

void x86_push(x86_t *c, uint32_t v) { c->r[ESP] -= 4; W32(c->r[ESP], v); }
static inline uint32_t pop(x86_t *c) { uint32_t v = R32(c->r[ESP]); c->r[ESP] += 4; return v; }

// ---- decoding

typedef struct { uint32_t mod, reg, rm, ea; } modrm_t;

// x86_run reads an instruction through a pointer; these take the next bytes of it and move the pointer on
typedef const uint8_t *code_t;
#define FETCH8() (*ip++)
static inline uint32_t fetch16(code_t *ip) { uint32_t v = load16(*ip); *ip += 2; return v; }
static inline uint32_t fetch32(code_t *ip) { uint32_t v = load32(*ip); *ip += 4; return v; }
#define FETCHI(s) ((s) == 4 ? fetch32(&ip) : (s) == 1 ? FETCH8() : fetch16(&ip))

static inline __attribute__((always_inline)) modrm_t modrm(x86_t *c, code_t *at, uint32_t seg)
{
    code_t ip = *at;
    uint32_t b = *ip++;
    modrm_t m = {b >> 6, (b >> 3) & 7, b & 7, 0};
    if (m.mod != 3)
    {
        uint32_t a;
        if (m.rm == 4)
        {
            uint32_t s = *ip++, i = (s >> 3) & 7, bs = s & 7;
            a = (bs == 5 && m.mod == 0) ? fetch32(&ip) : c->r[bs];
            if (i != 4) a += c->r[i] << (s >> 6);
        }
        else if (m.rm == 5 && m.mod == 0) a = fetch32(&ip);
        else a = c->r[m.rm];
        if (m.mod == 1) a += (int8_t)*ip++;
        else if (m.mod == 2) a += fetch32(&ip);
        m.ea = a + seg;
    }
    *at = ip;
    return m;
}
static inline uint32_t getrm(x86_t *c, modrm_t *m, int s) { return m->mod == 3 ? RR(c, m->rm, s) : RM(m->ea, s); }
static inline void setrm(x86_t *c, modrm_t *m, uint32_t v, int s) { if (m->mod == 3) WR(c, m->rm, v, s); else WM(m->ea, v, s); }

// ---- floating point (kept as doubles; 80-bit values are converted when loaded and stored)

#define ST(i) c->st[(c->top + (i)) & 7]
static inline void fpush(x86_t *c, double v) { c->top = (c->top - 1) & 7; c->st[c->top] = v; }
static inline double fpop(x86_t *c) { double v = c->st[c->top]; c->top = (c->top + 1) & 7; return v; }

static double rd80(uint32_t a)
{
    uint64_t m = R32(a) | (uint64_t)R32(a + 4) << 32;
    uint32_t e = R16(a + 8);
    double v = m ? ((e & 0x7fff) == 0x7fff ? ((m << 1) ? NAN : INFINITY) : ldexp((double)m, (int)(e & 0x7fff) - 16383 - 63)) : 0.0;
    return e & 0x8000 ? -v : v;
}
static void wr80(uint32_t a, double v)
{
    uint64_t m = 0;
    uint32_t e = signbit(v) ? 0x8000 : 0;
    if (isnan(v)) { m = 0xC000000000000000ull; e |= 0x7fff; }
    else if (isinf(v)) { m = 0x8000000000000000ull; e |= 0x7fff; }
    else if (v != 0)
    {
        int x;
        double f = frexp(fabs(v), &x);
        m = (uint64_t)ldexp(f, 64);
        e |= x - 1 + 16383;
    }
    W32(a, m); W32(a + 4, m >> 32); W16(a + 8, e);
}
static double fround(x86_t *c, double v)
{
    switch ((c->fcw >> 10) & 3)
    {
    case 0: { double r = floor(v), d = v - r; return d > 0.5 || (d == 0.5 && fmod(r, 2) != 0) ? r + 1 : r; }
    case 1: return floor(v);
    case 2: return ceil(v);
    default: return trunc(v);
    }
}
static double rf32(uint32_t a) { uint32_t v = R32(a); float f; memcpy(&f, &v, 4); return f; }
static double rf64(uint32_t a) { uint32_t v[2] = {R32(a), R32(a + 4)}; double f; memcpy(&f, v, 8); return f; }
static void wf32(uint32_t a, double v) { float f = (float)v; uint32_t x; memcpy(&x, &f, 4); W32(a, x); }
static void wf64(uint32_t a, double v) { uint32_t x[2]; memcpy(x, &v, 8); W32(a, x[0]); W32(a + 4, x[1]); }
static int64_t toint(x86_t *c, double v, int bits)
{
    double r = fround(c, v), lim = ldexp(1, bits - 1);
    if (!(r >= -lim && r < lim)) return (int64_t)((uint64_t)-1 << (bits - 1));
    return (int64_t)r;
}
static void fcmp(x86_t *c, double a, double b)
{
    c->fsw &= ~0x4500;
    if (isnan(a) || isnan(b)) c->fsw |= 0x4500;
    else if (a < b) c->fsw |= 0x0100;
    else if (a == b) c->fsw |= 0x4000;
}
static void fcmpi(x86_t *c, double a, double b)
{
    fcmp(c, a, b);
    set_flags(c, (get_flags(c) & 0x400) | ((c->fsw >> 8) & 0x45), true);
}
static double farith(int op, double a, double b)
{
    switch (op)
    {
    case 0: return a + b;
    case 1: return a * b;
    case 4: return a - b;
    case 5: return b - a;
    case 6: return a / b;
    default: return b / a;
    }
}
static uint32_t fstatus(x86_t *c) { return (c->fsw & ~0x3800) | c->top << 11; }

static bool fpu(x86_t *c, int op, modrm_t m)
{
    int i = m.rm;
    if (m.mod != 3)
    {
        uint32_t a = m.ea;
        double v;
        switch (op)
        {
        case 0: case 2: case 4: case 6:
            v = op == 0 ? rf32(a) : op == 2 ? (double)(int32_t)R32(a) : op == 4 ? rf64(a) : (double)(int16_t)R16(a);
            if (m.reg == 2 || m.reg == 3) { fcmp(c, ST(0), v); if (m.reg == 3) fpop(c); }
            else ST(0) = farith(m.reg, ST(0), v);
            return true;
        case 1:
            switch (m.reg)
            {
            case 0: fpush(c, rf32(a)); return true;
            case 2: wf32(a, ST(0)); return true;
            case 3: wf32(a, fpop(c)); return true;
            case 4: c->fcw = R16(a); return true;
            case 5: c->fcw = R16(a); return true;
            case 6: x86_copy_in(a, 0, 28); W32(a, 0xffff0000u | c->fcw); W32(a + 4, 0xffff0000u | fstatus(c)); W32(a + 8, 0xffffffffu); return true;
            case 7: W16(a, c->fcw); return true;
            }
            return false;
        case 3:
            switch (m.reg)
            {
            case 0: fpush(c, (int32_t)R32(a)); return true;
            case 2: W32(a, toint(c, ST(0), 32)); return true;
            case 3: W32(a, toint(c, fpop(c), 32)); return true;
            case 5: fpush(c, rd80(a)); return true;
            case 7: wr80(a, fpop(c)); return true;
            }
            return false;
        case 5:
            switch (m.reg)
            {
            case 0: fpush(c, rf64(a)); return true;
            case 2: wf64(a, ST(0)); return true;
            case 3: wf64(a, fpop(c)); return true;
            case 7: W16(a, fstatus(c)); return true;
            }
            return false;
        default:
            switch (m.reg)
            {
            case 0: fpush(c, (int16_t)R16(a)); return true;
            case 2: W16(a, toint(c, ST(0), 16)); return true;
            case 3: W16(a, toint(c, fpop(c), 16)); return true;
            case 5: fpush(c, (double)(int64_t)(R32(a) | (uint64_t)R32(a + 4) << 32)); return true;
            case 7: { int64_t t = toint(c, fpop(c), 64); W32(a, t); W32(a + 4, t >> 32); return true; }
            }
            return false;
        }
    }
    double a = ST(0), b = ST(i);
    switch (op)
    {
    case 0:
        if (m.reg == 2 || m.reg == 3) { fcmp(c, a, b); if (m.reg == 3) fpop(c); }
        else ST(0) = farith(m.reg, a, b);
        return true;
    case 1:
        if (m.reg == 0) { fpush(c, b); return true; }
        if (m.reg == 1) { ST(0) = b; ST(i) = a; return true; }
        switch (m.reg << 3 | i)
        {
        case 020: return true;
        case 040: ST(0) = -a; return true;
        case 041: ST(0) = fabs(a); return true;
        case 044: fcmp(c, a, 0); return true;
        case 045: // FXAM
            c->fsw &= ~0x4700;
            if (signbit(a)) c->fsw |= 0x200;
            c->fsw |= isnan(a) ? 0x100 : isinf(a) ? 0x500 : a == 0 ? 0x4000 : 0x400;
            return true;
        case 050: fpush(c, 1); return true;
        case 051: fpush(c, 3.32192809488736234787); return true;
        case 052: fpush(c, 1.44269504088896340736); return true;
        case 053: fpush(c, 3.14159265358979323846); return true;
        case 054: fpush(c, 0.30102999566398119521); return true;
        case 055: fpush(c, 0.69314718055994530942); return true;
        case 056: fpush(c, 0); return true;
        case 060: ST(0) = exp2(a) - 1; return true;
        case 061: fpop(c); ST(0) = ST(0) * log2(a); return true;
        case 062: ST(0) = tan(a); fpush(c, 1); c->fsw &= ~0x400; return true;
        case 063: fpop(c); ST(0) = atan2(ST(0), a); return true;
        case 065: case 070: // FPREM1, FPREM
        {
            double d = ST(1), q = (m.reg << 3 | i) == 070 ? trunc(a / d) : rint(a / d);
            ST(0) = (m.reg << 3 | i) == 070 ? fmod(a, d) : remainder(a, d);
            uint32_t n = (uint32_t)fmod(fabs(q), 8);
            c->fsw &= ~0x4700;
            c->fsw |= (n & 1) << 9 | (n & 2) << 13 | (n & 4) << 6;
            return true;
        }
        case 066: c->top = (c->top - 1) & 7; return true;
        case 067: c->top = (c->top + 1) & 7; return true;
        case 071: fpop(c); ST(0) = ST(0) * log2(a + 1); return true;
        case 072: ST(0) = sqrt(a); return true;
        case 073: ST(0) = sin(a); fpush(c, cos(a)); c->fsw &= ~0x400; return true;
        case 074: ST(0) = fround(c, a); return true;
        case 075: ST(0) = ldexp(a, (int)trunc(ST(1))); return true;
        case 076: ST(0) = sin(a); c->fsw &= ~0x400; return true;
        case 077: ST(0) = cos(a); c->fsw &= ~0x400; return true;
        }
        return false;
    case 2:
        if (m.reg == 5 && i == 1) { fcmp(c, a, b); fpop(c); fpop(c); return true; }
        return false;
    case 3:
        if (m.reg == 4 && i == 2) { c->fsw = 0; return true; }
        if (m.reg == 4 && i == 3) { c->fcw = 0x37f; c->fsw = 0; c->top = 0; return true; }
        if (m.reg == 4) return true;
        if (m.reg == 5 || m.reg == 6) { fcmpi(c, a, b); return true; }
        return false;
    case 4: case 6:
        if (op == 6 && m.reg == 3 && i == 1) { fcmp(c, a, b); fpop(c); fpop(c); return true; }
        if (m.reg == 2 || m.reg == 3) return false;
        // Here FSUB and FSUBR trade places in the encoding, which makes it st(0) op st(i) again
        ST(i) = farith(m.reg, a, b);
        if (op == 6) fpop(c);
        return true;
    case 5:
        if (m.reg == 0) return true;
        if (m.reg == 2) { ST(i) = a; return true; }
        if (m.reg == 3) { ST(i) = a; fpop(c); return true; }
        if (m.reg == 4 || m.reg == 5) { fcmp(c, a, b); if (m.reg == 5) fpop(c); return true; }
        return false;
    default:
        if (m.reg == 4 && i == 0) { WR(c, EAX, fstatus(c), 2); return true; }
        if (m.reg == 5 || m.reg == 6) { fcmpi(c, a, b); fpop(c); return true; }
        return false;
    }
}

// ---- string instructions

static void strop(x86_t *c, int op, int s, int rep, uint32_t seg)
{
    int32_t d = c->df ? -s : s;
    uint32_t n = rep ? c->r[ECX] : 1;
    if (!n) return;
    if (!c->df && (op == 0xA4 || op == 0xAA))
    {
        uint32_t len = n * s, from = c->r[ESI] + seg, to = c->r[EDI];
        if (!x86_valid(to, len) || (op == 0xA4 && !x86_valid(from, len))) { fail("bad string address", to); return; }
        static uint8_t piece[4096];
        if (op == 0xA4)
        {
            if (to <= from || to >= from + len)
                for (uint32_t i = 0; i < len;)
                {
                    uint32_t k = len - i < sizeof piece ? len - i : sizeof piece;
                    x86_copy_out(piece, from + i, k);
                    x86_copy_in(to + i, piece, k);
                    i += k;
                }
            else for (uint32_t i = 0; i < len; i += s) WM(to + i, RM(from + i, s), s);
            c->r[ESI] += len;
        }
        else
        {
            uint32_t k = 0;
            for (; k < sizeof piece && k < len; k += s) memcpy(piece + k, &c->r[EAX], s);
            for (uint32_t i = 0; i < len; i += k) x86_copy_in(to + i, piece, len - i < k ? len - i : k);
        }
        c->r[EDI] += len;
        if (rep) c->r[ECX] = 0;
        return;
    }
    while (n--)
    {
        switch (op)
        {
        case 0xA4: WM(c->r[EDI], RM(c->r[ESI] + seg, s), s); c->r[ESI] += d; c->r[EDI] += d; break;
        case 0xAA: WM(c->r[EDI], c->r[EAX], s); c->r[EDI] += d; break;
        case 0xAC: WR(c, EAX, RM(c->r[ESI] + seg, s), s); c->r[ESI] += d; break;
        case 0xA6: alu(c, 7, RM(c->r[ESI] + seg, s), RM(c->r[EDI], s), s); c->r[ESI] += d; c->r[EDI] += d; break;
        default: alu(c, 7, RR(c, EAX, s), RM(c->r[EDI], s), s); c->r[EDI] += d; break;
        }
        if (rep) c->r[ECX]--;
        if ((op == 0xA6 || op == 0xAE) && rep && ZF(c) != (rep == 0xF3)) break;
        if (x86m.stop) break;
    }
}

static void muldiv(x86_t *c, modrm_t *m, int s)
{
    uint32_t v = getrm(c, m, s), a = c->r[EAX];
    if (m->reg == 4 || m->reg == 5)
    {
        uint64_t r = m->reg == 4 ? (uint64_t)RR(c, EAX, s) * v : (uint64_t)((int64_t)sx(a, s) * sx(v, s));
        if (s == 1) WR(c, EAX, r, 2);
        else { WR(c, EAX, r, s); WR(c, EDX, r >> (s * 8), s); }
        uint32_t lo = r & mask(s);
        c->cf = c->of = m->reg == 4 ? (r >> (s * 8)) != 0 : (int64_t)r != sx(lo, s);
        setf(c, F_EXPL, 0, 0, lo, s);
        return;
    }
    if (!v) { fail("divide by zero", c->eip); return; }
    uint64_t n = s == 1 ? (a & 0xffff) : s == 2 ? (a & 0xffff) | (c->r[EDX] & 0xffff) << 16 : a | (uint64_t)c->r[EDX] << 32;
    uint64_t q, r;
    if (m->reg == 6) { q = n / v; r = n % v; }
    else
    {
        int64_t sn = s == 1 ? (int16_t)n : s == 2 ? (int32_t)n : (int64_t)n, sv = sx(v, s);
        if (sv == -1) { q = 0 - (uint64_t)sn; r = 0; }
        else { q = sn / sv; r = sn % sv; }
    }
    if (s == 1) WR(c, EAX, (q & 0xff) | (r & 0xff) << 8, 2);
    else { WR(c, EAX, q, s); WR(c, EDX, r, s); }
}

static bool op0f(x86_t *c, code_t *at, int s, uint32_t seg)      // all but the jumps
{
    uint32_t op = *(*at)++;
    modrm_t m;
    if ((op & 0xf0) == 0x90) { m = modrm(c, at, seg); setrm(c, &m, cond(c, op & 15), 1); return true; }
    if ((op & 0xf8) == 0xc8) { c->r[op & 7] = __builtin_bswap32(c->r[op & 7]); return true; }
    if ((op & 0xf0) == 0x40) { m = modrm(c, at, seg); uint32_t v = getrm(c, &m, s); if (cond(c, op & 15)) WR(c, m.reg, v, s); return true; }
    switch (op)
    {
    case 0xA0: x86_push(c, 0x3b); return true;
    case 0xA1: pop(c); return true;
    case 0xA8: x86_push(c, 0x2b); return true;
    case 0xA9: pop(c); return true;
    case 0xA2: // CPUID: an early Pentium without MMX
        if (c->r[EAX] == 0) { c->r[EAX] = 1; c->r[EBX] = 0x756e6547; c->r[EDX] = 0x49656e69; c->r[ECX] = 0x6c65746e; }
        else { c->r[EAX] = 0x52c; c->r[EBX] = c->r[ECX] = 0; c->r[EDX] = 0x11; }
        return true;
    case 0x31: c->r[EAX] = c->count; c->r[EDX] = c->count >> 32; return true;
    case 0xAF: case 0xA4: case 0xA5: case 0xAC: case 0xAD: case 0xA3: case 0xAB: case 0xB3: case 0xBB: case 0xBA:
    case 0xB6: case 0xB7: case 0xBE: case 0xBF: case 0xBC: case 0xBD: break;
    default: return false;
    }
    m = modrm(c, at, seg);
    switch (op)
    {
    case 0xAF:
    {
        int64_t r = (int64_t)sx(RR(c, m.reg, s), s) * sx(getrm(c, &m, s), s);
        uint32_t lo = r & mask(s);
        c->cf = c->of = r != sx(lo, s);
        WR(c, m.reg, setf(c, F_EXPL, 0, 0, lo, s), s);
        return true;
    }
    case 0xB6: WR(c, m.reg, getrm(c, &m, 1), s); return true;
    case 0xB7: WR(c, m.reg, getrm(c, &m, 2), s); return true;
    case 0xBE: WR(c, m.reg, sx(getrm(c, &m, 1), 1), s); return true;
    case 0xBF: WR(c, m.reg, sx(getrm(c, &m, 2), 2), s); return true;
    case 0xBC: case 0xBD:
    {
        uint32_t v = getrm(c, &m, s);
        c->cf = c->of = 0;
        setf(c, F_EXPL, 0, 0, v, s);
        if (v) WR(c, m.reg, op == 0xBC ? __builtin_ctz(v) : 31 - __builtin_clz(v), s);
        return true;
    }
    case 0xA4: case 0xA5: case 0xAC: case 0xAD:
    {
        uint32_t a = getrm(c, &m, s), b = RR(c, m.reg, s), n = ((op & 1) ? c->r[ECX] : *(*at)++) & 31, r, bits = s * 8;
        if (!n) return true;
        if (n > bits) return false;
        if (op < 0xA8) { r = (a << n | (n < 32 ? b >> (bits - n) : 0)) & mask(s); c->cf = (a >> (bits - n)) & 1; }
        else { r = (a >> n | b << (bits - n)) & mask(s); c->cf = (a >> (n - 1)) & 1; }
        c->of = ((r ^ a) & sbit(s)) != 0;
        setrm(c, &m, setf(c, F_EXPL, 0, 0, r, s), s);
        return true;
    }
    default: // BT, BTS, BTR, BTC
    {
        uint32_t n = op == 0xBA ? *(*at)++ : RR(c, m.reg, s), k = op == 0xBA ? m.reg & 3 : (op >> 3) & 3, bits = s * 8;
        if (op != 0xBA && m.mod != 3) m.ea += (sx(n, s) >> (s == 4 ? 5 : 4)) * s;
        n &= bits - 1;
        uint32_t a = getrm(c, &m, s), f = get_flags(c);
        set_flags(c, (f & ~1u) | ((a >> n) & 1), true);
        if (k == 1) a |= 1u << n; else if (k == 2) a &= ~(1u << n); else if (k == 3) a ^= 1u << n;
        if (k) setrm(c, &m, a, s);
        return true;
    }
    }
}

void x86_init(x86_t *c)
{
    memset(c, 0, sizeof *c);
    c->fcw = 0x37f;
    c->fr = 1;
    c->fsize = 4;
}

// Which first bytes are followed by a mod/reg/rm byte
#define Y4 1, 1, 1, 1
#define N4 0, 0, 0, 0
static const uint8_t has_modrm[256] = {
    Y4, N4, Y4, N4, Y4, N4, Y4, N4, Y4, N4, Y4, N4, Y4, N4, Y4, N4, N4, N4, N4, N4, N4, N4, N4, N4,                 // 00 to 5F
    N4, N4, 0, 1, 0, 1, N4, N4, N4, N4, N4, Y4, Y4, Y4, Y4, N4, N4, N4, N4, N4, N4, N4, N4, N4, N4, N4, N4,         // 60 to BF
    1, 1, 0, 0, 0, 0, 1, 1, N4, N4, Y4, N4, Y4, Y4, N4, N4, N4, N4, N4, 0, 0, 1, 1, N4, 0, 0, 1, 1,                 // C0 to FF
};

#define GUEST(p) ((uint32_t)(uintptr_t)(p) + bias)

// Runs the instruction at `ip`, whatever it is. Returns where the next one is, or 0 with its address in c->eip
static __attribute__((noinline)) code_t any(x86_t *c, code_t ip, uint32_t bias)
{
    const code_t first = ip;
    uint32_t seg = 0, a, b, op = *ip++;
    int os = 4, rep = 0;
    modrm_t m;
#define s ((op & 1) ? os : 1)
again:
    if (has_modrm[op]) m = modrm(c, &ip, seg);
    switch (op)
    {
    case 0x66: os = 2; op = *ip++; goto again;
    case 0xF2: case 0xF3: rep = op; op = *ip++; goto again;
    case 0x64: seg = c->fs_base; op = *ip++; goto again;
    case 0x2E: case 0x3E: case 0x26: case 0x36: case 0x65: case 0xF0: op = *ip++; goto again;

    // The eight two-operand instructions, once for bytes, once for 32 bits and once for the rest
#define ALU(k) \
    case k << 3: a = alu_op(c, k, getrm(c, &m, 1), RR(c, m.reg, 1), 1); if (k != 7) setrm(c, &m, a, 1); break; \
    case k << 3 | 2: a = alu_op(c, k, RR(c, m.reg, 1), getrm(c, &m, 1), 1); if (k != 7) WR(c, m.reg, a, 1); break; \
    case k << 3 | 1: \
        if (os == 4) { a = alu_op(c, k, getrm(c, &m, 4), c->r[m.reg], 4); if (k != 7) setrm(c, &m, a, 4); } \
        else { a = alu(c, k, getrm(c, &m, 2), RR(c, m.reg, 2), 2); if (k != 7) setrm(c, &m, a, 2); } \
        break; \
    case k << 3 | 3: \
        if (os == 4) { a = alu_op(c, k, c->r[m.reg], getrm(c, &m, 4), 4); if (k != 7) c->r[m.reg] = a; } \
        else { a = alu(c, k, RR(c, m.reg, 2), getrm(c, &m, 2), 2); if (k != 7) WR(c, m.reg, a, 2); } \
        break; \
    case k << 3 | 4: case k << 3 | 5: b = FETCHI(s); a = alu(c, k, RR(c, EAX, s), b, s); if (k != 7) WR(c, EAX, a, s); break;
    ALU(0) ALU(1) ALU(2) ALU(3) ALU(4) ALU(5) ALU(6) ALU(7)
    case 0x06: case 0x0E: case 0x16: case 0x1E: x86_push(c, op == 0x0E ? 0x23 : 0x2b); break;
    case 0x07: case 0x17: case 0x1F: pop(c); break;
    case 0x0F:
        if ((*ip & 0xf0) == 0x80) { b = FETCH8(); a = fetch32(&ip); if (cond(c, b & 15)) ip += (int32_t)a; return ip; }
        if (!op0f(c, &ip, os, seg)) goto bad;
        break;
    case 0x40 ... 0x47: WR(c, op & 7, incdec(c, RR(c, op & 7, os), false, os), os); break;
    case 0x48 ... 0x4F: WR(c, op & 7, incdec(c, RR(c, op & 7, os), true, os), os); break;
    case 0x50 ... 0x57:
        if (os == 2) { a = c->r[op & 7]; c->r[ESP] -= 2; W16(c->r[ESP], a); }
        else { a = c->r[op & 7]; W32(c->r[ESP] -= 4, a); }
        break;
    case 0x58 ... 0x5F:
        if (os == 2) { a = R16(c->r[ESP]); c->r[ESP] += 2; WR(c, op & 7, a, 2); }
        else { a = pop(c); c->r[op & 7] = a; }
        break;
    case 0x60: a = c->r[ESP]; for (int i = 0; i < 8; i++) x86_push(c, i == ESP ? a : c->r[i]); break;
    case 0x61: for (int i = 7; i >= 0; i--) { a = pop(c); if (i != ESP) c->r[i] = a; } break;
    case 0x68: a = FETCHI(os); if (os == 2) goto bad; x86_push(c, a); break;
    case 0x6A: x86_push(c, (int8_t)FETCH8()); break;
    case 0x69: case 0x6B:
    {
        a = getrm(c, &m, os);
        b = op == 0x6B ? (uint32_t)(int8_t)FETCH8() : FETCHI(os);
        int64_t r = (int64_t)sx(a, os) * sx(b, os);
        a = r & mask(os);
        c->cf = c->of = r != sx(a, os);
        WR(c, m.reg, setf(c, F_EXPL, 0, 0, a, os), os);
        break;
    }
    case 0x74: a = (int8_t)FETCH8(); if (ZF(c)) ip += (int32_t)a; return ip;
    case 0x75: a = (int8_t)FETCH8(); if (!ZF(c)) ip += (int32_t)a; return ip;
    case 0x70 ... 0x73: case 0x76 ... 0x7F: a = (int8_t)FETCH8(); if (cond(c, op & 15)) ip += (int32_t)a; return ip;
    case 0x80: case 0x81: case 0x83:
        b = op == 0x83 ? (uint32_t)(int8_t)FETCH8() & mask(s) : FETCHI(s);
        a = alu(c, m.reg, getrm(c, &m, s), b, s);
        if (m.reg != 7) setrm(c, &m, a, s);
        break;
    case 0x84: case 0x85: alu(c, 4, getrm(c, &m, s), RR(c, m.reg, s), s); break;
    case 0x86: case 0x87: a = getrm(c, &m, s); b = RR(c, m.reg, s); setrm(c, &m, b, s); WR(c, m.reg, a, s); break;
    case 0x88: setrm(c, &m, RR(c, m.reg, 1), 1); break;
    case 0x89: if (os == 4) setrm(c, &m, c->r[m.reg], 4); else setrm(c, &m, RR(c, m.reg, 2), 2); break;
    case 0x8A: WR(c, m.reg, getrm(c, &m, 1), 1); break;
    case 0x8B: if (os == 4) c->r[m.reg] = getrm(c, &m, 4); else WR(c, m.reg, getrm(c, &m, 2), 2); break;
    case 0x8C: setrm(c, &m, m.reg == 1 ? 0x23 : 0x2b, m.mod == 3 ? os : 2); break;
    case 0x8D: if (m.mod == 3) goto bad; WR(c, m.reg, m.ea - seg, os); break;
    case 0x8E: break;
    case 0x8F: a = pop(c); setrm(c, &m, a, 4); break;
    case 0x90: break;
    case 0x91 ... 0x97: a = RR(c, EAX, os); b = RR(c, op & 7, os); WR(c, EAX, b, os); WR(c, op & 7, a, os); break;
    case 0x98: if (os == 4) c->r[EAX] = (int16_t)c->r[EAX]; else WR(c, EAX, (int8_t)c->r[EAX], 2); break;
    case 0x99: WR(c, EDX, sx(RR(c, EAX, os), os) < 0 ? 0xffffffffu : 0, os); break;
    case 0x9B: break;
    case 0x9C: x86_push(c, get_flags(c)); break;
    case 0x9D: set_flags(c, pop(c), true); break;
    case 0x9E: set_flags(c, RR(c, 4, 1), false); break;
    case 0x9F: WR(c, 4, get_flags(c), 1); break;
    case 0xA0: case 0xA1: a = fetch32(&ip); WR(c, EAX, RM(a + seg, s), s); break;
    case 0xA2: case 0xA3: a = fetch32(&ip); WM(a + seg, RR(c, EAX, s), s); break;
    case 0xA4: case 0xA5: case 0xA6: case 0xA7: case 0xAA: case 0xAB: case 0xAC: case 0xAD: case 0xAE: case 0xAF:
        strop(c, op & ~1, s, rep, seg); break;
    case 0xA8: case 0xA9: b = FETCHI(s); alu(c, 4, RR(c, EAX, s), b, s); break;
    case 0xB0 ... 0xB7: WR(c, op & 7, FETCH8(), 1); break;
    case 0xB8 ... 0xBF: WR(c, op & 7, FETCHI(os), os); break;
    case 0xC0: case 0xC1: b = FETCH8(); setrm(c, &m, shift(c, m.reg, getrm(c, &m, s), b, s), s); break;
    case 0xD0: case 0xD1: setrm(c, &m, shift(c, m.reg, getrm(c, &m, s), 1, s), s); break;
    case 0xD2: case 0xD3: setrm(c, &m, shift(c, m.reg, getrm(c, &m, s), c->r[ECX], s), s); break;
    case 0xC2: a = fetch16(&ip); b = pop(c); c->r[ESP] += a; { c->eip = b; return 0; }
    case 0xC3: a = pop(c); { c->eip = a; return 0; }
    case 0xC6: case 0xC7: a = FETCHI(s); setrm(c, &m, a, s); break;
    case 0xC8: a = fetch16(&ip); ip++; x86_push(c, c->r[EBP]); c->r[EBP] = c->r[ESP]; c->r[ESP] -= a; break;
    case 0xC9: c->r[ESP] = c->r[EBP]; c->r[EBP] = pop(c); break;
    case 0xD4: b = FETCH8(); if (!b) goto bad; a = c->r[EAX] & 0xff; WR(c, EAX, (a / b) << 8 | a % b, 2); alu(c, 4, a % b, a % b, 1); break;
    case 0xD5: b = FETCH8(); a = ((c->r[EAX] & 0xff) + ((c->r[EAX] >> 8) & 0xff) * b) & 0xff; WR(c, EAX, a, 2); alu(c, 4, a, a, 1); break;
    case 0xD7: WR(c, EAX, R8(c->r[EBX] + (c->r[EAX] & 0xff)), 1); break;
    case 0xD8 ... 0xDF: if (!fpu(c, op & 7, m)) goto bad; break;
    case 0xE0: case 0xE1: a = (int8_t)FETCH8(); if (--c->r[ECX] && ZF(c) == (op == 0xE1)) ip += (int32_t)a; return ip;
    case 0xE2: a = (int8_t)FETCH8(); if (--c->r[ECX]) ip += (int32_t)a; return ip;
    case 0xE3: a = (int8_t)FETCH8(); if (!c->r[ECX]) ip += (int32_t)a; return ip;
    case 0xE8: a = fetch32(&ip); b = GUEST(ip); W32(c->r[ESP] -= 4, b); { c->eip = b + a; return 0; }
    case 0xE9: a = fetch32(&ip); { c->eip = GUEST(ip) + a; return 0; }
    case 0xEB: a = (int8_t)FETCH8(); ip += (int32_t)a; return ip;
    case 0xF5: a = get_flags(c); set_flags(c, a ^ 1, true); break;
    case 0xF6: case 0xF7:
        if (m.reg < 2) { a = getrm(c, &m, s); b = FETCHI(s); alu(c, 4, a, b, s); }
        else if (m.reg == 2) setrm(c, &m, ~getrm(c, &m, s), s);
        else if (m.reg == 3) setrm(c, &m, alu(c, 5, 0, getrm(c, &m, s), s), s);
        else { c->eip = GUEST(first); muldiv(c, &m, s); }
        break;
    case 0xF8: case 0xF9: a = get_flags(c); set_flags(c, (a & ~1u) | (op & 1), true); break;
    case 0xFA: case 0xFB: break;
    case 0xFC: case 0xFD: c->df = op & 1; break;
    case 0xFE: case 0xFF:
        if (m.reg < 2) { setrm(c, &m, incdec(c, getrm(c, &m, s), m.reg, s), s); break; }
        if (op == 0xFE) goto bad;
        a = getrm(c, &m, 4);
        if (m.reg == 2) { x86_push(c, GUEST(ip)); { c->eip = a; return 0; } }
        else if (m.reg == 4) { c->eip = a; return 0; }
        else if (m.reg == 6) x86_push(c, a);
        else goto bad;
        break;
    default:
    bad:
        fail("instruction not supported", GUEST(first));
    }
#undef s
    return ip;
}

// The address of a memory operand from its mod/reg/rm byte b (mod is not 3)
static inline __attribute__((always_inline)) uint32_t operand(x86_t *c, code_t *at, uint32_t b)
{
    code_t ip = *at;
    uint32_t a, reg = b & 7, scaled = 0;
    if (reg == 4)
    {
        uint32_t sib = *ip++, i = (sib >> 3) & 7;
        reg = sib & 7;
        if (i != 4) scaled = c->r[i] << (sib >> 6);
    }
    a = c->r[reg];
    if (b & 0x40) a += (int8_t)*ip++;
    else if (b & 0x80) a += fetch32(&ip);
    else if (reg == 5) a = fetch32(&ip);
    *at = ip;
    return a + scaled;
}

void x86_run(x86_t *c, uint64_t limit)
{
    static const void *const go[256] = {
        [0x00 ... 0xFF] = &&rest,
        [0x8B] = &&op_8B, [0x89] = &&op_89, [0x8D] = &&op_8D, [0x03] = &&op_03, [0x0B] = &&op_03,
        [0x23] = &&op_03, [0x2B] = &&op_03, [0x33] = &&op_03, [0x3B] = &&op_03, [0x85] = &&op_03,
        [0x01] = &&op_01, [0x09] = &&op_01, [0x21] = &&op_01, [0x29] = &&op_01, [0x31] = &&op_01,
        [0x39] = &&op_01, [0x81] = &&op_01, [0x83] = &&op_01, [0x74] = &&op_74, [0x75] = &&op_75,
        [0x70 ... 0x73] = &&op_70, [0x76 ... 0x7F] = &&op_70, [0xEB] = &&op_EB, [0x50 ... 0x57] = &&op_50,
        [0x58 ... 0x5F] = &&op_58, [0xB8 ... 0xBF] = &&op_B8, [0xC3] = &&op_C3, [0xE8] = &&op_E8,
        [0xE9] = &&op_E9, [0x0F] = &&op_0F, [0x40 ... 0x47] = &&op_40, [0x48 ... 0x4F] = &&op_48, [0x8A] = &&op_8A,
        [0x88] = &&op_88, [0xA8] = &&op_A8, [0xC1] = &&op_C1, [0x9B] = &&op_9B, [0x90] = &&op_9B,
    };
    const uint64_t end = c->count + limit;
    uint32_t left = 0, block = 0;       // instructions are counted down here and added to c->count now and then
    // `ip` points at the program itself, at byte ip - code of its page; ip + bias is its address in the program
    code_t ip = 0, code = 0, first = 0;
    uint32_t pc = c->eip, base = 0, bias = 0;
    uint8_t copy[16];
#define COUNT() (c->count += block - left, block = left)
#define JUMP(to) { pc = (to); if (pc - base > PG - 16) goto enter; ip = code + (pc - base); continue; }

enter:                                  // at address pc: outside the page of the last instruction, or time to stop
    for (;;)
    {
        if (x86m.stop) goto out;
        if (!left)
        {
            COUNT();
            if (c->count >= end) goto out;
            block = left = end - c->count > 1u << 30 ? 1u << 30 : end - c->count;
        }
        if (pc < X86_HLE_BASE) break;
        COUNT();
        c->eip = pc;
        if (pc == X86_RETURN) return;
        first = 0;
        x86_hle(c, pc - X86_HLE_BASE);
        pc = c->eip;
    }
    uint32_t in = pc - X86_BASE;
    if (in < x86m.size && in % PG <= PG - 16)
    {
        x86m.code_page = in / PG;       // stays in memory while we point into it
        code = for_read(in - in % PG);
        base = pc - in % PG;
        ip = code + in % PG;
    }
    else                                // an instruction that may cross into the next page runs from a copy
    {
        if (in >= x86m.size) fail("bad address", pc);
        memset(copy, 0, sizeof copy);
        x86_copy_out(copy, pc, in < x86m.size && x86m.size - in < 16 ? x86m.size - in : 16);
        ip = copy;
        code = (code_t)-(uintptr_t)PG;  // no pointer and no address is in this page
        base = 0x80000000u;
    }
    bias = pc - (uint32_t)(uintptr_t)ip;
    goto run;

    // The common instructions with 32-bit operands are done right here, in as few steps as possible. The kit's
    // compiler keeps this loop in registers only as long as it stays small, so the rest goes through any().
    for (;;)
    {
        if (__builtin_expect((uintptr_t)ip - (uintptr_t)code > PG - 16 || !left || x86m.stop, 0)) { pc = GUEST(ip); goto enter; }
    run:
        left--;
        first = ip;
        uint32_t op = *ip++, a, b, v;
        WATCH(GUEST(ip - 1), 1);
        goto *go[op];
    op_8B:
        b = *ip++;
        if (b >= 0xC0) v = c->r[b & 7]; else { a = operand(c, &ip, b); v = R32(a); }
        c->r[(b >> 3) & 7] = v;
        continue;
    op_89:
        b = *ip++;
        v = c->r[(b >> 3) & 7];
        if (b >= 0xC0) c->r[b & 7] = v; else { a = operand(c, &ip, b); W32(a, v); }
        continue;
    op_8D:
        b = *ip++;
        if (b >= 0xC0) goto rest;
        a = operand(c, &ip, b);
        c->r[(b >> 3) & 7] = a;
        continue;
    op_03:
        b = *ip++;
        if (b >= 0xC0) v = c->r[b & 7]; else { a = operand(c, &ip, b); v = R32(a); }
        a = c->r[(b >> 3) & 7];
        switch (op)
        {
        case 0x03: c->r[(b >> 3) & 7] = setf(c, F_ADD, a, v, a + v, 4); continue;
        case 0x0B: c->r[(b >> 3) & 7] = setf(c, F_LOGIC, a, v, a | v, 4); continue;
        case 0x23: c->r[(b >> 3) & 7] = setf(c, F_LOGIC, a, v, a & v, 4); continue;
        case 0x2B: c->r[(b >> 3) & 7] = setf(c, F_SUB, a, v, a - v, 4); continue;
        case 0x33: c->r[(b >> 3) & 7] = setf(c, F_LOGIC, a, v, a ^ v, 4); continue;
        case 0x3B: setf(c, F_SUB, a, v, a - v, 4); continue;
        default: setf(c, F_LOGIC, a, v, a & v, 4); continue;
        }
    op_01:
        {
        uint32_t to = 0, kind = op >> 3;
        b = *ip++;
        if (b >= 0xC0) a = c->r[b & 7]; else { to = operand(c, &ip, b); a = R32(to); }
        if (op < 0x80) v = c->r[(b >> 3) & 7];
        else
        {
            kind = (b >> 3) & 7;
            if (kind == 2 || kind == 3) goto rest;      // ADC, SBB
            if (op == 0x83) v = (int8_t)*ip++; else v = fetch32(&ip);
        }
        switch (kind)
        {
        case 0: v = setf(c, F_ADD, a, v, a + v, 4); break;
        case 1: v = setf(c, F_LOGIC, a, v, a | v, 4); break;
        case 4: v = setf(c, F_LOGIC, a, v, a & v, 4); break;
        case 5: v = setf(c, F_SUB, a, v, a - v, 4); break;
        case 6: v = setf(c, F_LOGIC, a, v, a ^ v, 4); break;
        default: setf(c, F_SUB, a, v, a - v, 4); continue;
        }
        if (b >= 0xC0) c->r[b & 7] = v; else W32(to, v);
        continue;
        }
    op_74: a = (int8_t)*ip++; if (c->fr == 0) ip += (int32_t)a; continue;
    op_75: a = (int8_t)*ip++; if (c->fr != 0) ip += (int32_t)a; continue;
    op_70: a = (int8_t)*ip++; if (cond(c, op & 15)) ip += (int32_t)a; continue;
    op_EB: a = (int8_t)*ip++; ip += (int32_t)a; continue;
    op_50: v = c->r[op & 7]; a = c->r[ESP] -= 4; W32(a, v); continue;
    op_58: a = c->r[ESP]; c->r[ESP] = a + 4; v = R32(a); c->r[op & 7] = v; continue;
    op_B8: v = fetch32(&ip); c->r[op & 7] = v; continue;
    op_40: c->cf = CF(c); a = c->r[op & 7]; c->r[op & 7] = setf(c, F_INC, a, 1, a + 1, 4); continue;
    op_48: c->cf = CF(c); a = c->r[op & 7]; c->r[op & 7] = setf(c, F_DEC, a, 1, a - 1, 4); continue;
    op_8A:
        b = *ip++;
        if (b >= 0xC0) v = RR(c, b & 7, 1); else { a = operand(c, &ip, b); v = R8(a); }
        WR(c, (b >> 3) & 7, v, 1);
        continue;
    op_88:
        b = *ip++;
        v = RR(c, (b >> 3) & 7, 1);
        if (b >= 0xC0) WR(c, b & 7, v, 1); else { a = operand(c, &ip, b); W8(a, v); }
        continue;
    op_A8: v = *ip++; a = c->r[EAX] & 0xff; setf(c, F_LOGIC, a, v, a & v, 1); continue;
    op_C1:                                  // SHL, SHR, SAR of a register by 1 to 31
        b = *ip++;
        v = *ip++ & 31;
        if (b < 0xC0 || !v || (b & 0x38) < 0x20 || (b & 0x38) == 0x30) goto rest;
        a = c->r[b & 7];
        if ((b & 0x38) == 0x20) { c->cf = (a >> (32 - v)) & 1; pc = a << v; c->of = (pc >> 31) ^ c->cf; }
        else if ((b & 0x38) == 0x28) { c->cf = (a >> (v - 1)) & 1; pc = a >> v; c->of = a >> 31; }
        else { c->cf = (a >> (v - 1)) & 1; pc = (int32_t)a >> v; c->of = 0; }
        c->r[b & 7] = setf(c, F_EXPL, a, v, pc, 4);
        continue;
    op_9B: continue;
    op_C3: a = c->r[ESP]; c->r[ESP] = a + 4; v = R32(a); JUMP(v)
    op_E8: v = fetch32(&ip); b = GUEST(ip); a = c->r[ESP] -= 4; W32(a, b); JUMP(b + v)
    op_E9: v = fetch32(&ip); JUMP(GUEST(ip) + v)
    op_0F:
        if ((*ip & 0xf0) == 0x80) { b = *ip++ & 15; v = fetch32(&ip); if (b == 4 ? c->fr == 0 : cond(c, b)) ip += (int32_t)v; continue; }
        if (*ip == 0x31) COUNT();       // RDTSC reads the count
    rest:
        ip = any(c, first, bias);
        if (!ip) JUMP(c->eip)
    }

out:
    COUNT();
    c->eip = x86m.error && first ? GUEST(first) : pc;       // after an error, the instruction that failed
}
