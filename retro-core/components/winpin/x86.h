// 32-bit x86 user-mode interpreter for the Ultimate Pinball tables.
// Own code (GPL-2). Behaviour from the Intel 64 and IA-32 manual, volume 2.
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>

#define X86_BASE 0x00400000u       // guest address of mem[0] (the EXE's image base)
#define X86_HLE_BASE 0xF0000000u   // calls to X86_HLE_BASE + n go to the host as call n
#define X86_RETURN 0xFFFFFFF0u     // return address that ends x86_run

enum { EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI };

typedef struct
{
    uint32_t r[8];
    uint32_t eip;
    // Flags are worked out only when something reads them
    uint32_t fa, fb, fr;           // operands and result of the last flag-setting operation
    union { struct { uint8_t fop, fsize; }; uint16_t fkind; };    // which operation, operand size in bytes; both
    uint8_t cf, of, df;            // carry and overflow when fop says they are explicit
    double st[8];
    uint8_t top;
    uint16_t fcw, fsw;
    uint32_t fs_base;
    uint64_t count;                // instructions run
} x86_t;

typedef struct
{
    uint8_t *mem, *block;          // the page frames held in memory, and the allocation they lie in
    uint32_t size;                 // size of the program's address space, from X86_BASE
    uint8_t *spare, *spare_block;  // more frames, in memory that x86_mem_lend can give back
    uint32_t frames, frames_used, hand;
    uint32_t frames_kept, frames_spare;
    bool flat;                     // every page has its frame: nothing swaps
    uintptr_t *map;                // page -> where it is in memory, or 0, with two marks in the low bits (x86.c)
    uint8_t *state;                // page -> swapped / changed since
    uint32_t code_page;            // the page the program runs in, which stays in memory
    uint32_t *frame_page;
    void *swap;                    // the working file, as the system at hand knows it
    bool swap_direct;              // on the kit: through FATFS itself
    bool no_swap;                  // the swap file could not be made
    uint32_t page_reads, page_writes;
    uint32_t packs, unpacks, packed_bytes;   // the pool: pages that were tried, that came back, size of those that went in
    bool stop;                     // set by the host to leave x86_run
    const char *error;
    uint32_t error_at;
} x86_mem_t;

extern x86_mem_t x86m;

// Supplied by the host: handles call n; must pop the return address and arguments.
void x86_hle(x86_t *c, uint32_t n);

void x86_init(x86_t *c);
// Runs until the host stops it, X86_RETURN is reached or `limit` instructions have run.
void x86_run(x86_t *c, uint64_t limit);
void x86_push(x86_t *c, uint32_t v);

uint32_t x86_flags(x86_t *c);
#define X86_PAGE 4096u
// `resident` bytes of the `size`-byte address space are held in memory, the rest in the swap file
// (a temporary file when swap_path is 0). resident >= size: everything in memory, no file. `spare` bytes more are
// used as long as there is memory for them and nobody needs it.
bool x86_mem_init(uint32_t size, uint32_t resident, uint32_t spare, const char *swap_path);
// After x86_mem_init: memory for packed pages, between the frames and the swap file. False: goes on without.
bool x86_mem_pool(uint32_t bytes);
// true: sends the pages in the spare memory to the swap file and frees it. false: takes it back if it is there.
void x86_mem_lend(bool away);
void x86_mem_free(void);
bool x86_valid(uint32_t addr, uint32_t len);
void *x86_ptr(uint32_t addr, uint32_t len);
// The same for reading only; 0 when the bytes lie in two pages. Good until the next access to other memory.
const uint8_t *x86_see(uint32_t addr, uint32_t len);
// Whether the page that holds this address was written since the last time this was asked
bool x86_changed(uint32_t addr);
bool x86_get16(uint32_t addr, int16_t *v);
bool x86_copy_out(void *to, uint32_t addr, uint32_t len);
bool x86_copy_in(uint32_t addr, const void *from, uint32_t len);   // from == 0 writes zeros
bool x86_zero(uint32_t addr, uint32_t len);
uint32_t x86_r32(uint32_t addr);
void x86_w32(uint32_t addr, uint32_t v);
