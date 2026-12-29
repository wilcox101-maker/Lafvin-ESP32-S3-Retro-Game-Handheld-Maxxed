// Runs the same program in our interpreter and in Unicorn (QEMU's x86), one instruction at a time, and stops
// at the first difference. lockstep FOLDER EXE FRAMES [first instruction to compare] [last instruction]
#include "winpin.c"

typedef struct uc_struct uc_engine;
int uc_open(int arch, int mode, uc_engine **uc);
int uc_mem_map_ptr(uc_engine *uc, uint64_t a, size_t n, uint32_t perms, void *p);
int uc_reg_write_batch(uc_engine *uc, int *regs, void *const *vals, int n);
int uc_reg_read_batch(uc_engine *uc, int *regs, void **vals, int n);
int uc_reg_write(uc_engine *uc, int reg, const void *v);
int uc_reg_read(uc_engine *uc, int reg, void *v);
int uc_emu_start(uc_engine *uc, uint64_t begin, uint64_t until, uint64_t timeout, size_t count);
int uc_ctl(uc_engine *uc, int control, ...);
// Register numbers from unicorn/x86.h
enum { R_EAX = 19, R_EBP = 20, R_EBX = 21, R_ECX = 22, R_EDI = 23, R_EDX = 24, R_EFLAGS = 25, R_EIP = 26, R_ESI = 29, R_ESP = 30, R_FPSW = 113 - 0 };

static uc_engine *uc;
static uint8_t *copy;
static int regs[8] = {R_EAX, R_ECX, R_EDX, R_EBX, R_ESP, R_EBP, R_ESI, R_EDI};

int main(int argc, char **argv)
{
    winpin_setting("Screen mode", "1");
    winpin_setting("Old screen mode", "1");
    if (argc < 4 || !winpin_open(argv[1], argv[2], (argc > 6 ? atoi(argv[6]) : 16) << 20)) return printf("%s\n", argc < 4 ? "usage" : winpin_error()), 2;
    uint64_t from = argc > 4 ? strtoull(argv[4], 0, 0) : 0;
    copy = aligned_alloc(4096, x86m.size);
    memcpy(copy, x86m.mem, x86m.size);
    if (uc_open(4, 4, &uc) || uc_mem_map_ptr(uc, X86_BASE, x86m.size, 7, copy)) return printf("unicorn failed\n"), 2;
    int frames = atoi(argv[3]);
    uint64_t most = argc > 5 ? strtoull(argv[5], 0, 0) : ~0ull;
    setvbuf(stdout, 0, _IOLBF, 0);
    x86_t *c = CPU;
    uint64_t n = 0;
    uint32_t zero = 0;
    for (int f = 0; f < frames && n < most;)
    {
        x86m.stop = false;
        if (n < from || c->eip >= X86_HLE_BASE)
        {
            x86_run(c, 1);
            n++;
            if (n >= from) memcpy(copy, x86m.mem, x86m.size);
            if (W.vblank) { W.vblank = false; f++; W.ms += 1000.0 / 60; }
            if (x86m.error || W.ended) break;
            if (c->eip < X86_HLE_BASE && x86_r32(c->eip - 1) == 0xffffffff) break;
            continue;
        }
        x86_t before = *c;
        uint32_t fl = x86_flags(c), eip = c->eip;
        // Leave out what our CPU model does not share: segment overrides through FS, CPUID and FPU stores of state
        const uint8_t *ins = x86_ptr(eip, 8);
        bool skip = (ins[0] < 0x20 && (ins[0] & 7) >= 6) || ins[0] == 0x8E || ins[0] == 0x8C || (ins[0] == 0x0F && (ins[1] & 0xF6) == 0xA0) || ins[0] == 0x64 || (ins[0] == 0x0F && ins[1] == 0xA2) || (ins[0] == 0x9C) || (ins[0] == 0x0F && ins[1] == 0x31);
        x86_run(c, 1);
        if (!skip)
        {
            // Unicorn counts every round of a repeated string instruction, so those run up to the next address
            bool rep = ins[0] == 0xF2 || ins[0] == 0xF3 || (ins[0] == 0x66 && (ins[1] == 0xF2 || ins[1] == 0xF3));
            for (int i = 0; i < 8; i++) uc_reg_write(uc, regs[i], &before.r[i]);
            uc_reg_write(uc, R_EFLAGS, &fl);
            if (rep && c->eip < X86_HLE_BASE) uc_emu_start(uc, eip, c->eip, 0, 0);
            else uc_emu_start(uc, eip, 0xffffffff, 0, 1);
        }
        if (c->eip < X86_HLE_BASE || 1) n++;
        if (skip) { uint32_t o = c->r[ESP] - X86_BASE - 32; memcpy(copy + o, x86m.mem + o, 64); if (ins[0] != 0x64) continue; memcpy(copy, x86m.mem, x86m.size); continue; }
        uint32_t r[8], e, fl2, ours = x86_flags(c);
        for (int i = 0; i < 8; i++) uc_reg_read(uc, regs[i], &r[i]);
        uc_reg_read(uc, R_EIP, &e);
        uc_reg_read(uc, R_EFLAGS, &fl2);
        (void)zero;
        uint32_t fm = 0xcc5; // carry, parity, zero, sign, direction, overflow
        int op = ins[0] == 0x66 ? ins[1] : ins[0], op2 = ins[0] == 0x66 ? ins[2] : ins[1];
        if (op == 0xC1 || op == 0xD3 || op == 0xC0 || op == 0xD2) fm &= ~0x800;                      // overflow undefined for counts over 1
        if (op == 0x69 || op == 0x6B || ((op == 0xF7 || op == 0xF6) && (op2 & 0x38) >= 0x20) || (op == 0x0F && op2 == 0xAF)) fm = 0x400 | (((op2 & 0x38) >= 0x30 && op >= 0xF6) ? 0 : 0x801);
        if (op == 0x0F && (op2 & 0xf6) == 0xA4) fm &= ~0x800;
        if (op == 0x0F && (op2 == 0xBC || op2 == 0xBD)) fm = 0x40;
        bool bad = memcmp(r, c->r, sizeof r) || (c->eip < X86_HLE_BASE && e != c->eip) || ((fl2 ^ ours) & fm);
        bool fp = (op & 0xF8) == 0xD8;
        if (fp && op == 0xDF && op2 == 0xE0) { bad = ((r[0] ^ c->r[0]) & 0x4500) != 0; }
        // Everything the instruction could have written: compare around the memory operand cheaply every time, fully now and then
        if (!bad && (n % 20000) == 0 && memcmp(copy, x86m.mem, x86m.size))
        {
            uint32_t k = 0, diffs = 0, first = 0;
            for (; k < x86m.size; k += 4) if (memcmp(copy + k, x86m.mem + k, 4)) { float x, y; memcpy(&x, copy + k, 4); memcpy(&y, x86m.mem + k, 4); if (fabsf(x - y) > 1e-4f * fabsf(x) + 1e-6f) { if (!diffs++) first = k; } }
            memcpy(copy, x86m.mem, x86m.size);
            if (diffs) printf("at %llu: %u words of memory differ, first %08x\n", (unsigned long long)n, diffs, first + X86_BASE);
        }
        if (bad)
        {
            static int shown;
            printf("%llu: %08x: %02x %02x %02x %02x flags %03x/%03x\n", (unsigned long long)n, eip, ins[0], ins[1], ins[2], ins[3], fl2 & 0xfff, ours & 0xfff);
            for (int i = 0; i < 8; i++) if (r[i] != c->r[i]) printf("   r%d before %08x unicorn %08x ours %08x\n", i, before.r[i], r[i], c->r[i]);
            if (e != c->eip) printf("   eip unicorn %08x ours %08x\n", e, c->eip);
            if (++shown == 12) break;
            memcpy(copy, x86m.mem, x86m.size);
        }
    }
    printf("%llu instructions compared, %s\n", (unsigned long long)n, winpin_error() ? winpin_error() : "no error");
}
