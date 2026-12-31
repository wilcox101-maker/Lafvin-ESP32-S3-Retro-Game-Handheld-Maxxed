
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "ppu.h"
#include "snes.h"
#include "types.h"
#include "gw_malloc.h"
#include "snes_perf.h"
/* The device framebuffer is RGB565. */
typedef uint64_t uint64;
typedef uint32_t uint32;
typedef uint16_t uint16;
typedef int16_t int16;
typedef uint8_t uint8;

extern bool g_new_ppu;
static void PpuDrawWholeLine(Ppu *ppu, uint y);

// array for layer definitions per mode:
//   0-7: mode 0-7; 8: mode 1 + l3prio; 9: mode 7 + extbg

//   0-3; layers 1-4; 4: sprites; 5: nonexistent
static const int layersPerMode[10][12] = {
  {4, 0, 1, 4, 0, 1, 4, 2, 3, 4, 2, 3},
  {4, 0, 1, 4, 0, 1, 4, 2, 4, 2, 5, 5},
  {4, 0, 4, 1, 4, 0, 4, 1, 5, 5, 5, 5},
  {4, 0, 4, 1, 4, 0, 4, 1, 5, 5, 5, 5},
  {4, 0, 4, 1, 4, 0, 4, 1, 5, 5, 5, 5},
  {4, 0, 4, 1, 4, 0, 4, 1, 5, 5, 5, 5},
  {4, 0, 4, 4, 0, 4, 5, 5, 5, 5, 5, 5},
  {4, 4, 4, 0, 4, 5, 5, 5, 5, 5, 5, 5},
  {2, 4, 0, 1, 4, 0, 1, 4, 4, 2, 5, 5},
  {4, 4, 1, 4, 0, 4, 1, 5, 5, 5, 5, 5}
};

static const int prioritysPerMode[10][12] = {
  {3, 1, 1, 2, 0, 0, 1, 1, 1, 0, 0, 0},
  {3, 1, 1, 2, 0, 0, 1, 1, 0, 0, 5, 5},
  {3, 1, 2, 1, 1, 0, 0, 0, 5, 5, 5, 5},
  {3, 1, 2, 1, 1, 0, 0, 0, 5, 5, 5, 5},
  {3, 1, 2, 1, 1, 0, 0, 0, 5, 5, 5, 5},
  {3, 1, 2, 1, 1, 0, 0, 0, 5, 5, 5, 5},
  {3, 1, 2, 1, 0, 0, 5, 5, 5, 5, 5, 5},
  {3, 2, 1, 0, 0, 5, 5, 5, 5, 5, 5, 5},
  {1, 3, 1, 1, 2, 0, 0, 1, 0, 0, 5, 5},
  {3, 2, 1, 1, 0, 0, 0, 5, 5, 5, 5, 5}
};

static const int layerCountPerMode[10] = {
  12, 10, 8, 8, 8, 8, 6, 5, 10, 7
};

static const int bitDepthsPerMode[10][4] = {
  {2, 2, 2, 2},
  {4, 4, 2, 5},
  {4, 4, 5, 5},
  {8, 4, 5, 5},
  {8, 2, 5, 5},
  {4, 2, 5, 5},
  {4, 5, 5, 5},
  {8, 5, 5, 5},
  {4, 4, 2, 5},
  {8, 7, 5, 5}
};

static const int spriteSizes[8][2] = {
  {8, 16}, {8, 32}, {8, 64}, {16, 32},
  {16, 64}, {32, 64}, {16, 32}, {16, 32}
};

static void ppu_handlePixel(Ppu* ppu, int x, int y);
static int ppu_getPixel(Ppu* ppu, int x, int y, bool sub, int* r, int* g, int* b);
static uint16_t ppu_getOffsetValue(Ppu* ppu, int col, int row);
static bool PpuMode4HasOpt(Ppu *ppu);
static bool PpuMode2HasOpt(Ppu *ppu);
static uint16_t g_opt_word[2][32];   /* see PpuMode2HasOpt */
static int ppu_getPixelForBgLayer(Ppu* ppu, int x, int y, int layer, bool priority);
static void ppu_handleOPT(Ppu* ppu, int layer, int* lx, int* ly);
static void ppu_calculateMode7Starts(Ppu* ppu, int y);
static int ppu_getPixelForMode7(Ppu* ppu, int x, int layer, bool priority);
static bool ppu_getWindowState(Ppu* ppu, int layer, int x);
static bool ppu_evaluateSprites(Ppu* ppu, int line);
static uint16_t ppu_getVramRemap(Ppu* ppu);
#define SPRITE_PRIO_TO_PRIO(prio, level6) (((prio) * 4 + 2) * 16 + 4 + (level6 ? 2 : 0))
#define SPRITE_PRIO_TO_PRIO_HI(prio) ((prio) * 4 + 2)


#define IS_SCREEN_ENABLED(ppu, sub, layer) (ppu->screenEnabled[sub] & (1 << layer))
#define IS_SCREEN_WINDOWED(ppu, sub, layer) (ppu->screenWindowed[sub] & (1 << layer))
#define IS_MOSAIC_ENABLED(ppu, layer) ((ppu->mosaicEnabled & (1 << layer)))
#define GET_WINDOW_FLAGS(ppu, layer) (ppu->windowsel >> (layer * 4))
enum {
  kWindow1Inversed = 1,
  kWindow1Enabled = 2,
  kWindow2Inversed = 4,
  kWindow2Enabled = 8,
};

Ppu* ppu_init(Snes* snes) {
  /* One PPU on the device (there is no reference emulator to run alongside), so
   * a static instance beats a malloc from the overlay pool. */
  static Ppu *g_ppu; /* LAFVIN kit: only taken when a SNES game runs */
  if (!g_ppu) g_ppu = calloc(1, sizeof(Ppu));
  Ppu* ppu = g_ppu;
  /* SNES overlay only: VRAM in overlay BSS (RAM_EMU) as a static array — frees
   * 64 KB of ITCM for the rc hot subset. The GNW_SNES_CORE guard keeps this
   * array out of the SM overlay (which also compiles ppu.o for shared symbols
   * but has its own PPU and its own tight BSS budget). */
  extern uint16_t *g_ppu_vram;
  /* g_ppu_vram: snes_core.c takes it before everything else, while there is a large piece */
  if (ppu->vram == NULL) {
    ppu->vram = g_ppu_vram;
  }
  ppu->snes = snes;
  return ppu;
}

void ppu_free(Ppu* ppu) {
}


void ppu_reset(Ppu* ppu) {
  {
    Snes *snes = ppu->snes;
    size_t pitch = ppu->renderPitch;
    uint8_t *renderBuffer = ppu->renderBuffer;
    /* vram is a pointer now: the wholesale memset below would throw it away. */
    uint16_t *vram = ppu->vram;
    memset(ppu, 0, sizeof(*ppu));
    ppu->vram = vram;
    memset(ppu->vram, 0, 0x10000);
    ppu->renderBuffer = renderBuffer;
    ppu->renderPitch = (uint32_t)pitch;
    ppu->snes = snes;
  }
  ppu->vramPointer = 0;
  ppu->vramIncrementOnHigh = false;
  ppu->vramIncrement = 1;
  ppu->vramRemapMode = 0;
  ppu->vramReadBuffer = 0;
  memset(ppu->cgram, 0, sizeof(ppu->cgram));
  ppu->paletteDirty = true;   /* the derived tables (some static) describe the old cgram */
  ppu->cgramPointer = 0;
  ppu->cgramSecondWrite = false;
  ppu->cgramBuffer = 0;
  memset(ppu->oam, 0, sizeof(ppu->oam));
  memset(ppu->highOam, 0, sizeof(ppu->highOam));
  ppu->oamAdr = 0;
  ppu->oamAdrWritten = 0;
  ppu->oamInHigh = false;
  ppu->oamInHighWritten = false;
  ppu->oamSecondWrite = false;
  ppu->oamBuffer = 0;
  ppu->objPriority = false;
  ppu->objTileAdr1 = 0;
  ppu->objTileAdr2 = 0;
  ppu->objSize = 0;
  ppu->timeOver = false;
  ppu->rangeOver = false;
  ppu->objInterlace = false;
  for(int i = 0; i < 4; i++) {
    ppu->bgLayer[i].hScroll = 0;
    ppu->bgLayer[i].vScroll = 0;
    ppu->bgLayer[i].tilemapWider = false;
    ppu->bgLayer[i].tilemapHigher = false;
    ppu->bgLayer[i].tilemapAdr = 0;
    ppu->bgLayer[i].tileAdr = 0;
    ppu->bgLayer[i].bigTiles = false;
    ppu->bgLayer[i].mosaicEnabled = false;
  }
  ppu->scrollPrev = 0;
  ppu->scrollPrev2 = 0;
  ppu->mosaicSize = 1;
  ppu->mosaicStartLine = 1;
  for(int i = 0; i < 5; i++) {
    ppu->layer[i].mainScreenEnabled = false;
    ppu->layer[i].subScreenEnabled = false;
    ppu->layer[i].mainScreenWindowed = false;
    ppu->layer[i].subScreenWindowed = false;
  }
  memset(ppu->m7matrix, 0, sizeof(ppu->m7matrix));
  ppu->m7prev = 0;
  ppu->m7largeField = false;
  ppu->m7charFill = false;
  ppu->m7xFlip = false;
  ppu->m7yFlip = false;
  ppu->m7extBg = false;
  ppu->m7startX = 0;
  ppu->m7startY = 0;
  for(int i = 0; i < 6; i++) {
    ppu->windowLayer[i].window1enabled = false;
    ppu->windowLayer[i].window2enabled = false;
    ppu->windowLayer[i].window1inversed = false;
    ppu->windowLayer[i].window2inversed = false;
    ppu->windowLayer[i].maskLogic = 0;
  }
  ppu->window1left = 0;
  ppu->window1right = 0;
  ppu->window2left = 0;
  ppu->window2right = 0;
  ppu->clipMode = 0;
  ppu->preventMathMode = 0;
  ppu->addSubscreen = false;
  ppu->subtractColor = false;
  ppu->halfColor = false;
  memset(ppu->mathEnabled, 0, sizeof(ppu->mathEnabled));
  ppu->mathEnabledMask = 0;
  ppu->fixedColorR = 0;
  ppu->fixedColorG = 0;
  ppu->fixedColorB = 0;
  ppu->forcedBlank = true;
  ppu->brightness = 0;
  ppu->mode = 0;
  ppu->bg3priority = false;
  ppu->evenFrame = false;
  ppu->pseudoHires = false;
  ppu->overscan = false;
  ppu->frameOverscan = false;
  ppu->interlace = false;
  ppu->frameInterlace = false;
  ppu->directColor = false;
  ppu->hCount = 0;
  ppu->vCount = 0;
  ppu->hCountSecond = false;
  ppu->vCountSecond = false;
  ppu->countersLatched = false;
  ppu->ppu1openBus = 0;
  ppu->ppu2openBus = 0;
}

/* ppu_write() stores every screen-enable and window register TWICE: unpacked into
 * layer[]/windowLayer[], and packed into screenEnabled/screenWindowed/windowsel —
 * the byte the game actually wrote. The renderer reads only the packed copies:
 *
 *     #define IS_SCREEN_ENABLED(ppu, sub, layer) (ppu->screenEnabled[sub] & (1 << layer))
 *
 * and the packed copies sit past pixelbuffer_placeholder, so the savestate does
 * not carry them. They are caches, exactly like palette565 — and like palette565
 * a load has to rebuild them, because the unpacked originals it DID restore are
 * not what anything looks at.
 *
 * Left alone, screenEnabled stays whatever it was. Load into a PPU that was just
 * ppu_reset() — which is every "resume from a savestate" on the G&W, because the
 * launcher boots the core and loads second — and it is zero: no BG, no sprites,
 * every line composited as bare backdrop. A black screen that still runs at full
 * speed on almost no CPU, because there is nothing left to draw. */
static void ppu_rebuild_packed_registers(Ppu *ppu) {
  uint8_t tm = 0, ts = 0, tmw = 0, tsw = 0;

  for (int i = 0; i < 5; i++) {   /* BG1..BG4, OBJ — $212C/$212D/$212E/$212F */
    if (ppu->layer[i].mainScreenEnabled)  tm  |= 1 << i;
    if (ppu->layer[i].subScreenEnabled)   ts  |= 1 << i;
    if (ppu->layer[i].mainScreenWindowed) tmw |= 1 << i;
    if (ppu->layer[i].subScreenWindowed)  tsw |= 1 << i;
  }
  ppu->screenEnabled[0] = tm;
  ppu->screenEnabled[1] = ts;
  ppu->screenWindowed[0] = tmw;
  ppu->screenWindowed[1] = tsw;

  /* $2106 lives past pixelbuffer_placeholder too. ppu_write() packs the
   * layer enable bits into mosaicEnabled; a load only restores
   * bgLayer[].mosaicEnabled. */
  {
    uint8_t mos = 0;
    for (int i = 0; i < 4; i++)
      if (ppu->bgLayer[i].mosaicEnabled)
        mos |= (uint8_t)(1 << i);
    ppu->mosaicEnabled = mos;
  }

  /* windowsel is six 4-bit fields, one per layer, in the order GET_WINDOW_FLAGS
   * indexes them — the same nibble ppu_write() packs from $2123..$2125. */
  uint32_t sel = 0;
  for (int i = 0; i < 6; i++) {
    uint32_t flags = 0;
    if (ppu->windowLayer[i].window1inversed) flags |= kWindow1Inversed;
    if (ppu->windowLayer[i].window1enabled)  flags |= kWindow1Enabled;
    if (ppu->windowLayer[i].window2inversed) flags |= kWindow2Inversed;
    if (ppu->windowLayer[i].window2enabled)  flags |= kWindow2Enabled;
    sel |= flags << (i * 4);
  }
  ppu->windowsel = sel;
}

void ppu_saveload(Ppu *ppu, SaveLoadFunc *func, void *ctx) {
  /* Everything the PPU derives from cgram and brightness lives outside the saved
   * region — the RGB565 palette and the brightness table are caches, not state.
   * A load restores cgram underneath them and nothing tells them so: the screen
   * then draws the scene you loaded with the colours of the scene you left, or,
   * on a PPU that has drawn nothing yet, with no colours at all. Invalidate them.
   * (0xff is not a brightness, so the table rebuilds on the next line.) */
  ppu->paletteDirty = true;
  ppu->lastBrightnessMult = 0xff;
  /* Same rule for the sprite cache: a load restores OAM underneath it. And the
   * objBuffer contents aren't part of the stream either, so stop trusting them. */
  ppu->objCacheValid = 0;
  ppu->objBufferClean = 0;
  /* vram lives in ITC RAM now, so it is no longer contiguous with the rest of
   * the struct. Emit the identical byte stream — VRAM first, then everything
   * from vramPointer on — so savestates stay compatible with the PC build. */
  func(ctx, ppu->vram, 0x8000 * sizeof(uint16_t));
  SAVED_BYTES(offsetof(Ppu, pixelbuffer_placeholder) - offsetof(Ppu, vramPointer), 1769);
  func(ctx, &ppu->vramPointer,
       offsetof(Ppu, pixelbuffer_placeholder) - offsetof(Ppu, vramPointer));

  /* After the stream, so a load rebuilds from what it just read. On a save this
   * recomputes the values it already had — the two copies agree by construction,
   * ppu_write() writes both — so it is a no-op there rather than a special case. */
  ppu_rebuild_packed_registers(ppu);
  ppu->mathEnabledMask = (uint8_t)(
      (ppu->mathEnabled[0]      ) | (ppu->mathEnabled[1] << 1) |
      (ppu->mathEnabled[2] << 2) | (ppu->mathEnabled[3] << 3) |
      (ppu->mathEnabled[4] << 4) | (ppu->mathEnabled[5] << 5));
}

void PpuBeginDrawing(Ppu *ppu, uint8_t *pixels, size_t pitch, uint32_t render_flags) {
  ppu->renderPitch = (uint)pitch;
  ppu->renderBuffer = pixels;
}

bool ppu_checkOverscan(Ppu* ppu) {
  // called at (0,225)
  ppu->frameOverscan = ppu->overscan; // set if we have a overscan-frame
  return ppu->frameOverscan;
}

void ppu_handleVblank(Ppu* ppu) {
  // called either right after ppu_checkOverscan at (0,225), or at (0,240)
  if(!ppu->forcedBlank) {
    ppu->oamAdr = ppu->oamAdrWritten;
    ppu->oamInHigh = ppu->oamInHighWritten;
    ppu->oamSecondWrite = false;
  }
  ppu->frameInterlace = ppu->interlace; // set if we have a interlaced frame
}

#define SNES_SPRITE_CENSUS 0
bool g_ppu_skip_render;
#define SNES_ABLATE_OBJWIPE 0
#define SNES_ABLATE_SPRITE_MERGE 0
#define SNES_ABLATE_SPRITE_PIX 0
#define SNES_ABLATE_SPRITES 0
#define SNES_ABLATE_MATHFIXED 0
#define SNES_MATHFIXED_CENSUS 0
/* Three frames in four are thrown away by the overload guard, and all three of
 * them were evaluating sprites for a buffer nobody reads.
 *
 * Everything the evaluation leaves behind on a skipped line is either
 * unobservable or recomputed before its next use: objBuffer is consumed only by
 * the compositing, which is already behind the g_ppu_skip_render return;
 * lineHasSprites is written before every use on a drawn line; objBufferClean
 * still describes the buffer correctly, because a skipped line does not write
 * it. That leaves rangeOver/timeOver, whose only reader in the entire emulator
 * is $213E -- so gate the skip on whether this game has ever read it.
 *
 * Measured on the DRAW RATE, not on fps: fps counts emulated frames, and making
 * a skipped frame cheaper lets the pacing guard draw more, which moves the
 * player's picture without moving that number. */
static bool g_stat77_read;


void (*g_ppu_line_cb)(unsigned y, const uint16_t *line);

_Static_assert(_Alignof(PpuPixelPrioBufs) >= 8,
               "ClearBackdrop writes 64 bits at a time; on ARM that is STRD, which "
               "faults on an unaligned address. Keep the aligned(8) on the struct.");


/* CGRAM entries written with a NEW value since the last drawn line. The
 * line-start rebuild updates only these in the palette, colour-math and blend
 * tables; ppu->paletteDirty still means "rebuild all of it" (brightness, load).
 * HDMA colour gradients rewrite one or two entries a line, and the full
 * rebuild that used to follow was ~3,000 cycles a line on the device. Derived
 * state, so a static: never in a savestate. */
static uint32_t g_cgram_dirty[8];
static bool g_cgram_dirty_any;

static inline void ClearBackdrop(PpuPixelPrioBufs *buf) {
  for (size_t i = 0; i != arraysize(buf->data); i += 4)
    *(uint64*)&buf->data[i] = 0x0500050005000500;
}



#define PPU_PROBE_VRAM_ADR(adr) ((void)0)
#define PPU_PROBE_VRAM_PTR(ppu, ptr) (*(ptr))

void ppu_runLine(Ppu* ppu, int line) {
  if(line == 0) {
    // pre-render line
    // TODO: this now happens halfway into the first line
    ppu->mosaicStartLine = 1;
    ppu->rangeOver = false;
    ppu->timeOver = false;
    ppu->evenFrame = !ppu->evenFrame;
  } else {  
    // Cache the brightness computation
    if (ppu->brightness != ppu->lastBrightnessMult) {
      uint8_t ppu_brightness = ppu->brightness;
      ppu->lastBrightnessMult = ppu_brightness;
      for (int i = 0; i < 32; i++)
        ppu->brightnessMultHalf[i * 2] = ppu->brightnessMultHalf[i * 2 + 1] = ppu->brightnessMult[i] =
        ((i << 3) | (i >> 2)) * ppu_brightness / 15;
      // Store 31 extra entries to remove the need for clamping to 31.
      memset(&ppu->brightnessMult[32], ppu->brightnessMult[31], 31);
      ppu->paletteDirty = true;
    }

    // evaluate sprites. The buffer only needs wiping if the previous line put
    // something in it — most lines of most frames have no sprites at all.
    if (g_ppu_skip_render && !g_stat77_read)
      return;
    const bool obj_untouched = false;
    if (!ppu->objBufferClean && !obj_untouched)
      ClearBackdrop(&ppu->objBuffer);
    {
      SNES_PERF_PPU_BEGIN(perf_e);
      ppu->lineHasSprites = !ppu->forcedBlank && ppu_evaluateSprites(ppu, line - 1);
      SNES_PERF_PPU_END(SNES_PERF_PPU_EVAL, perf_e);
      if (!obj_untouched)
        ppu->objBufferClean = !ppu->lineHasSprites;
    }

    if (g_ppu_skip_render)
      return;   /* frameskip: the flags above still matter, the pixels below do not */

    if (g_new_ppu) {
        PpuDrawWholeLine(ppu, line);
    } else {
      // actual line
      if (ppu->mode == 7) ppu_calculateMode7Starts(ppu, line);
      for (int x = 0; x < 256; x++) {
        ppu_handlePixel(ppu, x, line);
      }
    }
  }
}

typedef struct PpuWindows {
  int16 edges[6];
  uint8 nr;
  uint8 bits;
} PpuWindows;

static void PpuWindows_Clear(PpuWindows *win, Ppu *ppu, uint layer) {
  win->edges[0] = -(layer != 2 ? ppu->extraLeftCur : 0);
  win->edges[1] = 256 + (layer != 2 ? ppu->extraRightCur : 0);
  win->nr = 1;
  win->bits = 0;
}

#define SNES_WINDOW_CENSUS 0

static void PpuWindows_Calc(PpuWindows *win, Ppu *ppu, uint layer) {
  /* LAFVIN kit: a line falls into spans at the four window borders. Put those
   * that lie inside the picture in order, each once. */
  uint32 winflags = GET_WINDOW_FLAGS(ppu, layer);
  int first = -(layer != 2 ? ppu->extraLeftCur : 0);
  int last = 256 + (layer != 2 ? ppu->extraRightCur : 0);
  int border[4];
  uint borders = 0, i;
  if ((winflags & kWindow1Enabled) && ppu->window1left <= ppu->window1right)
    border[borders++] = ppu->window1left, border[borders++] = ppu->window1right + 1;
  if ((winflags & kWindow2Enabled) && ppu->window2left <= ppu->window2right)
    border[borders++] = ppu->window2left, border[borders++] = ppu->window2right + 1;
  uint nr = 0;
  win->edges[0] = first;
  for (;;) {
    int next = last;
    for (i = 0; i < borders; i++)
      if (border[i] > win->edges[nr] && border[i] < next)
        next = border[i];
    win->edges[++nr] = next;
    if (next == last)
      break;
  }
  win->nr = nr;
  /* Per-span mask — must match ppu_getWindowState (maskLogic XOR/AND/OR). The
   * Snes9x w1_bits|w2_bits OR alone is wrong for logic != OR. */
  win->bits = 0;
  for (i = 0; i < nr; i++) {
    int x = win->edges[i];
    if (x < 0)
      x = 0;
    else if (x > 255)
      x = 255;
    if (ppu_getWindowState(ppu, (int)layer, x))
      win->bits |= (uint8)(1 << i);
  }
}

static inline uint32 PpuSpreadByteToNibbles(uint32 x) {
  /* Insert three zero bits between each source bit. Four spread bitplanes OR
   * directly into eight chunky 4bpp pixels, avoiding four extracts per pixel. */
  x = (x | x << 12) & 0x000f000f;
  x = (x | x << 6) & 0x03030303;
  return (x | x << 3) & 0x11111111;
}

/* PpuSpreadByteToNibbles(b) for every byte, as a table: the decode of a 4bpp
 * row was ~35 shift-and-mask instructions, the table makes it 4 loads and 3
 * ORs (the shifts fold into them). Generated from the function above, so the
 * two cannot disagree; PpuDecodeTableCheck() confirms it on the host. */
static const uint32 kPpuSpreadNib[256] = {
  0x00000000u, 0x00000001u, 0x00000010u, 0x00000011u, 0x00000100u, 0x00000101u, 0x00000110u, 0x00000111u,
  0x00001000u, 0x00001001u, 0x00001010u, 0x00001011u, 0x00001100u, 0x00001101u, 0x00001110u, 0x00001111u,
  0x00010000u, 0x00010001u, 0x00010010u, 0x00010011u, 0x00010100u, 0x00010101u, 0x00010110u, 0x00010111u,
  0x00011000u, 0x00011001u, 0x00011010u, 0x00011011u, 0x00011100u, 0x00011101u, 0x00011110u, 0x00011111u,
  0x00100000u, 0x00100001u, 0x00100010u, 0x00100011u, 0x00100100u, 0x00100101u, 0x00100110u, 0x00100111u,
  0x00101000u, 0x00101001u, 0x00101010u, 0x00101011u, 0x00101100u, 0x00101101u, 0x00101110u, 0x00101111u,
  0x00110000u, 0x00110001u, 0x00110010u, 0x00110011u, 0x00110100u, 0x00110101u, 0x00110110u, 0x00110111u,
  0x00111000u, 0x00111001u, 0x00111010u, 0x00111011u, 0x00111100u, 0x00111101u, 0x00111110u, 0x00111111u,
  0x01000000u, 0x01000001u, 0x01000010u, 0x01000011u, 0x01000100u, 0x01000101u, 0x01000110u, 0x01000111u,
  0x01001000u, 0x01001001u, 0x01001010u, 0x01001011u, 0x01001100u, 0x01001101u, 0x01001110u, 0x01001111u,
  0x01010000u, 0x01010001u, 0x01010010u, 0x01010011u, 0x01010100u, 0x01010101u, 0x01010110u, 0x01010111u,
  0x01011000u, 0x01011001u, 0x01011010u, 0x01011011u, 0x01011100u, 0x01011101u, 0x01011110u, 0x01011111u,
  0x01100000u, 0x01100001u, 0x01100010u, 0x01100011u, 0x01100100u, 0x01100101u, 0x01100110u, 0x01100111u,
  0x01101000u, 0x01101001u, 0x01101010u, 0x01101011u, 0x01101100u, 0x01101101u, 0x01101110u, 0x01101111u,
  0x01110000u, 0x01110001u, 0x01110010u, 0x01110011u, 0x01110100u, 0x01110101u, 0x01110110u, 0x01110111u,
  0x01111000u, 0x01111001u, 0x01111010u, 0x01111011u, 0x01111100u, 0x01111101u, 0x01111110u, 0x01111111u,
  0x10000000u, 0x10000001u, 0x10000010u, 0x10000011u, 0x10000100u, 0x10000101u, 0x10000110u, 0x10000111u,
  0x10001000u, 0x10001001u, 0x10001010u, 0x10001011u, 0x10001100u, 0x10001101u, 0x10001110u, 0x10001111u,
  0x10010000u, 0x10010001u, 0x10010010u, 0x10010011u, 0x10010100u, 0x10010101u, 0x10010110u, 0x10010111u,
  0x10011000u, 0x10011001u, 0x10011010u, 0x10011011u, 0x10011100u, 0x10011101u, 0x10011110u, 0x10011111u,
  0x10100000u, 0x10100001u, 0x10100010u, 0x10100011u, 0x10100100u, 0x10100101u, 0x10100110u, 0x10100111u,
  0x10101000u, 0x10101001u, 0x10101010u, 0x10101011u, 0x10101100u, 0x10101101u, 0x10101110u, 0x10101111u,
  0x10110000u, 0x10110001u, 0x10110010u, 0x10110011u, 0x10110100u, 0x10110101u, 0x10110110u, 0x10110111u,
  0x10111000u, 0x10111001u, 0x10111010u, 0x10111011u, 0x10111100u, 0x10111101u, 0x10111110u, 0x10111111u,
  0x11000000u, 0x11000001u, 0x11000010u, 0x11000011u, 0x11000100u, 0x11000101u, 0x11000110u, 0x11000111u,
  0x11001000u, 0x11001001u, 0x11001010u, 0x11001011u, 0x11001100u, 0x11001101u, 0x11001110u, 0x11001111u,
  0x11010000u, 0x11010001u, 0x11010010u, 0x11010011u, 0x11010100u, 0x11010101u, 0x11010110u, 0x11010111u,
  0x11011000u, 0x11011001u, 0x11011010u, 0x11011011u, 0x11011100u, 0x11011101u, 0x11011110u, 0x11011111u,
  0x11100000u, 0x11100001u, 0x11100010u, 0x11100011u, 0x11100100u, 0x11100101u, 0x11100110u, 0x11100111u,
  0x11101000u, 0x11101001u, 0x11101010u, 0x11101011u, 0x11101100u, 0x11101101u, 0x11101110u, 0x11101111u,
  0x11110000u, 0x11110001u, 0x11110010u, 0x11110011u, 0x11110100u, 0x11110101u, 0x11110110u, 0x11110111u,
  0x11111000u, 0x11111001u, 0x11111010u, 0x11111011u, 0x11111100u, 0x11111101u, 0x11111110u, 0x11111111u,
};

static inline uint32 PpuDecode4bpp(uint32 bits) {
  return kPpuSpreadNib[bits & 0xff] |
         kPpuSpreadNib[bits >> 8 & 0xff] << 1 |
         kPpuSpreadNib[bits >> 16 & 0xff] << 2 |
         kPpuSpreadNib[bits >> 24] << 3;
}

static inline uint32 PpuDecode2bpp(uint32 bits) {
  return kPpuSpreadNib[bits & 0xff] |
         kPpuSpreadNib[bits >> 8 & 0xff] << 1;
}


#define SNES_ABLATE_BG 0
/* The blend is 97.4% of compositing pixels here, and it was paying for six
 * component extracts and three shifts it does not need.
 *
 * Counted on the device, Zelda 3 rain, in the same window everything else is
 * measured in: 8,547,757 blended pixels against 227,411 bypassed -- 249.4 of
 * every 256 on a colour-math line. The source comment above the pair experiment
 * assumed the opposite ("most pixels on a colour-math line still take the
 * one-lookup bypass"); that was true of the scene it was written for, not this
 * one. The same census also says brightness is 15 on 100% of those lines and the
 * subscreen pixel is NEVER backdrop, so `color_map` inside the blend is
 * loop-invariant -- always the half map.
 *
 * So: keep each CGRAM colour pre-split into three 11-bit-spaced fields. Two
 * spread entries ADD in one instruction with no carry between fields (62 < 2048),
 * and three tables turn each channel sum straight into its positioned RGB565
 * bits, clamping included -- the same clamp brightnessMult already does by
 * holding 31 extra entries. Component extraction, the three shifts and the
 * per-channel clamp all go.
 *
 * Derived state only, rebuilt from cgram/brightness/halfColor, so it lives in
 * statics rather than in Ppu -- a savestate is a raw struct dump and this must
 * not be in it. */
static uint32_t g_cgram_spread[256];
static uint32_t g_sub_spread[256];
/* One array, so the blend loops reach all three channel tables from a single
 * base register (three separate arrays cost a literal-pool load each, per
 * pixel, once the compositing ran out of registers). */
static uint16_t g_blend565[3][64];
#define g_blend_r565 (g_blend565[0])
#define g_blend_g565 (g_blend565[1])
#define g_blend_b565 (g_blend565[2])
static uint32_t g_blend_key = 0xffffffffu;
/* Three 5-bit channels at bits 0, 11 and 22 leave bits 28-31 free, and the two
 * conditions that send a pixel down the bypass are folded into them:
 *
 *   sub index 0  -> g_sub_spread[0] carries kBlendBypass
 *   layer >= 6   -> tested once, on the main z, and OR'd in the same way
 *
 * so the add that combines the two colours also combines the two tests, and the
 * loop asks one question instead of two. Bit 22 + 62 tops out at bit 27, so
 * nothing the colours do can reach the flag. */
enum { kBlendBypass = 1u << 30 };
#define PPU_SPREAD(c) (((c) & 0x1f) | ((((c) >> 5) & 0x1f) << 11) | ((((c) >> 10) & 0x1f) << 22))
static void PpuRebuildBlendSpread(Ppu *ppu) {
  for (int i = 0; i < 256; i++) {
    uint32 c = ppu->cgram[i];
    g_cgram_spread[i] = PPU_SPREAD(c);
    g_sub_spread[i] = PPU_SPREAD(c);
  }
  /* A subscreen pixel of index 0 is the backdrop: the SNES does not blend it, it
   * falls back to the fixed colour, which is what math_fixed already holds. */
  g_sub_spread[0] |= kBlendBypass;
}

/* the channel tables: brightness and halfColor only, not cgram */
static void PpuRebuildBlendLut(Ppu *ppu) {
  const uint8_t *map = ppu->halfColor ? ppu->brightnessMultHalf : ppu->brightnessMult;
  for (int x = 0; x < 64; x++) {
    uint32 v = map[x];
    g_blend_r565[x] = (uint16_t)((v >> 3) << 11);
    g_blend_g565[x] = (uint16_t)((v >> 2) << 5);
    g_blend_b565[x] = (uint16_t)(v >> 3);
  }
}

/* The two colour-math blend loops of the compositing, as their own functions.
 * Inline in PpuDrawWholeLine they ran out of registers and reloaded table
 * addresses from the stack on every pixel; here the bases stay in registers
 * for the whole span. The three channel tables are contiguous, so one base
 * reaches all of them.
 *
 * Every pixel is one of three cases:
 *   pass-through  a layer without colour maths, or an empty subscreen pixel:
 *                 one table lookup;
 *   repeat        a blended pixel's output is a function of its raw main and
 *                 sub z-buffer entries alone (the tables cannot change inside
 *                 a span), and neighbours repeat -- a tile is 8 pixels;
 *   blend         two palette reads and three channel lookups.
 *
 * Which test goes first decides who pays for the other one, and no single
 * order wins both kinds of scene measured on the device:
 *   Zelda gameplay  nearly every pixel blends and 85% repeat: comparing the
 *                   raw pair first makes a repeat 10 instructions;
 *   Castlevania     86% of pixels pass through and a third of those differ
 *                   from their neighbour: the repeat test first made them
 *                   take a mispredicted branch and the slow path, +24%.
 * So each function has both loops and picks per span from what the previous
 * span saw. The counters sit on the slow paths only; the fast paths are the
 * same instructions as a single-order loop. The choice is a speed hint: both
 * loops produce the same pixels.
 *
 *   repeat-first   -> pass-first if pass-through pixels that missed the
 *                     repeat exceed 1/8 of the span;
 *   pass-first     -> repeat-first if blended pixels exceed 1/4 of it. */
static uint8_t g_span_all_pass_first, g_span_part_pass_first;

__attribute__((noinline))
static uint16_t *PpuBlendSpanAll(uint16_t *dst, const PpuZbufType *mrow, const PpuZbufType *srow,
                                 uint32 i, uint32 right, const uint16_t *math_fixed) {
  const uint32_t *cs = g_cgram_spread, *ss = g_sub_spread;
  const uint16_t *bt = g_blend565[0];
  if (i >= right) return dst;
  const uint32 n = right - i;
  uint32 count = 0;
  if (!g_span_all_pass_first) {
    uint32 last_z = ~(mrow[i] | (uint32)srow[i] << 16), last_out = 0;   /* differs from pixel i */
    while (i < right) {
      uint32 main_z = mrow[i], sub_z = srow[i];
      uint32 z = main_z | sub_z << 16;
      if (__builtin_expect(z != last_z, 0)) {
        last_z = z;
        uint32 sum = cs[main_z & 0xff] + ss[sub_z & 0xff];
        if ((sum & kBlendBypass) || ((main_z >> 8) & 0xf) >= 6)
          last_out = math_fixed[main_z & 0x7ff], count++;
        else
          last_out = bt[sum & 63] | bt[64 + ((sum >> 11) & 63)] | bt[128 + (sum >> 22)];
      }
      dst[0] = (uint16_t)last_out;
      dst++, i++;
    }
    if (count * 8 > n) g_span_all_pass_first = 1;
  } else {
    /* g_sub_spread carries kBlendBypass on index 0 only, so this is the bypass
     * of the sum, asked before reading either table. last_z starts at 0, which
     * no blended pair can be: its sub index is nonzero. */
    uint32 last_z = 0, last_out = 0;
    while (i < right) {
      uint32 main_z = mrow[i], sub_z = srow[i];
      if ((sub_z & 0xff) == 0 || ((main_z >> 8) & 0xf) >= 6) {
        dst[0] = math_fixed[main_z & 0x7ff];
      } else {
        uint32 z = main_z | sub_z << 16;
        count++;
        if (z != last_z) {
          last_z = z;
          uint32 sum = cs[main_z & 0xff] + ss[sub_z & 0xff];
          last_out = bt[sum & 63] | bt[64 + ((sum >> 11) & 63)] | bt[128 + (sum >> 22)];
        }
        dst[0] = (uint16_t)last_out;
      }
      dst++, i++;
    }
    if (count * 4 > n) g_span_all_pass_first = 0;
  }
  return dst;
}

__attribute__((noinline))
static uint16_t *PpuBlendSpanPart(uint16_t *dst, const PpuZbufType *mrow, const PpuZbufType *srow,
                                  uint32 i, uint32 right, const uint16_t *math_fixed,
                                  uint32 math_enabled_cur) {
  const uint32_t *cs = g_cgram_spread;
  const uint16_t *bt = g_blend565[0];
  if (i >= right) return dst;
  const uint32 n = right - i;
  uint32 count = 0;
  if (!g_span_part_pass_first) {
    uint32 last_z = ~(mrow[i] | (uint32)srow[i] << 16), last_out = 0;   /* differs from pixel i */
    while (i < right) {
      uint32 main_z = mrow[i], sub_z = srow[i];
      uint32 z = main_z | sub_z << 16;
      if (__builtin_expect(z != last_z, 0)) {
        last_z = z;
        if (!(math_enabled_cur & (1u << ((main_z >> 8) & 0xf))) || (sub_z & 0xff) == 0) {
          last_out = math_fixed[main_z & 0x7ff], count++;
        } else {
          uint32 sum = cs[main_z & 0xff] + cs[sub_z & 0xff];
          last_out = bt[sum & 63] | bt[64 + ((sum >> 11) & 63)] | bt[128 + ((sum >> 22) & 63)];
        }
      }
      dst[0] = (uint16_t)last_out;
      dst++, i++;
    }
    if (count * 8 > n) g_span_part_pass_first = 1;
  } else {
    uint32 last_z = 0, last_out = 0;   /* 0 is no blended pair: see above */
    while (i < right) {
      uint32 main_z = mrow[i], sub_z = srow[i];
      if (!(math_enabled_cur & (1u << ((main_z >> 8) & 0xf))) || (sub_z & 0xff) == 0) {
        dst[0] = math_fixed[main_z & 0x7ff];
      } else {
        uint32 z = main_z | sub_z << 16;
        count++;
        if (z != last_z) {
          last_z = z;
          uint32 sum = cs[main_z & 0xff] + cs[sub_z & 0xff];
          last_out = bt[sum & 63] | bt[64 + ((sum >> 11) & 63)] | bt[128 + ((sum >> 22) & 63)];
        }
        dst[0] = (uint16_t)last_out;
      }
      dst++, i++;
    }
    if (count * 4 > n) g_span_part_pass_first = 0;
  }
  return dst;
}
#define SNES_COMP_CENSUS 0
#define SNES_ABLATE_SKIPSPR 0
#define SNES_ABLATE_COMPOSITE 0
/* The first layer written into a z-buffer cannot lose the z test.
 *
 * ClearBackdrop fills both bg buffers with 0x0500 at the top of every drawn
 * line, so until something else has written to that buffer, `z > dstz[i]` is
 * true for every pixel of any layer whose z floor is above 0x0500 -- every
 * BG layer in modes 0-1 and 3-6 (Mode 0 BG4 prio 0 is 0x13xx, not 0x03xx).
 * The load, the
 * compare and its branch are then three instructions per pixel spent proving
 * something already known.
 *
 * This is worth having because of what the buffer looks like: the main screen
 * runs 2.29 layer passes a line and the subscreen exactly 1.00, so roughly
 * three of every 3.29 passes... no: exactly one pass per screen is the first
 * one, which is 2 of 3.29 -- 61% of all passes, and the first pass is also the
 * one with the fewest transparent pixels, since it is the base layer.
 *
 * The 2bpp drawer already had this store, for a different reason: `top_mask`
 * marks mode 1's BG3 as above every other priority, so its high-priority tiles
 * skip the compare. The virgin case just widens when that path is legal.
 *
 * Conservative in the safe direction: any pass that is entered marks the buffer
 * dirty whether or not it writes a pixel, so the flag can only ever say "not
 * virgin" too early, never too late. */
static uint8_t g_bg_dirty;
#define PPU_BUF_MARK(sub)      (g_bg_dirty |= 1u << (sub))
#define PPU_BUF_CLEAN(sub)     (g_bg_dirty &= ~(1u << (sub)))
#define PPU_BUF_VIRGIN(sub)    (!(g_bg_dirty & (1u << (sub))))
enum { kPpuBackdropZ = 0x0500 };
/* Store two z-buffer entries in one word. The address may be odd-halfword
 * aligned -- a window edge decides it -- which Cortex-M7 permits for word
 * accesses; only 64-bit ones trap (CLAUDE.md, the Super Metroid STRD). memcpy
 * says that in C without letting the compiler assume alignment it does not
 * have -- but gcc does NOT fold a 4-byte memcpy with an unknown-alignment
 * destination into a str. It emits a CALL, and seven of them landed inside
 * PpuDrawBackground_4bpp. The branch they sit in never executes in Zelda 3, and
 * it still cost **4.7 fps on hardware** (52.38 against 57.10, three runs each):
 * a call in the hottest loop makes the compiler treat every caller-saved
 * register as clobbered across it, and the loop that has to survive that is the
 * one that runs tens of thousands of times a frame. An aligned(1) may_alias
 * store says the same thing to the compiler and compiles to one str. */
#define SNES_PPU_COARSE_SKIP 0
#define PPU_IF_LOW4
#define PPU_IF_HIGH4
#define SNES_PPU_SIMD_PIXELS 0
#define SNES_PPU_PIPELINE 0
#define SNES_ABLATE_WALK 0
#define SNES_ABLATE_FETCH 0
#define SNES_ABLATE_ADDR 0
#define PPU_ABLATE_KEEP_BITS(b) do { } while (0)
#define SNES_PPU_PREFETCH 0
#define SNES_VRAM_IN_DTCM 0
#define SNES_PPU_TILE_MEMO 0
#define SNES_RENDER_CENSUS 0

/* 16×16 tilemap entries cover four 8×8 characters: +1 for the right half
 * (swapped if hflip), +0x10 for the bottom half (swapped if vflip). Same
 * addressing as ppu_getPixelForBgLayer, so the fast drawers can keep their
 * 8-pixel walk. */
static inline uint32 PpuBgCharFromMap(uint32 tile, uint x, uint y, bool big) {
  uint32 n = tile & 0x3ff;
  if (big) {
    if (((bool)(x & 8)) ^ ((bool)(tile & 0x4000))) n += 1;
    if (((bool)(y & 8)) ^ ((bool)(tile & 0x8000))) n += 0x10;
  }
  return n;
}

/* Mosaic ($2106): sample the top-left of each N×N screen block and splat into
 * the z-buffer. X is aligned to 0, Y to mosaicStartLine — same as
 * ppu_getPixel. Palette encoding matches the 2/4/8bpp fast drawers (Mode 0
 * CGRAM windows live in zhi/zlo). Called only when mosaicSize > 1. */
static void PpuDrawBackground_mosaic(Ppu *ppu, uint y, bool sub, uint layer,
                                     PpuZbufType zhi, PpuZbufType zlo, int bpp) {
  PpuWindows win;
  IS_SCREEN_WINDOWED(ppu, sub, layer) ? PpuWindows_Calc(&win, ppu, layer)
                                      : PpuWindows_Clear(&win, ppu, layer);
  PPU_BUF_MARK(sub);

  int size = ppu->mosaicSize;
  int sy = (int)y - ((int)y - (int)ppu->mosaicStartLine) % size;
  BgLayer *bglayer = &ppu->bgLayer[layer];
  int ly = (sy + bglayer->vScroll) & 0x3ff;
  bool big = bglayer->bigTiles;
  bool wide = big || ppu->mode == 5 || ppu->mode == 6;
  int pal_shift = (bpp == 4) ? 6 : 8;
  int tile_pitch = 4 * bpp;

  for (size_t windex = 0; windex < win.nr; windex++) {
    if (win.bits & (1 << windex))
      continue;
    int x = win.edges[windex];
    int x2 = win.edges[windex + 1];
    PpuZbufType *dstz = ppu->bgBuffers[sub].data + x + kPpuExtraLeftRight;
    int w = size - (x % size);
    do {
      w = IntMin(w, x2 - x);
      int lx = (x - (x % size) + bglayer->hScroll) & 0x3ff;

      int tileBitsX = wide ? 4 : 3;
      int tileHighBitX = wide ? 0x200 : 0x100;
      int tileBitsY = big ? 4 : 3;
      int tileHighBitY = big ? 0x200 : 0x100;
      uint16_t tilemapAdr = (uint16_t)(bglayer->tilemapAdr
          + (((ly >> tileBitsY) & 0x1f) << 5 | ((lx >> tileBitsX) & 0x1f)));
      if ((lx & tileHighBitX) && bglayer->tilemapWider)
        tilemapAdr += 0x400;
      if ((ly & tileHighBitY) && bglayer->tilemapHigher)
        tilemapAdr += bglayer->tilemapWider ? 0x800 : 0x400;
      uint16_t tile = ppu->vram[tilemapAdr & 0x7fff];

      int row = (tile & 0x8000) ? 7 - (ly & 7) : (ly & 7);
      int col = (tile & 0x4000) ? (lx & 7) : 7 - (lx & 7);
      uint32 tileNum = PpuBgCharFromMap(tile, (uint)lx, (uint)ly, big);
      unsigned adr = (bglayer->tileAdr + tileNum * (unsigned)tile_pitch + (unsigned)row) & 0x7fff;
      uint16_t plane1 = ppu->vram[adr];
      int pixel = (plane1 >> col) & 1;
      pixel |= ((plane1 >> (8 + col)) & 1) << 1;
      if (bpp >= 4) {
        uint16_t plane2 = ppu->vram[(adr + 8) & 0x7fff];
        pixel |= ((plane2 >> col) & 1) << 2;
        pixel |= ((plane2 >> (8 + col)) & 1) << 3;
      }
      if (bpp >= 8) {
        uint16_t plane3 = ppu->vram[(adr + 16) & 0x7fff];
        pixel |= ((plane3 >> col) & 1) << 4;
        pixel |= ((plane3 >> (8 + col)) & 1) << 5;
        uint16_t plane4 = ppu->vram[(adr + 24) & 0x7fff];
        pixel |= ((plane4 >> col) & 1) << 6;
        pixel |= ((plane4 >> (8 + col)) & 1) << 7;
      }

      if (pixel) {
        PpuZbufType z = (tile & 0x2000) ? zhi : zlo;
        if (bpp < 8)
          z += (tile & 0x1c00) >> pal_shift;
        PpuZbufType zv = z + (PpuZbufType)pixel;
        int i = 0;
        do {
          if (z > dstz[i])
            dstz[i] = zv;
        } while (++i != w);
      }
    } while (x += w, dstz += w, w = size, x < x2);
  }
}

/* Mode 2/4 offset-per-tile: each 8px screen column can replace H and/or V
 * scroll from BG3. ppu_handleOPT for Modes 2 and 4, on the offset words
 * PpuMode2HasOpt/PpuMode4HasOpt just read (g_opt_word). Column 0 never
 * applies OPT. */
static inline void PpuOptApply(const Ppu *ppu, uint layer, int *lx, int *ly) {
  const int x = *lx, y = *ly;
  const int column = ((x - (x & 0x7)) - (ppu->bgLayer[layer].hScroll & 0xfff8)) >> 3;
  if (column > 0) {
    const int valid = layer == 0 ? 0x2000 : 0x4000;
    uint16_t hOffset = g_opt_word[0][column - 1];
    uint16_t vOffset = 0;
    if (ppu->mode == 4) {
      if (hOffset & 0x8000) {
        vOffset = hOffset;
        hOffset = 0;
      }
    } else {
      vOffset = g_opt_word[1][column - 1];
    }
    if (hOffset & valid) *lx = ((hOffset & 0x3f8) + (column * 8)) | (x & 0x7);
    if (vOffset & valid) *ly = (vOffset & 0x3ff) + (y - ppu->bgLayer[layer].vScroll);
  }
}

/* One tile fetch per BG tile, decoded once to chunky nibbles (pixel column c
 * is nibble 7 - c, or c when h-flipped); a tile with no set bit draws nothing. */
static void PpuDrawBackground_opt(Ppu *ppu, uint y, bool sub, uint layer,
                                  PpuZbufType zhi, PpuZbufType zlo, int bpp) {
  if (!IS_SCREEN_ENABLED(ppu, sub, layer))
    return;
  PpuWindows win;
  IS_SCREEN_WINDOWED(ppu, sub, layer) ? PpuWindows_Calc(&win, ppu, layer)
                                      : PpuWindows_Clear(&win, ppu, layer);
  PPU_BUF_MARK(sub);
  BgLayer *bglayer = &ppu->bgLayer[layer];
  bool big = bglayer->bigTiles;
  int pal_shift = (bpp == 4) ? 6 : 8;
  unsigned pitch = (unsigned)(4 * bpp);

  for (size_t windex = 0; windex < win.nr; windex++) {
    if (win.bits & (1 << windex))
      continue;
    int x = win.edges[windex];
    int x2 = win.edges[windex + 1];
    PpuZbufType *dstz = ppu->bgBuffers[sub].data + x + kPpuExtraLeftRight;
    int run;
    do {
      /* A run must stay inside one BG tile: tiles start where (x + hScroll) & 7
       * is 0, not at screen x & 7. OPT replaces only the coarse bits of lx, so
       * this fine phase holds for the replaced position too. */
      run = IntMin(8 - ((x + bglayer->hScroll) & 7), x2 - x);
      int lx = x + bglayer->hScroll;
      int ly = (int)y + bglayer->vScroll;
      PpuOptApply(ppu, layer, &lx, &ly);
      lx &= 0x3ff;
      ly &= 0x3ff;

      int tileBitsX = big ? 4 : 3;
      int tileHighBitX = big ? 0x200 : 0x100;
      int tileBitsY = big ? 4 : 3;
      int tileHighBitY = big ? 0x200 : 0x100;
      uint16_t tilemapAdr = (uint16_t)(bglayer->tilemapAdr
          + (((ly >> tileBitsY) & 0x1f) << 5 | ((lx >> tileBitsX) & 0x1f)));
      if ((lx & tileHighBitX) && bglayer->tilemapWider)
        tilemapAdr += 0x400;
      if ((ly & tileHighBitY) && bglayer->tilemapHigher)
        tilemapAdr += bglayer->tilemapWider ? 0x800 : 0x400;
      uint16_t tile = ppu->vram[tilemapAdr & 0x7fff];

      int row = (tile & 0x8000) ? 7 - (ly & 7) : (ly & 7);
      uint32 tileNum = PpuBgCharFromMap(tile, (uint)lx, (uint)ly, big);
      unsigned adr = (bglayer->tileAdr + tileNum * pitch + (unsigned)row) & 0x7fff;
      uint32 bits = ppu->vram[adr];
      uint32 bits_hi = 0;
      if (bpp >= 4)
        bits |= (uint32)ppu->vram[(adr + 8) & 0x7fff] << 16;
      if (bpp >= 8)
        bits_hi = ppu->vram[(adr + 16) & 0x7fff]
                | (uint32)ppu->vram[(adr + 24) & 0x7fff] << 16;
      if (bits | bits_hi) {
        PpuZbufType z = (tile & 0x2000) ? zhi : zlo;
        if (bpp < 8)
          z += (tile & 0x1c00) >> pal_shift;
        const uint32 lo = (bpp >= 4) ? PpuDecode4bpp(bits) : PpuDecode2bpp(bits);
        const uint32 hi = (bpp >= 8) ? PpuDecode4bpp(bits_hi) : 0;
        const unsigned flip = (tile & 0x4000) ? 0u : 7u;
        for (int i = 0; i < run; i++) {
          const unsigned sh = 4u * (((unsigned)(lx + i) & 7u) ^ flip);
          int pixel = (int)((lo >> sh) & 0xf);
          if (bpp >= 8)
            pixel |= (int)((hi >> sh) & 0xf) << 4;
          if (pixel && z > dstz[i])
            dstz[i] = z + (PpuZbufType)pixel;
        }
      }
    } while (x += run, dstz += run, x < x2);
  }
}

/* Mode 5/6: 512-wide layer, 256-wide output. LakeSnes samples
 * lx = (x + hofs)*2 + (sub ? 0 : 1) so the main screen keeps the odd
 * hires pixels (the RGB565 path never averages the pair). Tiles are
 * always 16 pixels wide in that 512-space; 16×16 if bigTiles. */
static void PpuDrawBackground_hires(Ppu *ppu, uint y, bool sub, uint layer,
                                    PpuZbufType zhi, PpuZbufType zlo, int bpp) {
  if (!IS_SCREEN_ENABLED(ppu, sub, layer))
    return;
  PpuWindows win;
  IS_SCREEN_WINDOWED(ppu, sub, layer) ? PpuWindows_Calc(&win, ppu, layer)
                                      : PpuWindows_Clear(&win, ppu, layer);
  PPU_BUF_MARK(sub);
  BgLayer *bglayer = &ppu->bgLayer[layer];
  bool big = bglayer->bigTiles;
  bool mosaic = IS_MOSAIC_ENABLED(ppu, layer) && ppu->mosaicSize > 1;
  int phase = (sub || mosaic) ? 0 : 1;
  int pal_shift = (bpp == 4) ? 6 : 8;
  unsigned tile_pitch = (unsigned)(4 * bpp);
  bool do_opt = ppu->mode == 6;

  /* Streaming path for Mode 5 without mosaic, OPT or interlace: walk the
   * tilemap sequentially (like the 4bpp drawer) and subsample every other
   * hires pixel via chunky decode instead of per-pixel bit extraction. */
  if (!mosaic && !do_opt && !ppu->interlace && !big) {
    int ly = ((int)y + (int)bglayer->vScroll) & 0x3ff;
    int sc_row = (ly >> 3) & 0x1f;
    int sc_y_hi = (ly & 0x100) && bglayer->tilemapHigher;
    int tile_row_n = bglayer->tilemapAdr + (sc_row << 5);
    int tile_row_w = sc_y_hi ? (bglayer->tilemapWider ? 0x800 : 0x400) : 0;

    for (size_t windex = 0; windex < win.nr; windex++) {
      if (win.bits & (1 << windex))
        continue;
      int x = win.edges[windex];
      int x2 = win.edges[windex + 1];
      PpuZbufType *dstz = ppu->bgBuffers[sub].data + x + kPpuExtraLeftRight;

      while (x < x2) {
        int lx = ((x + (int)bglayer->hScroll) * 2 + phase) & 0x3ff;
        int sc_col = (lx >> 4) & 0x1f;
        uint16_t tma = (uint16_t)(tile_row_n + sc_col);
        if ((lx & 0x200) && bglayer->tilemapWider)
          tma += 0x400;
        tma += tile_row_w;
        uint16_t tile = ppu->vram[tma & 0x7fff];

        int row = (tile & 0x8000) ? 7 - (ly & 7) : (ly & 7);
        uint32 tileNum = tile & 0x3ff;
        if (((bool)(lx & 8)) ^ ((bool)(tile & 0x4000))) tileNum += 1;
        unsigned adr = (bglayer->tileAdr + tileNum * tile_pitch + (unsigned)row) & 0x7fff;
        uint32 bits = ppu->vram[adr];
        if (bpp >= 4)
          bits |= (uint32)ppu->vram[(adr + 8) & 0x7fff] << 16;

        int run = IntMin((9 - (lx & 7)) / 2, x2 - x);

        if (bits) {
          uint32 chunky = (bpp >= 4) ? PpuDecode4bpp(bits) : PpuDecode2bpp(bits);
          PpuZbufType z = ((tile & 0x2000) ? zhi : zlo)
                        + ((tile & 0x1c00) >> pal_shift);
          if (tile & 0x4000) {
            for (int i = 0; i < run; i++) {
              int pixel = (chunky >> (4 * ((lx + 2 * i) & 7))) & 0xf;
              if (pixel && z > dstz[i])
                dstz[i] = z + (PpuZbufType)pixel;
            }
          } else {
            for (int i = 0; i < run; i++) {
              int pixel = (chunky >> (4 * (7 - ((lx + 2 * i) & 7)))) & 0xf;
              if (pixel && z > dstz[i])
                dstz[i] = z + (PpuZbufType)pixel;
            }
          }
        }

        x += run;
        dstz += run;
      }
    }
    return;
  }

  for (size_t windex = 0; windex < win.nr; windex++) {
    if (win.bits & (1 << windex))
      continue;
    int x = win.edges[windex];
    int x2 = win.edges[windex + 1];
    PpuZbufType *dstz = ppu->bgBuffers[sub].data + x + kPpuExtraLeftRight;
    int run;
    do {
      int sx = x, sy = (int)y;
      if (mosaic) {
        sx -= sx % ppu->mosaicSize;
        sy -= (sy - (int)ppu->mosaicStartLine) % ppu->mosaicSize;
      }
      int lx = (sx + (int)bglayer->hScroll) * 2 + phase;
      int ly = sy;
      if (ppu->interlace) {
        ly *= 2;
        ly += (ppu->evenFrame || mosaic) ? 0 : 1;
      }
      ly += (int)bglayer->vScroll;
      if (do_opt)
        ppu_handleOPT(ppu, (int)layer, &lx, &ly);
      lx &= 0x3ff;
      ly &= 0x3ff;

      int tileBitsY = big ? 4 : 3;
      int tileHighBitY = big ? 0x200 : 0x100;
      uint16_t tilemapAdr = (uint16_t)(bglayer->tilemapAdr
          + (((ly >> tileBitsY) & 0x1f) << 5 | ((lx >> 4) & 0x1f)));
      if ((lx & 0x200) && bglayer->tilemapWider)
        tilemapAdr += 0x400;
      if ((ly & tileHighBitY) && bglayer->tilemapHigher)
        tilemapAdr += bglayer->tilemapWider ? 0x800 : 0x400;
      uint16_t tile = ppu->vram[tilemapAdr & 0x7fff];

      int row = (tile & 0x8000) ? 7 - (ly & 7) : (ly & 7);
      uint32 tileNum = tile & 0x3ff;
      if (((bool)(lx & 8)) ^ ((bool)(tile & 0x4000))) tileNum += 1;
      if (big && (((bool)(ly & 8)) ^ ((bool)(tile & 0x8000)))) tileNum += 0x10;
      unsigned adr = (bglayer->tileAdr + tileNum * tile_pitch + (unsigned)row) & 0x7fff;
      uint32 bits = ppu->vram[adr];
      if (bpp >= 4)
        bits |= (uint32)ppu->vram[(adr + 8) & 0x7fff] << 16;

      PpuZbufType z = (tile & 0x2000) ? zhi : zlo;
      z += (tile & 0x1c00) >> pal_shift;

      if (mosaic) {
        run = IntMin(ppu->mosaicSize - (x % ppu->mosaicSize), x2 - x);
        int col = (tile & 0x4000) ? (lx & 7) : 7 - (lx & 7);
        int pixel = ((bits >> col) & 1) | ((bits >> (7 + col)) & 2);
        if (bpp >= 4)
          pixel |= ((bits >> (14 + col)) & 4) | ((bits >> (21 + col)) & 8);
        if (pixel) {
          PpuZbufType zv = z + (PpuZbufType)pixel;
          for (int i = 0; i < run; i++) {
            if (z > dstz[i])
              dstz[i] = zv;
          }
        }
      } else {
        run = IntMin((9 - (lx & 7)) / 2, x2 - x);
        for (int i = 0; i < run; i++) {
          int col = (tile & 0x4000) ? ((lx + 2 * i) & 7) : 7 - ((lx + 2 * i) & 7);
          int pixel = ((bits >> col) & 1) | ((bits >> (7 + col)) & 2);
          if (bpp >= 4)
            pixel |= ((bits >> (14 + col)) & 4) | ((bits >> (21 + col)) & 8);
          if (pixel && z > dstz[i])
            dstz[i] = z + (PpuZbufType)pixel;
        }
      }
    } while (x += run, dstz += run, x < x2);
  }
}

/* The full-tile middle of a 4bpp layer pass, 8x8 tiles, as its own function.
 * Inside PpuDrawBackground_4bpp it shared registers with the window loop, the
 * clipped edges and the 16x16 path, and reloaded and stored about nine values
 * on the stack per tile; here the walk state, the two tile bases and the two
 * z bases stay in registers for the whole run. The body is the production
 * path of the loop it replaces (OPAQUE_TILE on, every ablation and census
 * off), expression for expression, so the output is the same. The tilemap
 * walk state goes in and comes back through `tw`. */
#define SNES_PPU_BG4_RUN 1
typedef struct { const uint16 *tp, *last, *next; } PpuTileWalk;

__attribute__((noinline))
static PpuZbufType *PpuBg4FullTiles(const uint16 *vram, PpuTileWalk *tw, PpuZbufType *dstz, uint n,
                                    uint32 tileadrs, uint32 zs, bool no_ztest) {
  /* tileadrs = tileadr1 << 16 | tileadr0 and zs = zhi << 16 | zlo: one
   * register each instead of two stack slots. The pixel steps consume the
   * decoded word one nibble at a time (c >>= 4 / c <<= 4), so one value is
   * live instead of eight precomputed extracts that spilled. */
  const uint16 *tp = tw->tp, *tp_last = tw->last, *tp_next = tw->next;
#define R_STEP(i, nib, adv, TEST, STORE) do { PpuZbufType *d_ = &dstz[i]; uint32 px_ = (nib); adv; if (TEST) *d_ = STORE; } while (0)
#define R_RUN(nib, adv, TEST, STORE) do { \
    R_STEP(0, nib, adv, TEST, STORE); R_STEP(1, nib, adv, TEST, STORE); \
    R_STEP(2, nib, adv, TEST, STORE); R_STEP(3, nib, adv, TEST, STORE); \
    R_STEP(4, nib, adv, TEST, STORE); R_STEP(5, nib, adv, TEST, STORE); \
    R_STEP(6, nib, adv, TEST, STORE); R_STEP(7, nib, adv, TEST, STORE); } while (0)
/* non-flipped tiles (bit 0x4000) read nibble i = low first; flipped read 7-i = high first */
#define R_LO c & 0xf
#define R_LO_ADV c >>= 4
#define R_HI c >> 28
#define R_HI_ADV c <<= 4
  /* Consecutive tilemap words repeat -- 38-47% of tiles in every replay
   * measured (Zelda gameplay and intro, Castlevania) -- and an equal word is
   * the same row of the same tile with the same palette and priority, since
   * the row base, the tile number and the z all come from it. So keep the
   * previous tile's decoded row, z and opacity, and on a repeat skip the
   * fetch, the decode, the z select and the opacity test: about thirty
   * instructions for one compare. A blank row decodes to c == 0. */
  uint32 last_tile = 0x10000u, c0 = 0, opaque = 0;   /* 0x10000 is not a tile word */
  PpuZbufType z = 0;
  do {
    uint32 tile = *tp;
    if (tp != tp_last) tp += 1; else tp = tp_next, tp_next = tp_last - 31, tp_last = tp + 31;
    if (tile != last_tile) {
      last_tile = tile;
      int ta = (tile & 0x8000) ? (int)(tileadrs >> 16) : (int)(tileadrs & 0xffff);
      z = (tile & 0x2000) ? (PpuZbufType)(zs >> 16) : (PpuZbufType)zs;
      const uint16 *addr = &vram[(ta + (tile & 0x3ff) * 16) & 0x7fff];
      uint32 bits = addr[0] | addr[8] << 16;
      c0 = bits ? PpuDecode4bpp(bits) : 0;
      z += ((tile & 0x1c00) >> 6);
      opaque = ((c0 | c0 >> 1 | c0 >> 2 | c0 >> 3) & 0x11111111u) == 0x11111111u;
    }
    if (c0) {
      uint32 c = c0;
      if (opaque) {
        if (no_ztest) {
          if (tile & 0x4000) R_RUN(R_LO, R_LO_ADV, 1, z + px_);
          else               R_RUN(R_HI, R_HI_ADV, 1, z + px_);
        } else if (tile & 0x4000) {
          R_RUN(R_LO, R_LO_ADV, z > *d_, z + px_);
        } else {
          R_RUN(R_HI, R_HI_ADV, z > *d_, z + px_);
        }
      } else if (no_ztest) {
        if (tile & 0x4000) R_RUN(R_LO, R_LO_ADV, px_, z + px_);
        else               R_RUN(R_HI, R_HI_ADV, px_, z + px_);
      } else if (tile & 0x4000) {
        R_RUN(R_LO, R_LO_ADV, px_ && z > *d_, z + px_);
      } else {
        R_RUN(R_HI, R_HI_ADV, px_ && z > *d_, z + px_);
      }
    }
    dstz += 8;
  } while (--n);
#undef R_STEP
#undef R_RUN
#undef R_LO
#undef R_LO_ADV
#undef R_HI
#undef R_HI_ADV
  tw->tp = tp, tw->last = tp_last, tw->next = tp_next;
  return dstz;
}

// Draw a whole line of a 4bpp background layer into bgBuffers
static void PpuDrawBackground_4bpp(Ppu *ppu, uint y, bool sub, uint layer, PpuZbufType zhi, PpuZbufType zlo) {
/* SNES_ABLATE_BG=2: keep the tilemap walk and the VRAM fetch, delete only the
 * decode, the z-compare and the store. That is exactly the part a Thumb-2
 * rewrite of this loop could reach -- =1 also deletes the walk and the fetch,
 * which it could not -- so the two ablations bracket what the project is worth.
 * With the pixel macros empty, `chunky` is dead and gcc removes the decode too.
 * WRONG OUTPUT, frame counter only. */
#define DO_PIXEL(i) do { \
  pixel = (bits >> i) & 1 | (bits >> (7 + i)) & 2 | (bits >> (14 + i)) & 4 | (bits >> (21 + i)) & 8; \
  if (pixel && z > dstz[i]) dstz[i] = z + pixel; } while (0)
#define DO_PIXEL_HFLIP(i) do { \
  pixel = (bits >> (7 - i)) & 1 | (bits >> (14 - i)) & 2 | (bits >> (21 - i)) & 4 | (bits >> (28 - i)) & 8; \
  if (pixel && z > dstz[i]) dstz[i] = z + pixel; } while (0)
#define DO_CHUNKY_PIXEL(i) do { \
  pixel = (chunky >> (4 * i)) & 0xf; \
  if (pixel && z > dstz[i]) dstz[i] = z + pixel; } while (0)
#define DO_CHUNKY_PIXEL_HFLIP(i) do { \
  pixel = (chunky >> (4 * (7 - i))) & 0xf; \
  if (pixel && z > dstz[i]) dstz[i] = z + pixel; } while (0)
#define DO_TOP_CHUNKY_PIXEL(i) do { \
  pixel = (chunky >> (4 * i)) & 0xf; \
  if (pixel) dstz[i] = z + pixel; } while (0)
#define DO_TOP_CHUNKY_PIXEL_HFLIP(i) do { \
  pixel = (chunky >> (4 * (7 - i))) & 0xf; \
  if (pixel) dstz[i] = z + pixel; } while (0)
/* A FULLY OPAQUE tile: every nibble non-zero, so `if (pixel)` is provably true
 * eight times out of eight. Onto a virgin buffer the z compare cannot fail
 * either, and the pixel becomes an unconditional store -- no test, no load, no
 * branch. Counted on the rig, Zelda 3: 38% of main-screen tiles and 86% of
 * SUB-screen ones, and the subscreen is 65% of all tile decode and runs exactly
 * one pass a line, so it is virgin whenever the line has no sprites.
 *
 * This is the shape that has won on this loop every time and the one that lost
 * every time it was violated: SNES_PPU_SIMD_PIXELS removed a skip that was
 * paying (-7.5 fps) and SNES_PPU_COARSE_SKIP tried to predict which pixels were
 * transparent (+0.22, noise). Here nothing is predicted -- the tile has been
 * measured, once, in four ALU ops. */
#define DO_FLAT_CHUNKY_PIXEL(i)       do { \
  dstz[i] = z + ((chunky >> (4 * i)) & 0xf); } while (0)
#define DO_FLAT_CHUNKY_PIXEL_HFLIP(i) do { \
  dstz[i] = z + ((chunky >> (4 * (7 - i))) & 0xf); } while (0)
#define DO_OPAQUE_CHUNKY_PIXEL(i) do { \
  pixel = (chunky >> (4 * i)) & 0xf; \
  if (z > dstz[i]) dstz[i] = z + pixel; } while (0)
#define DO_OPAQUE_CHUNKY_PIXEL_HFLIP(i) do { \
  pixel = (chunky >> (4 * (7 - i))) & 0xf; \
  if (z > dstz[i]) dstz[i] = z + pixel; } while (0)
/* CLOSED, with the number: the same opaque-tile path in the 2bpp drawer (BG3 in
 * mode 1) measured **56.90 against 56.95** on hardware, three runs each -- fully
 * inside the spread. The rig had already said why: BG3 is not enabled in the
 * window it runs and every 2bpp census counter reads zero, so there was no
 * stimulus to price. In a loop where an unexecuted branch costs 0.8 fps, a path
 * that measures nothing is a liability rather than a neutral, so it is not
 * carried. g_t2_full/g_t2_mixed remain under SNES_RENDER_CENSUS for whoever
 * finds a scene that does drive BG3. */
#define READ_BITS(ta, tile) (PPU_PROBE_VRAM_ADR((ta) + (tile) * 16), addr = &ppu->vram[((ta) + (tile) * 16) & 0x7fff], addr[0] | addr[8] << 16)
#define PPU_PIPE_DRAW_4BPP(tile_, bits_) do {                                  \
    if (bits_) {                                                               \
      PPU_ABLATE_KEEP_BITS(bits_);                                             \
      uint32 chunky = PpuDecode4bpp(bits_);                                    \
      PpuZbufType z = (((tile_) & 0x2000) ? zhi : zlo)                         \
                    + (((tile_) & 0x1c00) >> kPaletteShift);                   \
      if ((tile_) & 0x4000) {                                                  \
        DO_CHUNKY_PIXEL(0); DO_CHUNKY_PIXEL(1); DO_CHUNKY_PIXEL(2); DO_CHUNKY_PIXEL(3); \
        DO_CHUNKY_PIXEL(4); DO_CHUNKY_PIXEL(5); DO_CHUNKY_PIXEL(6); DO_CHUNKY_PIXEL(7); \
      } else {                                                                 \
        DO_CHUNKY_PIXEL_HFLIP(0); DO_CHUNKY_PIXEL_HFLIP(1); DO_CHUNKY_PIXEL_HFLIP(2); DO_CHUNKY_PIXEL_HFLIP(3); \
        DO_CHUNKY_PIXEL_HFLIP(4); DO_CHUNKY_PIXEL_HFLIP(5); DO_CHUNKY_PIXEL_HFLIP(6); DO_CHUNKY_PIXEL_HFLIP(7); \
      }                                                                        \
    }                                                                          \
  } while (0)
  enum { kPaletteShift = 6 };
  if (!IS_SCREEN_ENABLED(ppu, sub, layer))
    return;  // layer is completely hidden
  if (IS_MOSAIC_ENABLED(ppu, layer) && ppu->mosaicSize > 1) {
    PpuDrawBackground_mosaic(ppu, y, sub, layer, zhi, zlo, 4);
    return;
  }
  const bool no_ztest = PPU_BUF_VIRGIN(sub) && (uint32)zlo > (uint32)kPpuBackdropZ;
  PPU_BUF_MARK(sub);
  PpuWindows win;
  IS_SCREEN_WINDOWED(ppu, sub, layer) ? PpuWindows_Calc(&win, ppu, layer) : PpuWindows_Clear(&win, ppu, layer);
  BgLayer *bglayer = &ppu->bgLayer[layer];
  y += bglayer->vScroll;
  const bool big = bglayer->bigTiles;
  const int y_shift = big ? 4 : 3;
  const int y_screen = big ? 0x200 : 0x100;
  int sc_offs = bglayer->tilemapAdr + (((y >> y_shift) & 0x1f) << 5);
  if ((y & y_screen) && bglayer->tilemapHigher)
    sc_offs += bglayer->tilemapWider ? 0x800 : 0x400;
  const uint16 *tps[2] = {
    &ppu->vram[sc_offs & 0x7fff],
    &ppu->vram[sc_offs + (bglayer->tilemapWider ? 0x400 : 0) & 0x7fff]
  };
  int tileadr = ppu->bgLayer[layer].tileAdr, pixel;
  int tileadr1 = tileadr + 7 - (y & 0x7), tileadr0 = tileadr + (y & 0x7);
  const uint16 *addr;
  for (size_t windex = 0; windex < win.nr; windex++) {
    if (win.bits & (1 << windex))
      continue;  // layer is disabled for this window part
    uint x = win.edges[windex] + bglayer->hScroll;
    uint w = win.edges[windex + 1] - win.edges[windex];
    PpuZbufType *dstz = ppu->bgBuffers[sub].data + win.edges[windex] + kPpuExtraLeftRight;
    const int x_shift = big ? 4 : 3;
    const int x_screen = big ? 9 : 8;
    const uint16 *tp = tps[x >> x_screen & 1] + ((x >> x_shift) & 0x1f);
    const uint16 *tp_last = tps[x >> x_screen & 1] + 31;
    const uint16 *tp_next = tps[(x >> x_screen & 1) ^ 1];
#define NEXT_TP() if (tp != tp_last) tp += 1; else tp = tp_next, tp_next = tp_last - 31, tp_last = tp + 31;
#define NEXT_MAP() do { if (!big || (x & 8)) { NEXT_TP(); } } while (0)
    // Handle clipped pixels on left side
    if (x & 7) {
      int curw = IntMin(8 - (x & 7), w);
      int clip = curw;
      w -= curw;
      uint32 tile = PPU_PROBE_VRAM_PTR(ppu, tp);
      NEXT_MAP();
      int ta = (tile & 0x8000) ? tileadr1 : tileadr0;
      PpuZbufType z = (tile & 0x2000) ? zhi : zlo;
      uint32 bits = READ_BITS(ta, PpuBgCharFromMap(tile, x, y, big));
      if (bits) {
        z += ((tile & 0x1c00) >> kPaletteShift);
        if (tile & 0x4000) {
          bits >>= (x & 7);
          do DO_PIXEL(0); while (bits >>= 1, dstz++, --curw);
        } else {
          bits <<= (x & 7);
          do DO_PIXEL_HFLIP(0); while (bits <<= 1, dstz++, --curw);
        }
      } else {
        dstz += clip;
      }
      x += clip;
    }
    // Handle full tiles in the middle
    if (!big && w >= 8) {
      PpuTileWalk tw = { tp, tp_last, tp_next };
      uint n = w >> 3;
      dstz = PpuBg4FullTiles(ppu->vram, &tw, dstz, n,
                             (uint32)(uint16)tileadr1 << 16 | (uint16)tileadr0,
                             (uint32)(uint16)zhi << 16 | (uint16)zlo, no_ztest);
      tp = tw.tp, tp_last = tw.last, tp_next = tw.next;
      w -= n << 3, x += n << 3;
    }
    while (w >= 8) {
      uint32 tile = PPU_PROBE_VRAM_PTR(ppu, tp);
      NEXT_MAP();
      int ta = (tile & 0x8000) ? tileadr1 : tileadr0;
      PpuZbufType z = (tile & 0x2000) ? zhi : zlo;
      uint32 bits = READ_BITS(ta, PpuBgCharFromMap(tile, x, y, big));
      if (bits) {
        PPU_ABLATE_KEEP_BITS(bits);
        uint32 chunky = PpuDecode4bpp(bits);
        z += ((tile & 0x1c00) >> kPaletteShift);
        /* Four ALU ops decide it: OR the word down by 1, 2 and 3 and keep bit 0
         * of every nibble. All eight set means no nibble is zero. */
        const uint32 nz = (chunky | chunky >> 1 | chunky >> 2 | chunky >> 3) & 0x11111111u;
        if (nz == 0x11111111u) {
          if (no_ztest) {
            if (tile & 0x4000) {
              DO_FLAT_CHUNKY_PIXEL(0); DO_FLAT_CHUNKY_PIXEL(1); DO_FLAT_CHUNKY_PIXEL(2); DO_FLAT_CHUNKY_PIXEL(3);
              DO_FLAT_CHUNKY_PIXEL(4); DO_FLAT_CHUNKY_PIXEL(5); DO_FLAT_CHUNKY_PIXEL(6); DO_FLAT_CHUNKY_PIXEL(7);
            } else {
              DO_FLAT_CHUNKY_PIXEL_HFLIP(0); DO_FLAT_CHUNKY_PIXEL_HFLIP(1); DO_FLAT_CHUNKY_PIXEL_HFLIP(2); DO_FLAT_CHUNKY_PIXEL_HFLIP(3);
              DO_FLAT_CHUNKY_PIXEL_HFLIP(4); DO_FLAT_CHUNKY_PIXEL_HFLIP(5); DO_FLAT_CHUNKY_PIXEL_HFLIP(6); DO_FLAT_CHUNKY_PIXEL_HFLIP(7);
            }
          } else if (tile & 0x4000) {
            DO_OPAQUE_CHUNKY_PIXEL(0); DO_OPAQUE_CHUNKY_PIXEL(1); DO_OPAQUE_CHUNKY_PIXEL(2); DO_OPAQUE_CHUNKY_PIXEL(3);
            DO_OPAQUE_CHUNKY_PIXEL(4); DO_OPAQUE_CHUNKY_PIXEL(5); DO_OPAQUE_CHUNKY_PIXEL(6); DO_OPAQUE_CHUNKY_PIXEL(7);
          } else {
            DO_OPAQUE_CHUNKY_PIXEL_HFLIP(0); DO_OPAQUE_CHUNKY_PIXEL_HFLIP(1); DO_OPAQUE_CHUNKY_PIXEL_HFLIP(2); DO_OPAQUE_CHUNKY_PIXEL_HFLIP(3);
            DO_OPAQUE_CHUNKY_PIXEL_HFLIP(4); DO_OPAQUE_CHUNKY_PIXEL_HFLIP(5); DO_OPAQUE_CHUNKY_PIXEL_HFLIP(6); DO_OPAQUE_CHUNKY_PIXEL_HFLIP(7);
          }
        } else
        if (no_ztest) {
          /* Buffer still holds nothing but backdrop, and this layer's floor is
           * above it: the compare cannot fail, so do not make it. The branch is
           * loop-invariant and perfectly predicted; what it drops is eight loads
           * and eight compares. */
          if (tile & 0x4000) {
            PPU_IF_LOW4  { DO_TOP_CHUNKY_PIXEL(0); DO_TOP_CHUNKY_PIXEL(1); DO_TOP_CHUNKY_PIXEL(2); DO_TOP_CHUNKY_PIXEL(3); }
            PPU_IF_HIGH4 { DO_TOP_CHUNKY_PIXEL(4); DO_TOP_CHUNKY_PIXEL(5); DO_TOP_CHUNKY_PIXEL(6); DO_TOP_CHUNKY_PIXEL(7); }
          } else {
            PPU_IF_HIGH4 { DO_TOP_CHUNKY_PIXEL_HFLIP(0); DO_TOP_CHUNKY_PIXEL_HFLIP(1); DO_TOP_CHUNKY_PIXEL_HFLIP(2); DO_TOP_CHUNKY_PIXEL_HFLIP(3); }
            PPU_IF_LOW4  { DO_TOP_CHUNKY_PIXEL_HFLIP(4); DO_TOP_CHUNKY_PIXEL_HFLIP(5); DO_TOP_CHUNKY_PIXEL_HFLIP(6); DO_TOP_CHUNKY_PIXEL_HFLIP(7); }
          }
        } else if (tile & 0x4000) {
          PPU_IF_LOW4  { DO_CHUNKY_PIXEL(0); DO_CHUNKY_PIXEL(1); DO_CHUNKY_PIXEL(2); DO_CHUNKY_PIXEL(3); }
          PPU_IF_HIGH4 { DO_CHUNKY_PIXEL(4); DO_CHUNKY_PIXEL(5); DO_CHUNKY_PIXEL(6); DO_CHUNKY_PIXEL(7); }
        } else {
          PPU_IF_HIGH4 { DO_CHUNKY_PIXEL_HFLIP(0); DO_CHUNKY_PIXEL_HFLIP(1); DO_CHUNKY_PIXEL_HFLIP(2); DO_CHUNKY_PIXEL_HFLIP(3); }
          PPU_IF_LOW4  { DO_CHUNKY_PIXEL_HFLIP(4); DO_CHUNKY_PIXEL_HFLIP(5); DO_CHUNKY_PIXEL_HFLIP(6); DO_CHUNKY_PIXEL_HFLIP(7); }
        }
      }
      dstz += 8, w -= 8, x += 8;
    }
    // Handle remaining clipped part
    if (w) {
      uint32 tile = PPU_PROBE_VRAM_PTR(ppu, tp);
      int ta = (tile & 0x8000) ? tileadr1 : tileadr0;
      PpuZbufType z = (tile & 0x2000) ? zhi : zlo;
      uint32 bits = READ_BITS(ta, PpuBgCharFromMap(tile, x, y, big));
      if (bits) {
        z += ((tile & 0x1c00) >> kPaletteShift);
        if (tile & 0x4000) {
          do DO_PIXEL(0); while (bits >>= 1, dstz++, --w);
        } else {
          do DO_PIXEL_HFLIP(0); while (bits <<= 1, dstz++, --w);
        }
      }
    }
  }
#undef PPU_PIPE_DRAW_4BPP
#undef DO_TOP_CHUNKY_PIXEL_HFLIP
#undef DO_TOP_CHUNKY_PIXEL
#undef READ_BITS
#undef DO_CHUNKY_PIXEL_HFLIP
#undef DO_CHUNKY_PIXEL
#undef DO_PIXEL
#undef DO_PIXEL_HFLIP
#undef NEXT_MAP
#undef NEXT_TP
}

/* The full-tile middle of a 2bpp layer pass, 8x8 tiles: the 2bpp twin of
 * PpuBg4FullTiles, for the same reason (registers), with the same streaming
 * nibble steps. 2bpp rows are one VRAM word, pixels are the low two bits of
 * each nibble, the palette shift is 8, and a tile whose bits meet top_mask
 * (or a virgin buffer) skips the z test, exactly as the loop it replaces. */
#define SNES_PPU_BG2_RUN 1
__attribute__((noinline))
static PpuZbufType *PpuBg2FullTiles(const uint16 *vram, PpuTileWalk *tw, PpuZbufType *dstz, uint n,
                                    uint32 tileadrs, uint32 zs, uint32 top_mask, bool no_ztest) {
  const uint16 *tp = tw->tp, *tp_last = tw->last, *tp_next = tw->next;
#define R_STEP(i, nib, adv, TEST) do { PpuZbufType *d_ = &dstz[i]; uint32 px_ = (nib); adv; if (TEST) *d_ = z + px_; } while (0)
#define R_RUN(nib, adv, TEST) do { \
    R_STEP(0, nib, adv, TEST); R_STEP(1, nib, adv, TEST); R_STEP(2, nib, adv, TEST); R_STEP(3, nib, adv, TEST); \
    R_STEP(4, nib, adv, TEST); R_STEP(5, nib, adv, TEST); R_STEP(6, nib, adv, TEST); R_STEP(7, nib, adv, TEST); } while (0)
  do {
    uint32 tile = *tp;
    if (tp != tp_last) tp += 1; else tp = tp_next, tp_next = tp_last - 31, tp_last = tp + 31;
    int ta = (tile & 0x8000) ? (int)(tileadrs >> 16) : (int)(tileadrs & 0xffff);
    PpuZbufType z = (tile & 0x2000) ? (PpuZbufType)(zs >> 16) : (PpuZbufType)zs;
    uint32 bits = vram[(ta + (tile & 0x3ff) * 8) & 0x7fff];
    if (bits) {
      uint32 c = PpuDecode2bpp(bits);
      z += ((tile & 0x1c00) >> 8);
      if (tile & 0x4000) {   /* nibble i = low first */
        if ((tile & top_mask) || no_ztest) R_RUN(c & 3, c >>= 4, px_);
        else                               R_RUN(c & 3, c >>= 4, px_ && z > *d_);
      } else {               /* nibble 7-i = high first */
        if ((tile & top_mask) || no_ztest) R_RUN((c >> 28) & 3, c <<= 4, px_);
        else                               R_RUN((c >> 28) & 3, c <<= 4, px_ && z > *d_);
      }
    }
    dstz += 8;
  } while (--n);
#undef R_STEP
#undef R_RUN
  tw->tp = tp, tw->last = tp_last, tw->next = tp_next;
  return dstz;
}

// Draw a whole line of a 2bpp background layer into bgBuffers.
// top_mask: 0x2000 lets priority-set tiles take the unconditional-store fast
// path -- valid only when this layer's high priority tops every z drawn so
// far (mode 1 BG3). Pass 0 when it does not (mode 0), forcing the z test.
static void PpuDrawBackground_2bpp(Ppu *ppu, uint y, bool sub, uint layer, PpuZbufType zhi, PpuZbufType zlo, uint16 top_mask) {
#define DO_PIXEL(i) do { \
  pixel = (bits >> i) & 1 | (bits >> (7 + i)) & 2; \
  if (pixel && z > dstz[i]) dstz[i] = z + pixel; } while (0)
#define DO_PIXEL_HFLIP(i) do { \
  pixel = (bits >> (7 - i)) & 1 | (bits >> (14 - i)) & 2; \
  if (pixel && z > dstz[i]) dstz[i] = z + pixel; } while (0)
#define DO_CHUNKY_PIXEL(i) do { \
  pixel = (chunky >> (4 * i)) & 3; \
  if (pixel && z > dstz[i]) dstz[i] = z + pixel; } while (0)
#define DO_CHUNKY_PIXEL_HFLIP(i) do { \
  pixel = (chunky >> (4 * (7 - i))) & 3; \
  if (pixel && z > dstz[i]) dstz[i] = z + pixel; } while (0)
#define DO_TOP_CHUNKY_PIXEL(i) do { \
  pixel = (chunky >> (4 * i)) & 3; \
  if (pixel) dstz[i] = z + pixel; } while (0)
#define DO_TOP_CHUNKY_PIXEL_HFLIP(i) do { \
  pixel = (chunky >> (4 * (7 - i))) & 3; \
  if (pixel) dstz[i] = z + pixel; } while (0)
#define READ_BITS(ta, tile) (PPU_PROBE_VRAM_ADR((ta) + (tile) * 8), addr = &ppu->vram[((ta) + (tile) * 8) & 0x7fff], addr[0])
  enum { kPaletteShift = 8 };
  if (!IS_SCREEN_ENABLED(ppu, sub, layer))
    return;  // layer is completely hidden
  if (IS_MOSAIC_ENABLED(ppu, layer) && ppu->mosaicSize > 1) {
    PpuDrawBackground_mosaic(ppu, y, sub, layer, zhi, zlo, 2);
    return;
  }
  const bool no_ztest = PPU_BUF_VIRGIN(sub) && (uint32)zlo > (uint32)kPpuBackdropZ;
  PPU_BUF_MARK(sub);
  PpuWindows win;
  IS_SCREEN_WINDOWED(ppu, sub, layer) ? PpuWindows_Calc(&win, ppu, layer) : PpuWindows_Clear(&win, ppu, layer);
  BgLayer *bglayer = &ppu->bgLayer[layer];
  y += bglayer->vScroll;
  const bool big = bglayer->bigTiles;
  const int y_shift = big ? 4 : 3;
  const int y_screen = big ? 0x200 : 0x100;
  int sc_offs = bglayer->tilemapAdr + (((y >> y_shift) & 0x1f) << 5);
  if ((y & y_screen) && bglayer->tilemapHigher)
    sc_offs += bglayer->tilemapWider ? 0x800 : 0x400;
  const uint16 *tps[2] = {
    &ppu->vram[sc_offs & 0x7fff],
    &ppu->vram[sc_offs + (bglayer->tilemapWider ? 0x400 : 0) & 0x7fff]
  };
  int tileadr = ppu->bgLayer[layer].tileAdr, pixel;
  int tileadr1 = tileadr + 7 - (y & 0x7), tileadr0 = tileadr + (y & 0x7);

  const uint16 *addr;
  for (size_t windex = 0; windex < win.nr; windex++) {
    if (win.bits & (1 << windex))
      continue;  // layer is disabled for this window part
    uint x = win.edges[windex] + bglayer->hScroll;
    uint w = win.edges[windex + 1] - win.edges[windex];
    PpuZbufType *dstz = ppu->bgBuffers[sub].data + win.edges[windex] + kPpuExtraLeftRight;
    const int x_shift = big ? 4 : 3;
    const int x_screen = big ? 9 : 8;
    const uint16 *tp = tps[x >> x_screen & 1] + ((x >> x_shift) & 0x1f);
    const uint16 *tp_last = tps[x >> x_screen & 1] + 31;
    const uint16 *tp_next = tps[(x >> x_screen & 1) ^ 1];

#define NEXT_TP() if (tp != tp_last) tp += 1; else tp = tp_next, tp_next = tp_last - 31, tp_last = tp + 31;
#define NEXT_MAP() do { if (!big || (x & 8)) { NEXT_TP(); } } while (0)
    // Handle clipped pixels on left side
    if (x & 7) {
      int curw = IntMin(8 - (x & 7), w);
      int clip = curw;
      w -= curw;
      uint32 tile = PPU_PROBE_VRAM_PTR(ppu, tp);
      NEXT_MAP();
      int ta = (tile & 0x8000) ? tileadr1 : tileadr0;
      PpuZbufType z = (tile & 0x2000) ? zhi : zlo;
      uint32 bits = READ_BITS(ta, PpuBgCharFromMap(tile, x, y, big));
      if (bits) {
        z += ((tile & 0x1c00) >> kPaletteShift);
        if (tile & 0x4000) {
          bits >>= (x & 7);
          do DO_PIXEL(0); while (bits >>= 1, dstz++, --curw);
        } else {
          bits <<= (x & 7);
          do DO_PIXEL_HFLIP(0); while (bits <<= 1, dstz++, --curw);
        }
      } else {
        dstz += clip;
      }
      x += clip;
    }
    // Handle full tiles in the middle
    if (!big && w >= 8) {
      PpuTileWalk tw = { tp, tp_last, tp_next };
      uint n = w >> 3;
      dstz = PpuBg2FullTiles(ppu->vram, &tw, dstz, n,
                             (uint32)(uint16)tileadr1 << 16 | (uint16)tileadr0,
                             (uint32)(uint16)zhi << 16 | (uint16)zlo, top_mask, no_ztest);
      tp = tw.tp, tp_last = tw.last, tp_next = tw.next;
      w -= n << 3, x += n << 3;
    }
    while (w >= 8) {
      uint32 tile = PPU_PROBE_VRAM_PTR(ppu, tp);
      NEXT_MAP();
      int ta = (tile & 0x8000) ? tileadr1 : tileadr0;
      PpuZbufType z = (tile & 0x2000) ? zhi : zlo;
      uint32 bits = READ_BITS(ta, PpuBgCharFromMap(tile, x, y, big));
      if (bits) {
        PPU_ABLATE_KEEP_BITS(bits);
        uint32 chunky = PpuDecode2bpp(bits);
        z += ((tile & 0x1c00) >> kPaletteShift);
        /* In mode 1 this renderer is BG3, whose high priority (0xf2) is above
         * every BG1/BG2/OBJ priority, so the z test is always true and the
         * TOP store can skip it (top_mask = 0x2000). Mode 0 layers have
         * sprites above them at every priority, so they pass top_mask = 0. */
        if (tile & 0x4000) {
          if ((tile & top_mask) || no_ztest) {
            PPU_IF_LOW4  { DO_TOP_CHUNKY_PIXEL(0); DO_TOP_CHUNKY_PIXEL(1); DO_TOP_CHUNKY_PIXEL(2); DO_TOP_CHUNKY_PIXEL(3); }
            PPU_IF_HIGH4 { DO_TOP_CHUNKY_PIXEL(4); DO_TOP_CHUNKY_PIXEL(5); DO_TOP_CHUNKY_PIXEL(6); DO_TOP_CHUNKY_PIXEL(7); }
          } else {
            PPU_IF_LOW4  { DO_CHUNKY_PIXEL(0); DO_CHUNKY_PIXEL(1); DO_CHUNKY_PIXEL(2); DO_CHUNKY_PIXEL(3); }
            PPU_IF_HIGH4 { DO_CHUNKY_PIXEL(4); DO_CHUNKY_PIXEL(5); DO_CHUNKY_PIXEL(6); DO_CHUNKY_PIXEL(7); }
          }
        } else {
          if ((tile & top_mask) || no_ztest) {
            PPU_IF_HIGH4 { DO_TOP_CHUNKY_PIXEL_HFLIP(0); DO_TOP_CHUNKY_PIXEL_HFLIP(1); DO_TOP_CHUNKY_PIXEL_HFLIP(2); DO_TOP_CHUNKY_PIXEL_HFLIP(3); }
            PPU_IF_LOW4  { DO_TOP_CHUNKY_PIXEL_HFLIP(4); DO_TOP_CHUNKY_PIXEL_HFLIP(5); DO_TOP_CHUNKY_PIXEL_HFLIP(6); DO_TOP_CHUNKY_PIXEL_HFLIP(7); }
          } else {
            PPU_IF_HIGH4 { DO_CHUNKY_PIXEL_HFLIP(0); DO_CHUNKY_PIXEL_HFLIP(1); DO_CHUNKY_PIXEL_HFLIP(2); DO_CHUNKY_PIXEL_HFLIP(3); }
            PPU_IF_LOW4  { DO_CHUNKY_PIXEL_HFLIP(4); DO_CHUNKY_PIXEL_HFLIP(5); DO_CHUNKY_PIXEL_HFLIP(6); DO_CHUNKY_PIXEL_HFLIP(7); }
          }
        }
      }
      dstz += 8, w -= 8, x += 8;
    }
    // Handle remaining clipped part
    if (w) {
      uint32 tile = PPU_PROBE_VRAM_PTR(ppu, tp);
      int ta = (tile & 0x8000) ? tileadr1 : tileadr0;
      PpuZbufType z = (tile & 0x2000) ? zhi : zlo;
      uint32 bits = READ_BITS(ta, PpuBgCharFromMap(tile, x, y, big));
      if (bits) {
        z += ((tile & 0x1c00) >> kPaletteShift);
        if (tile & 0x4000) {
          do DO_PIXEL(0); while (bits >>= 1, dstz++, --w);
        } else {
          do DO_PIXEL_HFLIP(0); while (bits <<= 1, dstz++, --w);
        }
      }
    }
  }
#undef NEXT_TP
#undef NEXT_MAP
#undef READ_BITS
#undef DO_TOP_CHUNKY_PIXEL_HFLIP
#undef DO_TOP_CHUNKY_PIXEL
#undef DO_CHUNKY_PIXEL_HFLIP
#undef DO_CHUNKY_PIXEL
#undef DO_PIXEL
#undef DO_PIXEL_HFLIP
}

/* Mode 3/4 BG1: 8bpp, 64 bytes per 8×8 character (four bitplanes). Colour is
 * the pixel itself (no tilemap palette). Same 8-pixel walk as 4bpp, including
 * 16×16 map entries. */
static void PpuDrawBackground_8bpp(Ppu *ppu, uint y, bool sub, uint layer, PpuZbufType zhi, PpuZbufType zlo) {
  if (!IS_SCREEN_ENABLED(ppu, sub, layer))
    return;
  if (IS_MOSAIC_ENABLED(ppu, layer) && ppu->mosaicSize > 1) {
    PpuDrawBackground_mosaic(ppu, y, sub, layer, zhi, zlo, 8);
    return;
  }
  PPU_BUF_MARK(sub);
  PpuWindows win;
  IS_SCREEN_WINDOWED(ppu, sub, layer) ? PpuWindows_Calc(&win, ppu, layer) : PpuWindows_Clear(&win, ppu, layer);
  BgLayer *bglayer = &ppu->bgLayer[layer];
  y += bglayer->vScroll;
  const bool big = bglayer->bigTiles;
  const int y_shift = big ? 4 : 3;
  const int y_screen = big ? 0x200 : 0x100;
  int sc_offs = bglayer->tilemapAdr + (((y >> y_shift) & 0x1f) << 5);
  if ((y & y_screen) && bglayer->tilemapHigher)
    sc_offs += bglayer->tilemapWider ? 0x800 : 0x400;
  const uint16 *tps[2] = {
    &ppu->vram[sc_offs & 0x7fff],
    &ppu->vram[sc_offs + (bglayer->tilemapWider ? 0x400 : 0) & 0x7fff]
  };
  int tileadr = bglayer->tileAdr;
  int tileadr1 = tileadr + 7 - (y & 7), tileadr0 = tileadr + (y & 7);
  int pixel;
#define LOAD_8BPP(ta, ch, lo, hi) do { \
    unsigned a = ((unsigned)(ta) + (unsigned)(ch) * 32u) & 0x7fff; \
    PPU_PROBE_VRAM_ADR(a); \
    (lo) = ppu->vram[a] | (uint32)ppu->vram[(a + 8) & 0x7fff] << 16; \
    (hi) = ppu->vram[(a + 16) & 0x7fff] | (uint32)ppu->vram[(a + 24) & 0x7fff] << 16; \
  } while (0)
#define DO_PIX8() do { \
    pixel = (lo & 1) | (lo >> 7) & 2 | (lo >> 14) & 4 | (lo >> 21) & 8 \
          | ((hi & 1) | (hi >> 7) & 2 | (hi >> 14) & 4 | (hi >> 21) & 8) << 4; \
    if (pixel && z > dstz[0]) dstz[0] = z + pixel; \
  } while (0)
#define DO_PIX8_HFLIP() do { \
    pixel = (lo >> 7) & 1 | (lo >> 14) & 2 | (lo >> 21) & 4 | (lo >> 28) & 8 \
          | ((hi >> 7) & 1 | (hi >> 14) & 2 | (hi >> 21) & 4 | (hi >> 28) & 8) << 4; \
    if (pixel && z > dstz[0]) dstz[0] = z + pixel; \
  } while (0)
#define DO_PIX8_I(i) do { \
    pixel = (lo >> (i)) & 1 | (lo >> (7 + (i))) & 2 | (lo >> (14 + (i))) & 4 | (lo >> (21 + (i))) & 8 \
          | ((hi >> (i)) & 1 | (hi >> (7 + (i))) & 2 | (hi >> (14 + (i))) & 4 | (hi >> (21 + (i))) & 8) << 4; \
    if (pixel && z > dstz[i]) dstz[i] = z + pixel; \
  } while (0)
#define DO_PIX8_HFLIP_I(i) do { \
    pixel = (lo >> (7 - (i))) & 1 | (lo >> (14 - (i))) & 2 | (lo >> (21 - (i))) & 4 | (lo >> (28 - (i))) & 8 \
          | ((hi >> (7 - (i))) & 1 | (hi >> (14 - (i))) & 2 | (hi >> (21 - (i))) & 4 | (hi >> (28 - (i))) & 8) << 4; \
    if (pixel && z > dstz[i]) dstz[i] = z + pixel; \
  } while (0)
  for (size_t windex = 0; windex < win.nr; windex++) {
    if (win.bits & (1 << windex))
      continue;
    uint x = win.edges[windex] + bglayer->hScroll;
    uint w = win.edges[windex + 1] - win.edges[windex];
    PpuZbufType *dstz = ppu->bgBuffers[sub].data + win.edges[windex] + kPpuExtraLeftRight;
    const int x_shift = big ? 4 : 3;
    const int x_screen = big ? 9 : 8;
    const uint16 *tp = tps[x >> x_screen & 1] + ((x >> x_shift) & 0x1f);
    const uint16 *tp_last = tps[x >> x_screen & 1] + 31;
    const uint16 *tp_next = tps[(x >> x_screen & 1) ^ 1];
#define NEXT_TP() if (tp != tp_last) tp += 1; else tp = tp_next, tp_next = tp_last - 31, tp_last = tp + 31
#define NEXT_MAP() do { if (!big || (x & 8)) { NEXT_TP(); } } while (0)
    if (x & 7) {
      int curw = IntMin(8 - (x & 7), w);
      int clip = curw;
      w -= curw;
      uint32 tile = PPU_PROBE_VRAM_PTR(ppu, tp);
      NEXT_MAP();
      int ta = (tile & 0x8000) ? tileadr1 : tileadr0;
      PpuZbufType z = (tile & 0x2000) ? zhi : zlo;
      uint32 lo, hi;
      LOAD_8BPP(ta, PpuBgCharFromMap(tile, x, y, big), lo, hi);
      if (lo | hi) {
        if (tile & 0x4000) {
          lo >>= (x & 7); hi >>= (x & 7);
          do { DO_PIX8(); } while (lo >>= 1, hi >>= 1, dstz++, --curw);
        } else {
          lo <<= (x & 7); hi <<= (x & 7);
          do { DO_PIX8_HFLIP(); } while (lo <<= 1, hi <<= 1, dstz++, --curw);
        }
      } else {
        dstz += clip;
      }
      x += clip;
    }
    while (w >= 8) {
      uint32 tile = PPU_PROBE_VRAM_PTR(ppu, tp);
      NEXT_MAP();
      int ta = (tile & 0x8000) ? tileadr1 : tileadr0;
      PpuZbufType z = (tile & 0x2000) ? zhi : zlo;
      uint32 lo, hi;
      LOAD_8BPP(ta, PpuBgCharFromMap(tile, x, y, big), lo, hi);
      if (lo | hi) {
        if (tile & 0x4000) {
          DO_PIX8_I(0); DO_PIX8_I(1); DO_PIX8_I(2); DO_PIX8_I(3);
          DO_PIX8_I(4); DO_PIX8_I(5); DO_PIX8_I(6); DO_PIX8_I(7);
        } else {
          DO_PIX8_HFLIP_I(0); DO_PIX8_HFLIP_I(1); DO_PIX8_HFLIP_I(2); DO_PIX8_HFLIP_I(3);
          DO_PIX8_HFLIP_I(4); DO_PIX8_HFLIP_I(5); DO_PIX8_HFLIP_I(6); DO_PIX8_HFLIP_I(7);
        }
      }
      dstz += 8, w -= 8, x += 8;
    }
    if (w) {
      uint32 tile = PPU_PROBE_VRAM_PTR(ppu, tp);
      int ta = (tile & 0x8000) ? tileadr1 : tileadr0;
      PpuZbufType z = (tile & 0x2000) ? zhi : zlo;
      uint32 lo, hi;
      LOAD_8BPP(ta, PpuBgCharFromMap(tile, x, y, big), lo, hi);
      if (lo | hi) {
        if (tile & 0x4000) {
          do { DO_PIX8(); } while (lo >>= 1, hi >>= 1, dstz++, --w);
        } else {
          do { DO_PIX8_HFLIP(); } while (lo <<= 1, hi <<= 1, dstz++, --w);
        }
      }
    }
#undef NEXT_MAP
#undef NEXT_TP
  }
#undef DO_PIX8_HFLIP_I
#undef DO_PIX8_I
#undef DO_PIX8_HFLIP
#undef DO_PIX8
#undef LOAD_8BPP
}

/* Rotated / large-field Mode 7 fallback, split out with an explicit noinline so
 * its tile-cell cache state (cur_cell/tilebase) is confined to this frame and
 * does NOT raise register pressure on the sibling Mode 7 loops (dy==0 fast path,
 * mosaic) it would otherwise share an inlined frame with -- the inline version
 * re-solved allocation for the whole blob and spilled the hot path harder. The
 * cache re-fetches the tile map only when the 8x8 cell (xpos>>11, ypos>>11)
 * changes, breaking the per-pixel dependent map->char load that dominates Mode 7
 * on the in-order M7. Bit-identical to the per-pixel loop: a cached tile equals
 * a re-read (VRAM is stable across the line); the outside / char_fill cases are
 * reproduced exactly. (types.h's NOINLINE is a no-op under gcc, so spell the
 * attribute out.) */
static __attribute__((noinline)) void PpuDrawMode7Fallback(Ppu *ppu,
    PpuZbufType *dstz, PpuZbufType *dstz_end, uint32 xpos, uint32 ypos,
    uint32 dx, uint32 dy, uint32 outside_value, bool char_fill, PpuZbufType z) {
  uint32 cur_cell = (uint32)-1;
  int tilebase = 0;
  do {
    if ((uint32)(xpos | ypos) > outside_value) {
      if (!char_fill)
        continue;
      tilebase = 0; cur_cell = (uint32)-2;   /* char fill: tile 0 */
    } else {
      uint32 cell = (ypos >> 11 & 0x7f) * 128 + (xpos >> 11 & 0x7f);
      if (cell != cur_cell) {
        cur_cell = cell;
        tilebase = (PPU_PROBE_VRAM_PTR(ppu, &ppu->vram[cell]) & 0xff) * 64;
      }
    }
    uint8 pixel = PPU_PROBE_VRAM_PTR(ppu, &ppu->vram[tilebase + (ypos >> 8 & 7) * 8 + (xpos >> 8 & 7)]) >> 8;
    if (pixel)
      dstz[0] = pixel + z;
  } while (xpos += dx, ypos += dy, ++dstz != dstz_end);
}

// Assumes it's drawn on an empty backdrop
static void PpuDrawBackground_mode7(Ppu *ppu, uint y, bool sub, PpuZbufType z) {
  int layer = 0;
  if (!IS_SCREEN_ENABLED(ppu, sub, layer))
    return;  // layer is completely hidden
  PPU_BUF_MARK(sub);
  PpuWindows win;
  IS_SCREEN_WINDOWED(ppu, sub, layer) ? PpuWindows_Calc(&win, ppu, layer) : PpuWindows_Clear(&win, ppu, layer);

  // expand 13-bit values to signed values
  int hScroll = ((int16_t)(ppu->m7matrix[6] << 3)) >> 3;
  int vScroll = ((int16_t)(ppu->m7matrix[7] << 3)) >> 3;
  int xCenter = ((int16_t)(ppu->m7matrix[4] << 3)) >> 3;
  int yCenter = ((int16_t)(ppu->m7matrix[5] << 3)) >> 3;
  int clippedH = hScroll - xCenter;
  int clippedV = vScroll - yCenter;
  clippedH = (clippedH & 0x2000) ? (clippedH | ~1023) : (clippedH & 1023);
  clippedV = (clippedV & 0x2000) ? (clippedV | ~1023) : (clippedV & 1023);
  bool mosaic_enabled = IS_MOSAIC_ENABLED(ppu, 0) && ppu->mosaicSize > 1;
  if (mosaic_enabled)
    y -= (y - ppu->mosaicStartLine) % ppu->mosaicSize;
  uint32 ry = ppu->m7yFlip ? 255 - y : y;
  uint32 m7startX = (ppu->m7matrix[0] * clippedH & ~63) + (ppu->m7matrix[1] * ry & ~63) +
    (ppu->m7matrix[1] * clippedV & ~63) + (xCenter << 8);
  uint32 m7startY = (ppu->m7matrix[2] * clippedH & ~63) + (ppu->m7matrix[3] * ry & ~63) +
    (ppu->m7matrix[3] * clippedV & ~63) + (yCenter << 8);
  for (size_t windex = 0; windex < win.nr; windex++) {
    if (win.bits & (1 << windex))
      continue;  // layer is disabled for this window part
    int x = win.edges[windex], x2 = win.edges[windex + 1], tile;
    PpuZbufType *dstz = ppu->bgBuffers[sub].data + x + kPpuExtraLeftRight;
    PpuZbufType *dstz_end = ppu->bgBuffers[sub].data + x2 + kPpuExtraLeftRight;
    uint32 rx = ppu->m7xFlip ? 255 - x : x;
    uint32 xpos = m7startX + ppu->m7matrix[0] * rx;
    uint32 ypos = m7startY + ppu->m7matrix[2] * rx;
    uint32 dx = ppu->m7xFlip ? -ppu->m7matrix[0] : ppu->m7matrix[0];
    uint32 dy = ppu->m7xFlip ? -ppu->m7matrix[2] : ppu->m7matrix[2];
    uint32 outside_value = ppu->m7largeField ? 0x3ffff : 0xffffffff;
    bool char_fill = ppu->m7charFill;
    if (!mosaic_enabled && dy == 0 && !ppu->m7largeField) {
      /* Fast path for an axis-aligned scaled line (no rotation): dy==0 means
       * ypos is constant for the whole line, and !m7largeField means the field
       * is never "outside" (outside_value is 0xffffffff), so the tile-map row
       * and in-tile row are fixed. This is the F-Zero / FF6-snowfield ground-
       * plane class. Fetch the tile index only when the tile column changes
       * (every 8+ screen pixels at this scale) and keep the char-row base, so
       * the per-pixel char fetch no longer waits on a just-issued map fetch --
       * the dependent load that dominates Mode 7 on the in-order M7. Bit-
       * identical to the general loop below for this case: ypos is fixed so
       * every derived index matches, and a cached tile equals a re-read (VRAM
       * does not change during the line). Compiled out of the line-cache /
       * reuse-probe builds, which must see every per-pixel VRAM access. */
      uint32 ymap = (ypos >> 11 & 0x7f) * 128;
      uint32 ychar = (ypos >> 8 & 7) * 8;
      uint32 cur_col = (uint32)-1, charbase = 0;
      do {
        uint32 col = xpos >> 11 & 0x7f;
        if (col != cur_col) {
          cur_col = col;
          charbase = ((PPU_PROBE_VRAM_PTR(ppu, &ppu->vram[ymap + col]) & 0xff) * 64) + ychar;
        }
        uint8 pixel = PPU_PROBE_VRAM_PTR(ppu, &ppu->vram[charbase + (xpos >> 8 & 7)]) >> 8;
        if (pixel)
          dstz[0] = pixel + z;
      } while (xpos += dx, ++dstz != dstz_end);
    } else
    if (mosaic_enabled) {
      int w = ppu->mosaicSize - (x % ppu->mosaicSize);
      do {
        w = IntMin(w, dstz_end - dstz);
        if ((uint32)(xpos | ypos) > outside_value) {
          if (!char_fill)
            continue;
          tile = 0;
        } else {
          uint32_t map_adr = (ypos >> 11 & 0x7f) * 128 + (xpos >> 11 & 0x7f);
          tile = PPU_PROBE_VRAM_PTR(ppu, &ppu->vram[map_adr]) & 0xff;
        }
        uint8 pixel = PPU_PROBE_VRAM_PTR(ppu, &ppu->vram[tile * 64 + (ypos >> 8 & 7) * 8 + (xpos >> 8 & 7)]) >> 8;
        if (pixel) {
          int i = 0;
          do dstz[i] = pixel + z; while (++i != w);
        }
      } while (xpos += dx * w, ypos += dy * w, dstz += w, w = ppu->mosaicSize, dstz_end - dstz != 0);
    } else {
      /* Rotated / large-field fallback with a tile-cell cache. Split into its
       * own noinline function (PpuDrawMode7Fallback) so the cache state does not
       * reshuffle register allocation across the other inlined Mode 7 loops. */
      PpuDrawMode7Fallback(ppu, dstz, dstz_end, xpos, ypos, dx, dy,
                           outside_value, char_fill, z);
    }
  }
}


/* SNES_PPU_SPLIT=1: keep the render's three big pieces as separate symbols so
 * the device's PC sampler can tell them apart. types.h defines NOINLINE only
 * for MSVC -- under gcc it expands to nothing, so PpuDrawWholeLine,
 * PpuDrawBackgrounds and PpuDrawSprites all fold into ppu_runLine, and the
 * profile can only report that 5.6 KB blob as one 14.7% line. Diagnostic builds
 * only: forcing the calls costs a little, and what it buys is attribution. */
#define PPU_SPLIT_NOINLINE

PPU_SPLIT_NOINLINE static void PpuDrawSprites(Ppu *ppu, uint y, uint sub, bool clear_backdrop) {
  int layer = 4;
  if (!IS_SCREEN_ENABLED(ppu, sub, layer))
    return;  // layer is completely hidden
  PPU_BUF_MARK(sub);
  PpuWindows win;
  IS_SCREEN_WINDOWED(ppu, sub, layer) ? PpuWindows_Calc(&win, ppu, layer) : PpuWindows_Clear(&win, ppu, layer);
  for (size_t windex = 0; windex < win.nr; windex++) {
    if (win.bits & (1 << windex))
      continue;  // layer is disabled for this window part
    int left = win.edges[windex];
    int width = win.edges[windex + 1] - left;
    PpuZbufType *src = ppu->objBuffer.data + left + kPpuExtraLeftRight;
    PpuZbufType *dst = ppu->bgBuffers[sub].data + left + kPpuExtraLeftRight;
    if (clear_backdrop) {
      memcpy(dst, src, width * sizeof(uint16));
    } else {
      do {
        if (src[0] > dst[0])
          dst[0] = src[0];
      } while (src++, dst++, --width);
    }
  }
}

/* SNES_PERF: time one layer or sprite pass into its PPU part */
#define PPU_PT(part, call) do { SNES_PERF_PPU_BEGIN(t_pt); call; SNES_PERF_PPU_END(part, t_pt); } while (0)

PPU_SPLIT_NOINLINE static void PpuDrawBackgrounds(Ppu *ppu, int y, bool sub) {
  // Top 4 bits contain the prio level, and bottom 4 bits the layer type.
  // SPRITE_PRIO_TO_PRIO can be used to convert from obj prio to this prio.
  //  15: BG3 tiles with priority 1 if bit 3 of $2105 is set
  //  14: Sprites with priority 3 (4 * sprite_prio + 2)
  //  12: BG1 tiles with priority 1
  //  11: BG2 tiles with priority 1
  //  10: Sprites with priority 2 (4 * sprite_prio + 2)
  //  8: BG1 tiles with priority 0
  //  7: BG2 tiles with priority 0
  //  6: Sprites with priority 1 (4 * sprite_prio + 2)
  //  3: BG3 tiles with priority 1 if bit 3 of $2105 is clear
  //  2: Sprites with priority 0 (4 * sprite_prio + 2)
  //  1: BG3 tiles with priority 0
  //  0: backdrop

  if (ppu->mode == 1) {
    if (ppu->lineHasSprites)
      PPU_PT(SNES_PERF_PPU_SPR, PpuDrawSprites(ppu, y, sub, true));

    /* Mosaic ($2106) is handled inside the 4bpp/2bpp drawers. */
    PPU_PT(SNES_PERF_PPU_BG4, PpuDrawBackground_4bpp(ppu, y, sub, 0, 0xc000, 0x8000));
    PPU_PT(SNES_PERF_PPU_BG4, PpuDrawBackground_4bpp(ppu, y, sub, 1, 0xb100, 0x7100));
    /* $2105 bit 3 raises BG3 to rank 15. Without it, BG3 prio-1 is rank 3
     * (under BG1/BG2). Hardcoding the Zelda-3 constants put Pilotwings' HUD
     * under BG3's 2bpp tiles. */
    PPU_PT(SNES_PERF_PPU_BG2, PpuDrawBackground_2bpp(ppu, y, sub, 2,
                           ppu->bg3priority ? 0xf200 : 0x3200,
                           0x1200,
                           ppu->bg3priority ? 0x2000 : 0));
  } else if (ppu->mode == 0) {
    /* Mode 0: four 2bpp layers, each with its own 32-colour CGRAM window
     * (BG2 +32, BG3 +64, BG4 +96 -- folded into the z parameters, whose low
     * byte is the CGRAM index). Priority ranks interleave with the sprite
     * ranks (4*prio+2 = 2/6/10/14) in the hardware order
     * S3 BG1p1 BG2p1 S2 BG1p0 BG2p0 S1 BG3p1 BG4p1 S0 BG3p0 BG4p0.
     * Sprites are never below any layer's fast path here, so top_mask = 0.
     * (Mario Kart's whole menu flow -- driver select included -- is mode 0;
     * this used to fall through to the mode-7 renderer and drew garbage.) */
    if (ppu->lineHasSprites)
      PPU_PT(SNES_PERF_PPU_SPR, PpuDrawSprites(ppu, y, sub, true));
    /* z is [prio:4][layer:4][cgram:8]. Backdrop is 0x0500 (layer 5), so a
     * prio-0 layer-3 word (0x03xx) loses the z test and BG4 vanishes — the
     * Burn-in Test Cartridge Mode 0 screen is exactly that: TM=BG4, prio 0.
     * Keep layer nibbles 2/3 and sit BG4p0 above 0x0500, BG3p0 above BG4p0,
     * both still below sprite prio 0 (0x24xx). */
    PPU_PT(SNES_PERF_PPU_BG2, PpuDrawBackground_2bpp(ppu, y, sub, 0, 0xd000,      0x9000,      0));
    PPU_PT(SNES_PERF_PPU_BG2, PpuDrawBackground_2bpp(ppu, y, sub, 1, 0xc100 + 32, 0x8100 + 32, 0));
    PPU_PT(SNES_PERF_PPU_BG2, PpuDrawBackground_2bpp(ppu, y, sub, 2, 0x5200 + 64, 0x2200 + 64, 0));
    PPU_PT(SNES_PERF_PPU_BG2, PpuDrawBackground_2bpp(ppu, y, sub, 3, 0x4300 + 96, 0x1300 + 96, 0));
  } else if (ppu->mode == 2) {
    /* Mode 2: BG1+BG2 4bpp. Streaming walk when OPT is unused; per-column
     * ppu_handleOPT otherwise. Hardware order S3 BG1p1 S2 BG2p1 S1 BG1p0 S0 BG2p0. */
    if (ppu->lineHasSprites)
      PPU_PT(SNES_PERF_PPU_SPR, PpuDrawSprites(ppu, y, sub, true));
    if (PpuMode2HasOpt(ppu)) {
      PPU_PT(SNES_PERF_PPU_BGX, PpuDrawBackground_opt(ppu, y, sub, 0, 0xc000, 0x4000, 4));
      PPU_PT(SNES_PERF_PPU_BGX, PpuDrawBackground_opt(ppu, y, sub, 1, 0x9100, 0x1100, 4));
    } else {
      PPU_PT(SNES_PERF_PPU_BG4, PpuDrawBackground_4bpp(ppu, y, sub, 0, 0xc000, 0x4000));
      PPU_PT(SNES_PERF_PPU_BG4, PpuDrawBackground_4bpp(ppu, y, sub, 1, 0x9100, 0x1100));
    }
  } else if (ppu->mode == 4) {
    /* Mode 4: BG1 8bpp + BG2 2bpp. Hardware order
     * S3 BG1p1 S2 BG2p1 S1 BG1p0 S0 BG2p0. Sprite ranks are 14/10/6/2 in
     * the high byte; the z constants sit in the gaps. */
    if (ppu->lineHasSprites)
      PPU_PT(SNES_PERF_PPU_SPR, PpuDrawSprites(ppu, y, sub, true));
    if (PpuMode4HasOpt(ppu)) {
      PPU_PT(SNES_PERF_PPU_BGX, PpuDrawBackground_opt(ppu, y, sub, 0, 0xc000, 0x4000, 8));
      PPU_PT(SNES_PERF_PPU_BGX, PpuDrawBackground_opt(ppu, y, sub, 1, 0x9100, 0x1100, 2));
    } else {
      PPU_PT(SNES_PERF_PPU_BGX, PpuDrawBackground_8bpp(ppu, y, sub, 0, 0xc000, 0x4000));
      PPU_PT(SNES_PERF_PPU_BG2, PpuDrawBackground_2bpp(ppu, y, sub, 1, 0x9100, 0x1100, 0));
    }
  } else if (ppu->mode == 3) {
    /* Mode 3: BG1 8bpp + BG2 4bpp. Same priority ranks as Mode 2/4
     * (S3 BG1p1 S2 BG2p1 S1 BG1p0 S0 BG2p0). No OPT. */
    if (ppu->lineHasSprites)
      PPU_PT(SNES_PERF_PPU_SPR, PpuDrawSprites(ppu, y, sub, true));
    PPU_PT(SNES_PERF_PPU_BGX, PpuDrawBackground_8bpp(ppu, y, sub, 0, 0xc000, 0x4000));
    PPU_PT(SNES_PERF_PPU_BG4, PpuDrawBackground_4bpp(ppu, y, sub, 1, 0x9100, 0x1100));
  } else if (ppu->mode == 5) {
    /* Mode 5: BG1 4bpp + BG2 2bpp, 512-wide tiles shown at 256.
     * Same priority ranks as Mode 2/3/4. */
    if (ppu->lineHasSprites)
      PPU_PT(SNES_PERF_PPU_SPR, PpuDrawSprites(ppu, y, sub, true));
    PPU_PT(SNES_PERF_PPU_BGX, PpuDrawBackground_hires(ppu, y, sub, 0, 0xc000, 0x4000, 4));
    PPU_PT(SNES_PERF_PPU_BGX, PpuDrawBackground_hires(ppu, y, sub, 1, 0x9100, 0x1100, 2));
  } else if (ppu->mode == 6) {
    /* Mode 6: BG1 4bpp hires + OPT. Hardware has no BG2.
     * PpuDrawBackground_hires already calls ppu_handleOPT. */
    if (ppu->lineHasSprites)
      PPU_PT(SNES_PERF_PPU_SPR, PpuDrawSprites(ppu, y, sub, true));
    PPU_PT(SNES_PERF_PPU_BGX, PpuDrawBackground_hires(ppu, y, sub, 0, 0xc000, 0x4000, 4));
  } else {
    /* Mode 7 only. */
    PPU_PT(SNES_PERF_PPU_BGX, PpuDrawBackground_mode7(ppu, y, sub, 0x5000));
    if (ppu->lineHasSprites)
      PPU_PT(SNES_PERF_PPU_SPR, PpuDrawSprites(ppu, y, sub, false));
  }
}

static inline uint16_t PpuPalette565(const Ppu *ppu, uint32 color) {
  return (uint16_t)(
      (ppu->brightnessMult[color & 0x1f] >> 3) << 11 |
      (ppu->brightnessMult[(color >> 5) & 0x1f] >> 2) << 5 |
      (ppu->brightnessMult[(color >> 10) & 0x1f] >> 3));
}

static void PpuRebuildPalette(Ppu *ppu) {
  for (int i = 0; i < 256; i++)
    ppu->palette565[i] = PpuPalette565(ppu, ppu->cgram[i]);
  ppu->paletteDirty = false;
}

static uint32_t PpuMathFixedKey(Ppu *ppu) {
  uint32_t key = ppu->fixedColorR | ppu->fixedColorG << 5 | ppu->fixedColorB << 10;
  key |= (uint32_t)ppu->subtractColor << 15;
  key |= (uint32_t)ppu->halfColor << 16;
  key |= (uint32_t)ppu->addSubscreen << 17;
  key |= (uint32_t)ppu->mathEnabledMask << 18;   /* == OR mathEnabled[l]<<(18+l) */
  return key;
}

static inline uint16_t PpuMathFixed565(const Ppu *ppu, uint32_t color, uint32_t mask,
                                       uint32_t r2, uint32_t g2, uint32_t b2,
                                       const uint8_t *color_map) {
  uint32_t r = color & mask, g = color >> 5 & mask, b = color >> 10 & mask;
  if (ppu->subtractColor) {
    r = r >= r2 ? r - r2 : 0;
    g = g >= g2 ? g - g2 : 0;
    b = b >= b2 ? b - b2 : 0;
  } else {
    r += r2, g += g2, b += b2;
  }
  return (uint16_t)((color_map[b] >> 3) | (color_map[g] >> 2) << 5 | (color_map[r] >> 3) << 11);
}

static void PpuRebuildMathFixed(Ppu *ppu, uint32_t key) {
  uint32_t fixed = ppu->fixedColorR | ppu->fixedColorG << 5 | ppu->fixedColorB << 10;
  uint32_t r2 = fixed & 0x1f, g2 = fixed >> 5 & 0x1f, b2 = fixed >> 10 & 0x1f;
  /* With addSubscreen enabled, a transparent subscreen pixel falls back to the
   * fixed color but is deliberately NOT halved (SNES rule, matching the old
   * loop). Otherwise fixed-color half math uses brightnessMultHalf. */
  uint8_t *math_map = ppu->halfColor && !ppu->addSubscreen ?
      ppu->brightnessMultHalf : ppu->brightnessMult;
  /* 3,072 entries, but only FOUR of the twelve rows are ever distinct: `layer`
   * enters the body solely through `do_math = mathEnabled[layer]`, and
   * everything else is a function of (clip, index). Two of those four rows are
   * free besides:
   *
   *   [clip=1][do_math=0] is bit-for-bit palette565[] -- same cgram, same
   *                       brightnessMult, same packing as PpuRebuildPalette
   *   [clip=0][do_math=0] is all zeros: mask 0 sends every component to
   *                       brightnessMult[0], which is 0
   *
   * So compute 512 entries and copy the rest. This matters because the rebuild
   * is not rare: PpuMathFixedKey includes fixedColorR/G/B, so every $2132
   * COLDATA write triggers it, and COLDATA is a routine HDMA target (gradient
   * skies, fades, Zelda 3's rain). Worst case that is once per scanline.
   *
   * A removal, not a test that skips work -- the shape that keeps losing on
   * this chip. Bit-identical by construction. */
  for (int clip = 0; clip < 2; clip++) {
    uint32_t mask = clip ? 0x1f : 0;
    int math_row = -1;
    for (int layer = 0; layer < 8; layer++) {
      uint16_t *row = ppu->mathFixed565[clip][layer];
      /* Layers 6 and 7 never have colour math -- mathEnabled has six entries
       * and the compositing loops rely on those rows holding the plain result. */
      if (layer >= 6 || !ppu->mathEnabled[layer]) {
        if (clip)
          memcpy(row, ppu->palette565, sizeof(ppu->palette565));
        else
          memset(row, 0, 256 * sizeof(uint16_t));
        continue;
      }
      if (math_row >= 0) {
        memcpy(row, ppu->mathFixed565[clip][math_row], 256 * sizeof(uint16_t));
        continue;
      }
      math_row = layer;
      for (int index = 0; index < 256; index++)
        row[index] = PpuMathFixed565(ppu, ppu->cgram[index], mask, r2, g2, b2, math_map);
    }
  }
  ppu->mathFixedKey = key;
}

/* Bring the tables up to date for the CGRAM entries written since the last
 * line. Each entry is computed by the same function the full rebuild uses, so
 * the result is the full rebuild's, entry for entry. `math_too` is false when
 * the colour-math key also changed: the full math rebuild that follows reads
 * palette565 and recomputes every row anyway. */
static void PpuUpdateCgramEntries(Ppu *ppu, bool math_too) {
  uint32_t fixed = ppu->fixedColorR | ppu->fixedColorG << 5 | ppu->fixedColorB << 10;
  uint32_t r2 = fixed & 0x1f, g2 = fixed >> 5 & 0x1f, b2 = fixed >> 10 & 0x1f;
  uint8_t *math_map = ppu->halfColor && !ppu->addSubscreen ?
      ppu->brightnessMultHalf : ppu->brightnessMult;
  for (int w = 0; w < 8; w++) {
    uint32_t bits = g_cgram_dirty[w];
    g_cgram_dirty[w] = 0;
    while (bits) {
      int i = w * 32 + __builtin_ctz(bits);
      bits &= bits - 1;
      uint32 color = ppu->cgram[i];
      uint16_t c565 = PpuPalette565(ppu, color);
      ppu->palette565[i] = c565;
      g_cgram_spread[i] = PPU_SPREAD(color);
      g_sub_spread[i] = PPU_SPREAD(color) | (i == 0 ? kBlendBypass : 0);
      if (math_too) {
        /* clip=0 rows do not depend on cgram (mask 0); clip=1 rows are either
         * the palette (no math on that layer) or the math value */
        uint16_t m = PpuMathFixed565(ppu, color, 0x1f, r2, g2, b2, math_map);
        for (int layer = 0; layer < 8; layer++)
          ppu->mathFixed565[1][layer][i] =
              (layer >= 6 || !ppu->mathEnabled[layer]) ? c565 : m;
      }
    }
  }
  g_cgram_dirty_any = false;
}


/* Does any main-screen pixel on this line sit on a colour-math-enabled layer?
 * If not, the blend never reads the sub-screen, so it need not be built. Scans
 * the just-rendered main z-buffer (layer = bits 8-11) against the math mask and
 * early-exits on the first hit -- so a full-screen-math line pays ~one iteration
 * and always builds, while a line whose only sprites are non-math palettes
 * (layer 6, exempt) scans out and skips. NOINLINE so the scan's registers do not
 * perturb the big inlined PpuDrawWholeLine/ppu_runLine. */
static NOINLINE bool PpuLineReadsSubscreen(const PpuZbufType *mrow, uint32 math_enabled) {
  for (uint x = 0; x < kPpuXPixels; x++)
    if ((math_enabled >> ((mrow[x] >> 8) & 0xf)) & 1u)
      return true;
  return false;
}

PPU_SPLIT_NOINLINE static NOINLINE void PpuDrawWholeLine(Ppu *ppu, uint y) {
  SNES_PERF_PPU_BEGIN(perf_p);
  SNES_PERF_COUNT(snes_perf_ppu_drawn);
  SNES_PERF_COUNT(snes_perf_ppu_mode[ppu->mode & 7]);
  if (ppu->lineHasSprites) SNES_PERF_COUNT(snes_perf_ppu_spr_lines);
  bool palette_was_dirty = ppu->paletteDirty;   /* brightness or a load: everything */
  uint32_t math_fixed_key = PpuMathFixedKey(ppu);
  if (palette_was_dirty) {
    PpuRebuildPalette(ppu);
    PpuRebuildBlendSpread(ppu);
    for (int w = 0; w < 8; w++) g_cgram_dirty[w] = 0;
    g_cgram_dirty_any = false;
  } else if (g_cgram_dirty_any) {
    /* only the entries written since the last line */
    PpuUpdateCgramEntries(ppu, math_fixed_key == ppu->mathFixedKey && !SNES_ABLATE_MATHFIXED);
    SNES_PERF_COUNT(snes_perf_ppu_cgram_lines);
  }
  if (palette_was_dirty || math_fixed_key != ppu->mathFixedKey) {
    PpuRebuildMathFixed(ppu, math_fixed_key);
    SNES_PERF_COUNT(snes_perf_ppu_math_rebuilds);
  }
  { uint32_t bk = (uint32_t)ppu->brightness << 1 | (ppu->halfColor ? 1u : 0u);
    if (palette_was_dirty || bk != g_blend_key) { PpuRebuildBlendLut(ppu); g_blend_key = bk; } }
  SNES_PERF_PPU_END(SNES_PERF_PPU_PRE, perf_p);
  if (ppu->forcedBlank) {
    uint8 *dst = &ppu->renderBuffer[(y - 1) * ppu->renderPitch];
    size_t n = sizeof(uint16_t) * (256 + ppu->extraLeftRight * 2);
    memset(dst, 0, n);
    if (g_ppu_line_cb)
      g_ppu_line_cb(y, (const uint16_t *)dst);
    return;
  }


  // Default background is backdrop
  ClearBackdrop(&ppu->bgBuffers[0]);
  PPU_BUF_CLEAN(0);

  // Render main screen
  SNES_PERF_PPU_BEGIN(perf_m);
  PpuDrawBackgrounds(ppu, y, false);
  SNES_PERF_PPU_END(SNES_PERF_PPU_MAIN, perf_m);

  // The 6:th bit is automatically zero, math is never applied to the first half of the sprites.
  uint32 math_enabled = ppu->mathEnabledMask;      /* maintained; == the fold */

  // Render also the subscreen?
  bool rendered_subscreen = false;
  if (ppu->preventMathMode != 3 && ppu->addSubscreen && math_enabled) {
    ClearBackdrop(&ppu->bgBuffers[1]);
    PPU_BUF_CLEAN(1);
    /* The sub-screen is read by the blend only where a main pixel is on a
     * colour-math-enabled layer. If no such pixel exists this line, nothing
     * reads the sub-screen, so skip building it -- ClearBackdrop above left
     * bgBuffers[1] a valid empty buffer, so the composite is byte-identical.
     * Generic over any mask: PpuLineReadsSubscreen early-exits on the first
     * math pixel, so a full-screen-math line always builds (unchanged) and
     * only sparse-math lines skip (e.g. Batman, whose visible sprites are
     * non-math palettes, layer 6). Supersedes the earlier !lineHasSprites
     * gate: that only caught sprite-free lines, this also catches lines whose
     * sprites never reach a math-enabled main pixel. */
    if (ppu->screenEnabled[1] != 0 &&
        PpuLineReadsSubscreen(ppu->bgBuffers[0].data, math_enabled)) {
      SNES_PERF_PPU_BEGIN(perf_s);
      PpuDrawBackgrounds(ppu, y, true);
      SNES_PERF_PPU_END(SNES_PERF_PPU_SUB, perf_s);
      SNES_PERF_COUNT(snes_perf_ppu_sub_lines);
      rendered_subscreen = true;
    }
  }

  // Color window affects the drawing mode in each region
  SNES_PERF_PPU_BEGIN(perf_c);
  if (ppu->preventMathMode != 3 && math_enabled) SNES_PERF_COUNT(snes_perf_ppu_math_lines);
  PpuWindows cwin;
  PpuWindows_Calc(&cwin, ppu, 5);
  static const uint8 kCwBitsMod[8] = {
    0x00, 0xff, 0xff, 0x00,
    0xff, 0x00, 0xff, 0x00,
  };
  uint32 cw_clip_math = ((cwin.bits & kCwBitsMod[ppu->clipMode]) ^ kCwBitsMod[ppu->clipMode + 4]) |
    ((cwin.bits & kCwBitsMod[ppu->preventMathMode]) ^ kCwBitsMod[ppu->preventMathMode + 4]) << 8;

  uint16_t *dst = (uint16_t*)&ppu->renderBuffer[(y - 1) * ppu->renderPitch], *dst_org = dst;

  dst += (ppu->extraLeftRight - ppu->extraLeftCur);
  SNES_PERF_PPU_END(SNES_PERF_PPU_CWIN, perf_c);

  uint32 windex = 0;
  do {
    uint32 left = cwin.edges[windex] + kPpuExtraLeftRight, right = cwin.edges[windex + 1] + kPpuExtraLeftRight;
    // If clip is set, then zero out the rgb values from the main screen.
    uint32 clip_color_mask = (cw_clip_math & 1) ? 0x1f : 0;
    uint32 math_enabled_cur = (cw_clip_math & 0x100) ? math_enabled : 0;
    uint32 fixed_color = ppu->fixedColorR | ppu->fixedColorG << 5 | ppu->fixedColorB << 10;
    if (math_enabled_cur == 0 || fixed_color == 0 && !ppu->halfColor && !rendered_subscreen) {
      // Math is disabled (or has no effect), so can avoid the per-pixel maths check
      uint32 i = left;
      if (clip_color_mask == 0x1f) {
        const uint16_t *pal = ppu->palette565;
        const PpuZbufType *src = ppu->bgBuffers[0].data;
        /* Two pixels per iteration: one 32-bit load of two z-entries, one 32-bit
         * store of two RGB565 pixels (little-endian pairing, like the 64-bit fill
         * in ClearBackdrop). src and dst advance in lockstep, so when they are
         * co-aligned one odd head pixel word-aligns both; when they are not
         * (odd render pitch), the plain tail loop does the whole span. */
        if ((((uintptr_t)dst ^ (uintptr_t)&src[i]) & 3) == 0) {
          if ((uintptr_t)dst & 3)
            dst[0] = pal[src[i] & 0xff], dst++, i++;
          for (; i + 1 < right; i += 2, dst += 2) {
            uint32 zz = *(const uint32 *)&src[i];
            *(uint32 *)dst = pal[zz & 0xff] | (uint32)pal[(zz >> 16) & 0xff] << 16;
          }
        }
        for (; i < right; i++, dst++)
          dst[0] = pal[src[i] & 0xff];
      } else {
        /* clip: every component masks to index 0, and brightnessMult[0] is 0 */
        do {
          dst[0] = 0;
        } while (dst++, ++i < right);
      }
    } else {
      /* No subscreen means the result is solely a function of the main z/color
       * word and clip state.  Its low 12 bits are already laid out exactly as
       * mathFixed565[layer][index]. One lookup replaces math-enable branches
       * and the per-pixel fixed/subscreen test. Layer 6 (OBJ palettes exempt
       * from color math) falls back to the already-built plain palette.
       * A line whose sub-screen was not built is the same case: ClearBackdrop
       * left it all backdrop (index 0), so every pixel bypasses the blend and
       * every path below would read this same entry. Star Fox's and
       * Starwing's colour-math lines are all of this kind, FF3's 57%. */
      if (!ppu->addSubscreen || !rendered_subscreen) {
        const uint16_t *direct = &ppu->mathFixed565[clip_color_mask != 0][0][0];
        /* GCC: the empty asm makes direct one register before the loop. With
         * the !rendered_subscreen arm, GCC 15 shared its address with the
         * blend paths' math_fixed and rebuilt it in the loop from ppu and the
         * row offset: 8 instructions a pixel instead of 7, in a loop every
         * fixed-colour line runs. Drop it if the loop is 7 without it. */
        __asm__("" : "+r"(direct));
        const PpuZbufType *src = ppu->bgBuffers[0].data;
        uint32 i = left;
        /* One masked load. Rows 6/7 exist precisely so the old `layer < 6`
         * test and its alternate arm can go: they hold the same plain-palette
         * (clip) or zero (clipped) values that arm produced. */
        do {
          dst[0] = direct[src[i] & 0x7ff];
        } while (dst++, ++i < right);
        continue;
      }
      uint8 *half_color_map = ppu->halfColor ? ppu->brightnessMultHalf : ppu->brightnessMult;
      /* The z word already stores [layer:4][CGRAM index:8] in its low 12 bits,
       * exactly matching the last two dimensions of mathFixed565. */
      const uint16_t *math_fixed = &ppu->mathFixed565[clip_color_mask != 0][0][0];
      // Store this in locals
      math_enabled_cur |= ppu->addSubscreen << 8 | ppu->subtractColor << 9;
      // Need to check for each pixel whether to use math or not based on the main screen layer.
      uint32 i = left;
      /* The shape this scene actually is: add-subscreen, no subtract, no clip.
       * Everything variable inside the blend collapses to two table reads, one
       * add and three positioned lookups. The bypass test stays -- it is 2.6% of
       * pixels here but it is not free to be wrong about. */
      if ((math_enabled_cur & 0x300) == 0x100 && clip_color_mask == 0x1f) {
        const PpuZbufType *mrow = ppu->bgBuffers[0].data;
        const PpuZbufType *srow = ppu->bgBuffers[1].data;
        /* When every layer has maths enabled -- which is what a full-screen
         * translucency looks like -- the per-pixel layer test is a shift, an AND
         * and a branch that can never fail. Hoist it: the buffers only ever hold
         * layers 0-5 plus the backdrop's own 0x05, and 0x05's bit is inside the
         * mask too, so the whole test is redundant and only the subscreen
         * emptiness check remains. */
        if ((math_enabled_cur & 0x3f) == 0x3f) {
          /* Pairing the loads and the store was tried here and LOSES: 57.03
           * against 57.60 on the device, the same -0.6 the older SNES_PPU_PAIR
           * experiment cost, and the rig said so too (+4,706 instructions a
           * frame). It does not remove work, it reshapes it, and this loop does
           * not reward that. Everything that has won today removed work that
           * was provably unnecessary. */
          /* Folding both bypass tests into a sentinel bit carried by the
           * sub table was tried and measured 57.53 against 57.60: it does not
           * delete either test, it adds an OR. The sentinel stays in the table
           * because it costs nothing there; the loop asks plainly.
           * The blue field needs no mask -- it is the top field, and 62 at
           * bit 22 cannot reach bit 28. */
          PPU_PT(SNES_PERF_PPU_SPAN, dst = PpuBlendSpanAll(dst, mrow, srow, i, right, math_fixed));
          continue;
        }
        /* Field order follows the SNES word: bits 0-4 red, 5-9 green,
         * 10-14 blue -- so the spread keeps red at 0, green at 11, blue at
         * 22, and the three tables are read in that same order. */
        PPU_PT(SNES_PERF_PPU_SPAN, dst = PpuBlendSpanPart(dst, mrow, srow, i, right, math_fixed, math_enabled_cur));
        continue;
      }
/* SNES_PPU_PAIR: OFF, by device measurement, and the reason is worth keeping.
 *
 * The no-math branch above pairs its pixels and wins; doing the same here for
 * the pixels that bypass the blend LOSES: Zelda 3's rain, the deterministic
 * 900-frame window from a savestate, three runs each -- 50.39 fps without,
 * 47.99 with. -4.8%%. No pixel changes either way (framebuffer, state and audio
 * hashes identical on the rig), so this is purely what the extra per-pixel
 * tests cost when the pair does NOT qualify, which in a translucent scene is
 * most of them.
 *
 * The host rig had already said so -- +1.1%% instructions on ALttP's first 400
 * frames -- and I discounted it because that scene has little colour math. The
 * rig was measuring the right thing: this loop is sensitive to added branches,
 * not to store width. Any future attempt here should REMOVE work rather than
 * add a test that has to be paid before it can pay off. */
#define SNES_PPU_PAIR 0
      while (i < right) {
        PpuZbufType main_z = ppu->bgBuffers[0].data[i];
        uint8 main_layer = (main_z >> 8) & 0xf;
        /* Fixed-color, transparent-subscreen AND math-disabled-layer pixels are
         * all a pure function of clip state, main layer and CGRAM index. When
         * this layer's mathEnabled bit is off, PpuRebuildMathFixed() built its
         * table entry with do_math=false — the exact same brightnessMult-only
         * formula the manual path below falls through to when the per-pixel
         * `math_enabled_cur & (1 << main_layer)` test fails. So a bypassing
         * pixel needs neither the real subscreen value nor the manual
         * extract/blend/repack below; it needs the same one lookup the
         * fixed-color case already uses. One lookup replaces component
         * extraction, layer test, add/subtract, clamp and RGB565 packing. */
        /* No `main_layer < 6` here either: math_enabled_cur only ever has bits
         * 0-5, so a layer-6 pixel fails the enable test and takes this bypass,
         * and row 6 now holds the value it needs. */
        if (!(math_enabled_cur & (1 << main_layer)) ||
            !ppu->addSubscreen || (ppu->bgBuffers[1].data[i] & 0xff) == 0) {
          dst[0] = math_fixed[main_z & 0x7ff];
          dst++, i++;
          continue;
        }
        uint32 color = ppu->cgram[main_z & 0xff], color2;
        uint32 r = color & clip_color_mask;
        uint32 g = (color >> 5) & clip_color_mask;
        uint32 b = (color >> 10) & clip_color_mask;
        uint8 *color_map = ppu->brightnessMult;
        if (math_enabled_cur & (1 << main_layer)) {
          if (math_enabled_cur & 0x100) {  // addSubscreen ?
            if ((ppu->bgBuffers[1].data[i] & 0xff) != 0)
              color2 = ppu->cgram[ppu->bgBuffers[1].data[i] & 0xff], color_map = half_color_map;
            else  // Don't halve if ppu->addSubscreen && backdrop
              color2 = fixed_color;
          } else {
            color2 = fixed_color, color_map = half_color_map;
          }
          uint32 r2 = (color2 & 0x1f), g2 = ((color2 >> 5) & 0x1f), b2 = ((color2 >> 10) & 0x1f);
          if (math_enabled_cur & 0x200) {  // subtractColor?
            r = (r >= r2) ? r - r2 : 0;
            g = (g >= g2) ? g - g2 : 0;
            b = (b >= b2) ? b - b2 : 0;
          } else {
            r += r2;
            g += g2;
            b += b2;
          }
        }
        dst[0] = (color_map[b] >> 3) | (color_map[g] >> 2) << 5 | (color_map[r] >> 3) << 11;
        dst++, i++;
      }
    }
  } while (cw_clip_math >>= 1, ++windex < cwin.nr);
  SNES_PERF_PPU_END(SNES_PERF_PPU_COMP, perf_c);

  if (g_ppu_line_cb) {
    SNES_PERF_PPU_BEGIN(perf_b);
    g_ppu_line_cb(y, dst_org);
    SNES_PERF_PPU_END(SNES_PERF_PPU_BLIT, perf_b);
  }
}


static void ppu_handlePixel(Ppu* ppu, int x, int y) {
  int r = 0, r2 = 0;
  int g = 0, g2 = 0;
  int b = 0, b2 = 0;
  if(!ppu->forcedBlank) {
    int mainLayer = ppu_getPixel(ppu, x, y, false, &r, &g, &b);
    bool colorWindowState = ppu_getWindowState(ppu, 5, x);
    if(
      ppu->clipMode == 3 ||
      (ppu->clipMode == 2 && colorWindowState) ||
      (ppu->clipMode == 1 && !colorWindowState)
    ) {
      r = 0;
      g = 0;
      b = 0;
    }
    int secondLayer = 5; // backdrop
    bool mathEnabled = mainLayer < 6 && ppu->mathEnabled[mainLayer] && !(
      ppu->preventMathMode == 3 ||
      (ppu->preventMathMode == 2 && colorWindowState) ||
      (ppu->preventMathMode == 1 && !colorWindowState)
    );
    if((mathEnabled && ppu->addSubscreen) || ppu->pseudoHires || ppu->mode == 5 || ppu->mode == 6) {
      secondLayer = ppu_getPixel(ppu, x, y, true, &r2, &g2, &b2);
    }
    // TODO: subscreen pixels can be clipped to black as well
    // TODO: math for subscreen pixels (add/sub sub to main)
    if(mathEnabled) {
      if(ppu->subtractColor) {
        r -= (ppu->addSubscreen && secondLayer != 5) ? r2 : ppu->fixedColorR;
        g -= (ppu->addSubscreen && secondLayer != 5) ? g2 : ppu->fixedColorG;
        b -= (ppu->addSubscreen && secondLayer != 5) ? b2 : ppu->fixedColorB;
      } else {
        r += (ppu->addSubscreen && secondLayer != 5) ? r2 : ppu->fixedColorR;
        g += (ppu->addSubscreen && secondLayer != 5) ? g2 : ppu->fixedColorG;
        b += (ppu->addSubscreen && secondLayer != 5) ? b2 : ppu->fixedColorB;
      }
      if(ppu->halfColor && (secondLayer != 5 || !ppu->addSubscreen)) {
        r >>= 1;
        g >>= 1;
        b >>= 1;
      }
      if(r > 31) r = 31;
      if(g > 31) g = 31;
      if(b > 31) b = 31;
      if(r < 0) r = 0;
      if(g < 0) g = 0;
      if(b < 0) b = 0;
    }
    if(!(ppu->pseudoHires || ppu->mode == 5 || ppu->mode == 6)) {
      r2 = r; g2 = g; b2 = b;
    }
  }
  int row = y - 1;
  uint8 *pixelBuffer = (uint8*) &ppu->renderBuffer[row * ppu->renderPitch + (x + ppu->extraLeftRight) * 2];
  uint32 r8 = ((r << 3) | (r >> 2)) * ppu->brightness / 15;
  uint32 g8 = ((g << 3) | (g >> 2)) * ppu->brightness / 15;
  uint32 b8 = ((b << 3) | (b >> 2)) * ppu->brightness / 15;
  uint16_t px = (uint16_t)(((r8 >> 3) << 11) | ((g8 >> 2) << 5) | (b8 >> 3));
  pixelBuffer[0] = (uint8)px;
  pixelBuffer[1] = (uint8)(px >> 8);
}

static int ppu_getPixel(Ppu* ppu, int x, int y, bool sub, int* r, int* g, int* b) {
  // figure out which color is on this location on main- or subscreen, sets it in r, g, b
  // returns which layer it is: 0-3 for bg layer, 4 or 6 for sprites (depending on palette), 5 for backdrop
  int actMode = ppu->mode == 1 && ppu->bg3priority ? 8 : ppu->mode;
  actMode = ppu->mode == 7 && ppu->m7extBg ? 9 : actMode;
  int layer = 5;
  int pixel = 0;
  for(int i = 0; i < layerCountPerMode[actMode]; i++) {
    int curLayer = layersPerMode[actMode][i];
    int curPriority = prioritysPerMode[actMode][i];
    bool layerActive = false;
    if(!sub) {
      layerActive = ppu->layer[curLayer].mainScreenEnabled && (
        !ppu->layer[curLayer].mainScreenWindowed || !ppu_getWindowState(ppu, curLayer, x)
      );
    } else {
      layerActive = ppu->layer[curLayer].subScreenEnabled && (
        !ppu->layer[curLayer].subScreenWindowed || !ppu_getWindowState(ppu, curLayer, x)
      );
    }
    if(layerActive) {
      if(curLayer < 4) {
        // bg layer
        int lx = x;
        int ly = y;
        if(ppu->bgLayer[curLayer].mosaicEnabled && ppu->mosaicSize > 1) {
          lx -= lx % ppu->mosaicSize;
          ly -= (ly - ppu->mosaicStartLine) % ppu->mosaicSize;
        }
        if(ppu->mode == 7) {
          pixel = ppu_getPixelForMode7(ppu, lx, curLayer, curPriority);
        } else {
          lx += ppu->bgLayer[curLayer].hScroll;
          if(ppu->mode == 5 || ppu->mode == 6) {
            lx *= 2;
            lx += (sub || ppu->bgLayer[curLayer].mosaicEnabled) ? 0 : 1;
            if(ppu->interlace) {
              ly *= 2;
              ly += (ppu->evenFrame || ppu->bgLayer[curLayer].mosaicEnabled) ? 0 : 1;
            }
          }
          ly += ppu->bgLayer[curLayer].vScroll;
          if(ppu->mode == 2 || ppu->mode == 4 || ppu->mode == 6) {
            ppu_handleOPT(ppu, curLayer, &lx, &ly);
          }
          pixel = ppu_getPixelForBgLayer(
            ppu, lx & 0x3ff, ly & 0x3ff,
            curLayer, curPriority
          );
        }
      } else {
        // get a pixel from the sprite buffer
        pixel = 0;
        if ((ppu->objBuffer.data[x + kPpuExtraLeftRight] >> 12) == SPRITE_PRIO_TO_PRIO_HI(curPriority))
          pixel = ppu->objBuffer.data[x + kPpuExtraLeftRight] & 0xff;
      }
    }
    if(pixel > 0) {
      layer = curLayer;
      break;
    }
  }
  if(ppu->directColor && layer < 4 && bitDepthsPerMode[actMode][layer] == 8) {
    *r = ((pixel & 0x7) << 2) | ((pixel & 0x100) >> 7);
    *g = ((pixel & 0x38) >> 1) | ((pixel & 0x200) >> 8);
    *b = ((pixel & 0xc0) >> 3) | ((pixel & 0x400) >> 8);
  } else {
    uint16_t color = ppu->cgram[pixel & 0xff];
    *r = color & 0x1f;
    *g = (color >> 5) & 0x1f;
    *b = (color >> 10) & 0x1f;
  }
  if(layer == 4 && pixel < 0xc0) layer = 6; // sprites with palette color < 0xc0
  return layer;
}

static void ppu_handleOPT(Ppu* ppu, int layer, int* lx, int* ly) {
  int x = *lx;
  int y = *ly;
  int column = 0;
  if(ppu->mode == 6) {
    column = ((x - (x & 0xf)) - ((ppu->bgLayer[layer].hScroll * 2) & 0xfff0)) >> 4;
  } else {
    column = ((x - (x & 0x7)) - (ppu->bgLayer[layer].hScroll & 0xfff8)) >> 3;
  }
  if(column > 0) {
    // fetch offset values from layer 3 tilemap
    int valid = layer == 0 ? 0x2000 : 0x4000;
    uint16_t hOffset = ppu_getOffsetValue(ppu, column - 1, 0);
    uint16_t vOffset = 0;
    if(ppu->mode == 4) {
      if(hOffset & 0x8000) {
        vOffset = hOffset;
        hOffset = 0;
      }
    } else {
      vOffset = ppu_getOffsetValue(ppu, column - 1, 1);
    }
    if(ppu->mode == 6) {
      // TODO: not sure if correct
      if(hOffset & valid) *lx = (((hOffset & 0x3f8) + (column * 8)) * 2) | (x & 0xf);
    } else {
      if(hOffset & valid) *lx = ((hOffset & 0x3f8) + (column * 8)) | (x & 0x7);
    }
    // TODO: not sure if correct for interlace
    if(vOffset & valid) *ly = (vOffset & 0x3ff) + (y - ppu->bgLayer[layer].vScroll);
  }
}

static uint16_t ppu_getOffsetValue(Ppu* ppu, int col, int row) {
  int x = col * 8 + ppu->bgLayer[2].hScroll;
  int y = row * 8 + ppu->bgLayer[2].vScroll;
  int tileBits = ppu->bgLayer[2].bigTiles ? 4 : 3;
  int tileHighBit = ppu->bgLayer[2].bigTiles ? 0x200 : 0x100;
  uint16_t tilemapAdr = ppu->bgLayer[2].tilemapAdr + (((y >> tileBits) & 0x1f) << 5 | ((x >> tileBits) & 0x1f));
  if((x & tileHighBit) && ppu->bgLayer[2].tilemapWider) tilemapAdr += 0x400;
  if((y & tileHighBit) && ppu->bgLayer[2].tilemapHigher) tilemapAdr += ppu->bgLayer[2].tilemapWider ? 0x800 : 0x400;
  return ppu->vram[tilemapAdr & 0x7fff];
}

/* Mode 2/4 decide per pass whether any column applies OPT, which reads the
 * whole offset table anyway: they keep it in g_opt_word (row 0 = the H words,
 * row 1 = the V words; Mode 4 has row 0 only) for PpuDrawBackground_opt, which
 * draws the same pass right after -- nothing writes VRAM or BG3's registers in
 * between. Out of line: once a pass, and inlined they grew PpuDrawBackgrounds
 * past its slot in the PPU window (snes_core.ld). */
__attribute__((noinline)) static bool PpuMode4HasOpt(Ppu *ppu) {
  uint16_t any = 0;
  for (int c = 0; c < 32; c++)
    any |= g_opt_word[0][c] = ppu_getOffsetValue(ppu, c, 0);
  return (any & 0x6000) != 0;
}

__attribute__((noinline)) static bool PpuMode2HasOpt(Ppu *ppu) {
  uint16_t any = 0;
  for (int c = 0; c < 32; c++) {
    any |= g_opt_word[0][c] = ppu_getOffsetValue(ppu, c, 0);
    any |= g_opt_word[1][c] = ppu_getOffsetValue(ppu, c, 1);
  }
  return (any & 0x6000) != 0;
}

static int ppu_getPixelForBgLayer(Ppu* ppu, int x, int y, int layer, bool priority) {
  // figure out address of tilemap word and read it
  bool wideTiles = ppu->bgLayer[layer].bigTiles || ppu->mode == 5 || ppu->mode == 6;
  int tileBitsX = wideTiles ? 4 : 3;
  int tileHighBitX = wideTiles ? 0x200 : 0x100;
  int tileBitsY = ppu->bgLayer[layer].bigTiles ? 4 : 3;
  int tileHighBitY = ppu->bgLayer[layer].bigTiles ? 0x200 : 0x100;
  uint16_t tilemapAdr = ppu->bgLayer[layer].tilemapAdr + (((y >> tileBitsY) & 0x1f) << 5 | ((x >> tileBitsX) & 0x1f));
  if((x & tileHighBitX) && ppu->bgLayer[layer].tilemapWider) tilemapAdr += 0x400;
  if((y & tileHighBitY) && ppu->bgLayer[layer].tilemapHigher) tilemapAdr += ppu->bgLayer[layer].tilemapWider ? 0x800 : 0x400;
  uint16_t tile = ppu->vram[tilemapAdr & 0x7fff];
  // check priority, get palette
  if(((bool) (tile & 0x2000)) != priority) return 0; // wrong priority
  int paletteNum = (tile & 0x1c00) >> 10;
  // figure out position within tile
  int row = (tile & 0x8000) ? 7 - (y & 0x7) : (y & 0x7);
  int col = (tile & 0x4000) ? (x & 0x7) : 7 - (x & 0x7);
  int tileNum = tile & 0x3ff;
  if(wideTiles) {
    // if unflipped right half of tile, or flipped left half of tile
    if(((bool) (x & 8)) ^ ((bool) (tile & 0x4000))) tileNum += 1;
  }
  if(ppu->bgLayer[layer].bigTiles) {
    // if unflipped bottom half of tile, or flipped upper half of tile
    if(((bool) (y & 8)) ^ ((bool) (tile & 0x8000))) tileNum += 0x10;
  }
  // read tiledata, ajust palette for mode 0
  int bitDepth = bitDepthsPerMode[ppu->mode][layer];
  if(ppu->mode == 0) paletteNum += 8 * layer;
  // plane 1 (always)
  int paletteSize = 4;
  uint16_t plane1 = ppu->vram[(ppu->bgLayer[layer].tileAdr + ((tileNum & 0x3ff) * 4 * bitDepth) + row) & 0x7fff];
  int pixel = (plane1 >> col) & 1;
  pixel |= ((plane1 >> (8 + col)) & 1) << 1;
  // plane 2 (for 4bpp, 8bpp)
  if(bitDepth > 2) {
    paletteSize = 16;
    uint16_t plane2 = ppu->vram[(ppu->bgLayer[layer].tileAdr + ((tileNum & 0x3ff) * 4 * bitDepth) + 8 + row) & 0x7fff];
    pixel |= ((plane2 >> col) & 1) << 2;
    pixel |= ((plane2 >> (8 + col)) & 1) << 3;
  }
  // plane 3 & 4 (for 8bpp)
  if(bitDepth > 4) {
    paletteSize = 256;
    uint16_t plane3 = ppu->vram[(ppu->bgLayer[layer].tileAdr + ((tileNum & 0x3ff) * 4 * bitDepth) + 16 + row) & 0x7fff];
    pixel |= ((plane3 >> col) & 1) << 4;
    pixel |= ((plane3 >> (8 + col)) & 1) << 5;
    uint16_t plane4 = ppu->vram[(ppu->bgLayer[layer].tileAdr + ((tileNum & 0x3ff) * 4 * bitDepth) + 24 + row) & 0x7fff];
    pixel |= ((plane4 >> col) & 1) << 6;
    pixel |= ((plane4 >> (8 + col)) & 1) << 7;
  }
  // return cgram index, or 0 if transparent, palette number in bits 10-8 for 8-color layers
  return pixel == 0 ? 0 : paletteSize * paletteNum + pixel;
}

static void ppu_calculateMode7Starts(Ppu* ppu, int y) {
  // expand 13-bit values to signed values
  int hScroll = ((int16_t) (ppu->m7matrix[6] << 3)) >> 3;
  int vScroll = ((int16_t) (ppu->m7matrix[7] << 3)) >> 3;
  int xCenter = ((int16_t) (ppu->m7matrix[4] << 3)) >> 3;
  int yCenter = ((int16_t) (ppu->m7matrix[5] << 3)) >> 3;
  // do calculation
  int clippedH = hScroll - xCenter;
  int clippedV = vScroll - yCenter;
  clippedH = (clippedH & 0x2000) ? (clippedH | ~1023) : (clippedH & 1023);
  clippedV = (clippedV & 0x2000) ? (clippedV | ~1023) : (clippedV & 1023);
  if(ppu->bgLayer[0].mosaicEnabled && ppu->mosaicSize > 1) {
    y -= (y - ppu->mosaicStartLine) % ppu->mosaicSize;
  }
  uint8_t ry = ppu->m7yFlip ? 255 - y : y;
  ppu->m7startX = (
    ((ppu->m7matrix[0] * clippedH) & ~63) +
    ((ppu->m7matrix[1] * ry) & ~63) +
    ((ppu->m7matrix[1] * clippedV) & ~63) +
    (xCenter << 8)
  );
  ppu->m7startY = (
    ((ppu->m7matrix[2] * clippedH) & ~63) +
    ((ppu->m7matrix[3] * ry) & ~63) +
    ((ppu->m7matrix[3] * clippedV) & ~63) +
    (yCenter << 8)
  );
}

static int ppu_getPixelForMode7(Ppu* ppu, int x, int layer, bool priority) {
  uint8_t rx = ppu->m7xFlip ? 255 - x : x;
  int xPos = (ppu->m7startX + ppu->m7matrix[0] * rx) >> 8;
  int yPos = (ppu->m7startY + ppu->m7matrix[2] * rx) >> 8;
  bool outsideMap = xPos < 0 || xPos >= 1024 || yPos < 0 || yPos >= 1024;
  xPos &= 0x3ff;
  yPos &= 0x3ff;
  if(!ppu->m7largeField) outsideMap = false;
  uint8_t tile = outsideMap ? 0 : ppu->vram[(yPos >> 3) * 128 + (xPos >> 3)] & 0xff;
  uint8_t pixel = outsideMap && !ppu->m7charFill ? 0 : ppu->vram[tile * 64 + (yPos & 7) * 8 + (xPos & 7)] >> 8;
  if(layer == 1) {
    if(((bool) (pixel & 0x80)) != priority) return 0;
    return pixel & 0x7f;
  }
  return pixel;
}

static bool ppu_getWindowState(Ppu* ppu, int layer, int x) {
  if(!ppu->windowLayer[layer].window1enabled && !ppu->windowLayer[layer].window2enabled) {
    return false;
  }
  if(ppu->windowLayer[layer].window1enabled && !ppu->windowLayer[layer].window2enabled) {
    bool test = x >= ppu->window1left && x <= ppu->window1right;
    return ppu->windowLayer[layer].window1inversed ? !test : test;
  }
  if(!ppu->windowLayer[layer].window1enabled && ppu->windowLayer[layer].window2enabled) {
    bool test = x >= ppu->window2left && x <= ppu->window2right;
    return ppu->windowLayer[layer].window2inversed ? !test : test;
  }
  bool test1 = x >= ppu->window1left && x <= ppu->window1right;
  bool test2 = x >= ppu->window2left && x <= ppu->window2right;
  if(ppu->windowLayer[layer].window1inversed) test1 = !test1;
  if(ppu->windowLayer[layer].window2inversed) test2 = !test2;
  switch(ppu->windowLayer[layer].maskLogic) {
    case 0: return test1 || test2;
    case 1: return test1 && test2;
    case 2: return test1 != test2;
    case 3: return test1 == test2;
  }
  return false;
}

/* One pass over OAM builds, for every scanline, the set of sprites whose
 * y-range covers it — so the per-line evaluation only visits candidates
 * instead of rescanning all 128 entries 224 times a frame. Candidacy is a
 * function of OAM y bytes, the highOam size bits, OBSEL and SETINI alone;
 * writes to any of those clear objCacheValid. x, priority rotation and the
 * hardware's 32-sprite/34-tile limits are still applied per line, in the
 * exact order of the full scan, so the output is bit-identical. */
static void ppu_rebuildSpriteLineCache(Ppu *ppu) {
  memset(ppu->objLineCand, 0, sizeof(ppu->objLineCand));
  for (int s = 0; s < 128; s++) {
    uint8_t index = (uint8_t)(s * 2);
    uint8_t y = ppu->oam[index] >> 8;
    int spriteSize = spriteSizes[ppu->objSize][(ppu->highOam[index >> 3] >> ((index & 7) + 1)) & 1];
    int spriteHeight = ppu->objInterlace ? spriteSize / 2 : spriteSize;
    for (int row = 0; row < spriteHeight; row++) {
      uint8_t l = (uint8_t)(y + row);   /* same wraparound as (uint8)(line - y) < height */
      if (l < 240)
        ppu->objLineCand[l][s >> 5] |= 1u << (s & 31);
    }
  }
  ppu->objCacheValid = 1;
}


static bool ppu_evaluateSprites(Ppu* ppu, int line) {
  // TODO: iterate over oam normally to determine in-range sprites,
  //   then iterate those in-range sprites in reverse for tile-fetching
  // TODO: rectangular sprites
  if (!ppu->objCacheValid)
    ppu_rebuildSpriteLineCache(ppu);
  const uint32_t *cand = ppu->objLineCand[line];
  int spritesFound = 0;
  int tilesFound = 0;
  /* the full scan started at this sprite and wrapped through all 128;
   * visit the candidates in that same order: s0..127, then 0..s0-1 */
  int s0 = ppu->objPriority ? ((ppu->oamAdr & 0xfe) >> 1) : 0;
  for (int half = 0; half != 2; half++) {
    int lo = half ? 0 : s0, hi = half ? s0 : 128;
    for (int w = lo >> 5; w * 32 < hi; w++) {
      uint32_t bits = cand[w];
      if (w == lo >> 5)
        bits &= ~0u << (lo & 31);
      if (hi - w * 32 < 32)
        bits &= (1u << (hi & 31)) - 1;
      while (bits) {
        int s = w * 32 + __builtin_ctz(bits);
        bits &= bits - 1;
        uint8_t index = (uint8_t)(s * 2);
        uint8_t y = ppu->oam[index] >> 8;
        // check if the sprite is on this line and get the sprite size
        uint8_t row = line - y;
        int spriteSize = spriteSizes[ppu->objSize][(ppu->highOam[index >> 3] >> ((index & 7) + 1)) & 1];
        {
          // in y-range, get the x location, using the high bit as well
          int x = ppu->oam[index] & 0xff;
          x |= ((ppu->highOam[index >> 3] >> (index & 7)) & 1) << 8;
          if(x > 255) x -= 512;
          // if in x-range (x == -256 is a hardware quirk: still on-screen
          // despite being more negative than any -spriteSize -- Power Rangers
          // The Movie parks sprites there; dinkc64 80e1980)
          if(x > -spriteSize || x == -256) {
            // break if we found 32 sprites already
            spritesFound++;
            if(spritesFound > 32) {
              ppu->rangeOver = true;
              goto done;
            }
            // update row according to obj-interlace
            if(ppu->objInterlace) row = row * 2 + (ppu->evenFrame ? 0 : 1);
            // get some data for the sprite and y-flip row if needed
            int oam1 = ppu->oam[index + 1];
            int objAdr = (oam1 & 0x100) ? ppu->objTileAdr2 : ppu->objTileAdr1;
            if(oam1 & 0x8000) row = spriteSize - 1 - row;
            // fetch all tiles in x-range
            int paletteBase = 0x80 + 16 * ((oam1 & 0xe00) >> 9);
            int prio = SPRITE_PRIO_TO_PRIO((oam1 & 0x3000) >> 12, (oam1 & 0x800) == 0);
            PpuZbufType z = paletteBase + (prio << 8);

            for(int col = 0; col < spriteSize; col += 8) {
              if(col + x > -8 && col + x < 256) {
                // break if we found 34 8*1 slivers already
                tilesFound++;
                if(tilesFound > 34) {
                  ppu->timeOver = true;
                  goto done;
                }
                // figure out which tile this uses, looping within 16x16 pages, and get it's data
                int usedCol = oam1 & 0x4000 ? spriteSize - 1 - col : col;
                int usedTile = ((((oam1 & 0xff) >> 4) + (row >> 3)) << 4) | (((oam1 & 0xf) + (usedCol >> 3)) & 0xf);
                uint16 *addr = &ppu->vram[(objAdr + usedTile * 16 + (row & 0x7)) & 0x7fff];
                PPU_PROBE_VRAM_ADR(objAdr + usedTile * 16 + (row & 0x7));
                /* On a frameskipped frame nobody ever reads objBuffer -- the
                 * compositing that consumes it is behind the g_ppu_skip_render
                 * return in ppu_runLine, whose comment says "the pixels below do
                 * not [matter]". These pixels are ABOVE that line and did not
                 * matter either: three frames in four were decoding and writing
                 * sprite pixels into a buffer that was then thrown away.
                 *
                 * The scan itself must still run in full -- the 32-sprite and
                 * 34-sliver limits set rangeOver/timeOver, which games read at
                 * $213E -- and so must the VRAM probe above, which feeds the line
                 * cache's dependency tracking. Only the decode and the pixel
                 * loops go. One test per sliver (5.46 per line, measured) removes
                 * eight pixel iterations each.
                 *
                 * DEFAULT OFF: implemented and rig-verified (hashes identical on
                 * ALttP 400f; +626 insn/frame there, which is the test being paid
                 * with nothing to skip because the rig draws every frame), but
                 * MEASURED, AND IT IS NOTHING: 52.29 / 52.36 / 52.21 fps against
                 * a 52.36 baseline, Zelda 3 rain, 900 deterministic frames. The
                 * arithmetic said ~1.4% of instructions; at this chip's observed
                 * transfer ratio that is ~0.25 fps, and it did not show. Sprite
                 * pixels are simply not enough of the frame here -- the census
                 * counts 5.46 slivers per line against a limit of 34. Left off. */
                uint32 plane = addr[0] | addr[8] << 16;
                /* a fully transparent sliver writes nothing: no decode, no loop */
                if (!plane)
                  continue;
                uint32 chunky = PpuDecode4bpp(plane);
                /* Screen pixel px is nibble px of `chunky` with bit 0x4000 set,
                 * nibble 7-px without; reverse the nibbles once so both cases
                 * read nibble px. Then visit only the opaque pixels inside the
                 * visible range [px_left, px_right): each is still written at
                 * most once and only onto a free objBuffer slot, exactly as the
                 * pixel-by-pixel loops did, so the result is the same. */
                if (!(oam1 & 0x4000)) {
                  chunky = __builtin_bswap32(chunky);
                  chunky = ((chunky >> 4) & 0x0f0f0f0fu) | ((chunky & 0x0f0f0f0fu) << 4);
                }
                int px_left = IntMax(-(col + x + kPpuExtraLeftRight), 0);
                int px_right = IntMin(256 + kPpuExtraLeftRight - (col + x), 8);
                uint32 opaque = (chunky | chunky >> 1 | chunky >> 2 | chunky >> 3) & 0x11111111u;
                opaque &= (px_right >= 8 ? ~0u : (1u << (px_right * 4)) - 1u) & (~0u << (px_left * 4));
                PpuZbufType *dst = ppu->objBuffer.data + col + x + kPpuExtraLeftRight;
                while (opaque) {
                  uint32 b = (uint32)__builtin_ctz(opaque);
                  opaque &= opaque - 1;
                  PpuZbufType *d = dst + (b >> 2);
                  if ((d[0] & 0xff) == 0)
                    d[0] = z + ((chunky >> b) & 0xf);
                }

              }
            }
          }
        }
      }
    }
  }
done:
  return tilesFound != 0;
}

static uint16_t ppu_getVramRemap(Ppu* ppu) {
  uint16_t adr = ppu->vramPointer;
  switch(ppu->vramRemapMode) {
    case 0: return adr;
    case 1: return (adr & 0xff00) | ((adr & 0xe0) >> 5) | ((adr & 0x1f) << 3);
    case 2: return (adr & 0xfe00) | ((adr & 0x1c0) >> 6) | ((adr & 0x3f) << 3);
    case 3: return (adr & 0xfc00) | ((adr & 0x380) >> 7) | ((adr & 0x7f) << 3);
  }
  return adr;
}

/* LAFVIN kit: the reads that need nothing from the part of the Ppu that draws.
 * The counters, their latches and the open bus belong to the reads alone, so
 * the main core may do these while the other one draws; it brings the two
 * things a write or a line can change. See picture.c. */
uint8_t ppu_read_seen(Ppu* ppu, uint8_t adr, int m7a, int m7b, bool even) {
  switch(adr) {
    case 0x04: case 0x14: case 0x24:
    case 0x05: case 0x15: case 0x25:
    case 0x06: case 0x16: case 0x26:
    case 0x08: case 0x18: case 0x28:
    case 0x09: case 0x19: case 0x29:
    case 0x0a: case 0x1a: case 0x2a: {
      return ppu->ppu1openBus;
    }
    case 0x34:
    case 0x35:
    case 0x36: {
      int result = m7a * (m7b >> 8);
      ppu->ppu1openBus = (result >> (8 * (adr - 0x34))) & 0xff;
      return ppu->ppu1openBus;
    }
    case 0x37: {
      // TODO: only when ppulatch is set
      ppu->hCount = ppu->snes->hPos / 4;
      ppu->vCount = ppu->snes->vPos;
      ppu->countersLatched = true;
      return ppu->snes->openBus;
    }
    case 0x3c: {
      uint8_t val = 0;
      if(ppu->hCountSecond) {
        val = ((ppu->hCount >> 8) & 1) | (ppu->ppu2openBus & 0xfe);
      } else {
        val = ppu->hCount & 0xff;
      }
      ppu->hCountSecond = !ppu->hCountSecond;
      ppu->ppu2openBus = val;
      return val;
    }
    case 0x3d: {
      uint8_t val = 0;
      if(ppu->vCountSecond) {
        val = ((ppu->vCount >> 8) & 1) | (ppu->ppu2openBus & 0xfe);
      } else {
        val = ppu->vCount & 0xff;
      }
      ppu->vCountSecond = !ppu->vCountSecond;
      ppu->ppu2openBus = val;
      return val;
    }
    case 0x3f: {
      uint8_t val = 0x3; // ppu2 version (low 4 bits)
      if (ppu->snes && ppu->snes->pal)
        val |= 0x10; /* bit 4: PAL */
      val |= ppu->ppu2openBus & 0x20;
      val |= ppu->countersLatched << 6;
      val |= even << 7;
      ppu->countersLatched = false; // TODO: only when ppulatch is set
      ppu->hCountSecond = false;
      ppu->vCountSecond = false;
      ppu->ppu2openBus = val;
      return val;
    }
    default: {
      return ppu->snes->openBus;
    }
  }
}

uint8_t ppu_read(Ppu* ppu, uint8_t adr) {
  switch(adr) {
    case 0x38: {
      uint8_t ret = 0;
      if(ppu->oamInHigh) {
        ret = ppu->highOam[((ppu->oamAdr & 0xf) << 1) | ppu->oamSecondWrite];
        if(ppu->oamSecondWrite) {
          ppu->oamAdr++;
          if(ppu->oamAdr == 0) ppu->oamInHigh = false;
        }
      } else {
        if(!ppu->oamSecondWrite) {
          ret = ppu->oam[ppu->oamAdr] & 0xff;
        } else {
          ret = ppu->oam[ppu->oamAdr++] >> 8;
          if(ppu->oamAdr == 0) ppu->oamInHigh = true;
        }
      }
      ppu->oamSecondWrite = !ppu->oamSecondWrite;
      ppu->ppu1openBus = ret;
      return ret;
    }
    case 0x39: {
      uint16_t val = ppu->vramReadBuffer;
      if(!ppu->vramIncrementOnHigh) {
        ppu->vramReadBuffer = ppu->vram[ppu_getVramRemap(ppu) & 0x7fff];
        ppu->vramPointer += ppu->vramIncrement;
      }
      ppu->ppu1openBus = val & 0xff;
      return val & 0xff;
    }
    case 0x3a: {
      uint16_t val = ppu->vramReadBuffer;
      if(ppu->vramIncrementOnHigh) {
        ppu->vramReadBuffer = ppu->vram[ppu_getVramRemap(ppu) & 0x7fff];
        ppu->vramPointer += ppu->vramIncrement;
      }
      ppu->ppu1openBus = val >> 8;
      return val >> 8;
    }
    case 0x3b: {
      uint8_t ret = 0;
      if(!ppu->cgramSecondWrite) {
        ret = ppu->cgram[ppu->cgramPointer] & 0xff;
      } else {
        ret = ((ppu->cgram[ppu->cgramPointer++] >> 8) & 0x7f) | (ppu->ppu2openBus & 0x80);
      }
      ppu->cgramSecondWrite = !ppu->cgramSecondWrite;
      ppu->ppu2openBus = ret;
      return ret;
    }
    case 0x3e: {
      uint8_t val = 0x1; // ppu1 version (4 bit)
      val |= ppu->ppu1openBus & 0x10;
      /* The only reader of rangeOver/timeOver in the whole emulator. Until a
       * game has asked for them, sprite evaluation on a frameskipped line has no
       * observable effect at all and can be skipped outright; from the first read
       * onward this latches and the evaluation is exact again, for ever. */
      g_stat77_read = true;
      val |= ppu->rangeOver << 6;
      val |= ppu->timeOver << 7;
      ppu->ppu1openBus = val;
      return val;
    }
    default: {
      return ppu_read_seen(ppu, adr, ppu->m7matrix[0], ppu->m7matrix[1], ppu->evenFrame);
    }
  }
}

/* The data ports a DMA streams into, shared by ppu_write and ppu_dma_write:
 * $2104 OAMDATA, $2118/$2119 VMDATAL/VMDATAH, $2122 CGDATA. */
static inline __attribute__((always_inline)) void ppu_port_oamdata(Ppu* ppu, uint8_t val) {
  if(ppu->oamInHigh) {
    uint32_t high_index = ((ppu->oamAdr & 0xf) << 1) | ppu->oamSecondWrite;
    uint8_t *dst = &ppu->highOam[high_index];
    *dst = val;
    ppu->objCacheValid = 0;   /* size / x-high bits moved */
    if(ppu->oamSecondWrite) {
      ppu->oamAdr++;
      if(ppu->oamAdr == 0) ppu->oamInHigh = false;
    }
  } else {
    if(!ppu->oamSecondWrite) {
      ppu->oamBuffer = val;
    } else {
      uint16_t value = (val << 8) | ppu->oamBuffer;
      ppu->oam[ppu->oamAdr++] = value;
      ppu->objCacheValid = 0;   /* a sprite may have moved vertically */
      if(ppu->oamAdr == 0) ppu->oamInHigh = true;
    }
  }
  ppu->oamSecondWrite = !ppu->oamSecondWrite;
}

static inline __attribute__((always_inline)) void ppu_port_vmdatal(Ppu* ppu, uint8_t val) {
  // TODO: vram access during rendering (also cgram and oam)
  uint16_t vramAdr = ppu_getVramRemap(ppu);
  uint16_t *dst = &ppu->vram[vramAdr & 0x7fff];
  uint16_t value = (*dst & 0xff00) | val;
  *dst = value;
  if(!ppu->vramIncrementOnHigh) ppu->vramPointer += ppu->vramIncrement;
}

static inline __attribute__((always_inline)) void ppu_port_vmdatah(Ppu* ppu, uint8_t val) {
  uint16_t vramAdr = ppu_getVramRemap(ppu);
  uint16_t *dst = &ppu->vram[vramAdr & 0x7fff];
  uint16_t value = (*dst & 0x00ff) | (val << 8);
  *dst = value;
  if(ppu->vramIncrementOnHigh) ppu->vramPointer += ppu->vramIncrement;
}

static inline __attribute__((always_inline)) void ppu_port_cgdata(Ppu* ppu, uint8_t val) {
  if(!ppu->cgramSecondWrite) {
    ppu->cgramBuffer = val;
  } else {
    uint16_t value = (val << 8) | ppu->cgramBuffer;
    if (ppu->cgram[ppu->cgramPointer] != value) {
      g_cgram_dirty[ppu->cgramPointer >> 5] |= 1u << (ppu->cgramPointer & 31);
      g_cgram_dirty_any = true;
    }
    ppu->cgram[ppu->cgramPointer++] = value;
  }
  ppu->cgramSecondWrite = !ppu->cgramSecondWrite;
}

void ppu_write(Ppu* ppu, uint8_t adr, uint8_t val) {
//  if (adr != 24 && adr != 25)
//    printf("ppu_write(%d, %d)\n", adr, val);
  switch(adr) {
    case 0x00: {
      // TODO: oam address reset when written on first line of vblank, (and when forced blank is disabled?)
      ppu->brightness = val & 0xf;
      ppu->forcedBlank = val & 0x80;
      break;
    }
    case 0x01: {
      ppu->objSize = val >> 5;
      ppu->objTileAdr1 = (val & 7) << 13;
      ppu->objTileAdr2 = ppu->objTileAdr1 + (((val & 0x18) + 8) << 9);
      ppu->objCacheValid = 0;   /* sprite sizes moved */
      break;
    }
    case 0x02: {
      ppu->oamAdr = val;
      ppu->oamAdrWritten = ppu->oamAdr;
      ppu->oamInHigh = ppu->oamInHighWritten;
      ppu->oamSecondWrite = false;
      break;
    }
    case 0x03: {
      ppu->objPriority = val & 0x80;
      ppu->oamInHigh = val & 1;
      ppu->oamInHighWritten = ppu->oamInHigh;
      ppu->oamAdr = ppu->oamAdrWritten;
      ppu->oamSecondWrite = false;
      break;
    }
    case 0x04: {
      ppu_port_oamdata(ppu, val);
      break;
    }
    case 0x05: {
      ppu->mode = val & 0x7;
      ppu->bg3priority = val & 0x8;
      ppu->bgLayer[0].bigTiles = val & 0x10;
      ppu->bgLayer[1].bigTiles = val & 0x20;
      ppu->bgLayer[2].bigTiles = val & 0x40;
      ppu->bgLayer[3].bigTiles = val & 0x80;
      break;
    }
    case 0x06: {
      // TODO: mosaic line reset specifics
      ppu->bgLayer[0].mosaicEnabled = val & 0x1;
      ppu->bgLayer[1].mosaicEnabled = val & 0x2;
      ppu->bgLayer[2].mosaicEnabled = val & 0x4;
      ppu->bgLayer[3].mosaicEnabled = val & 0x8;
      ppu->mosaicEnabled = val & 0x0f;
      ppu->mosaicSize = (val >> 4) + 1;
      ppu->mosaicStartLine = 0;// ppu->snes->vPos;
      break;
    }
    case 0x07:
    case 0x08:
    case 0x09:
    case 0x0a: {
      ppu->bgLayer[adr - 7].tilemapWider = val & 0x1;
      ppu->bgLayer[adr - 7].tilemapHigher = val & 0x2;
      ppu->bgLayer[adr - 7].tilemapAdr = (val & 0xfc) << 8;
      break;
    }
    case 0x0b: {
      ppu->bgLayer[0].tileAdr = (val & 0xf) << 12;
      ppu->bgLayer[1].tileAdr = (val & 0xf0) << 8;
      break;
    }
    case 0x0c: {
      ppu->bgLayer[2].tileAdr = (val & 0xf) << 12;
      ppu->bgLayer[3].tileAdr = (val & 0xf0) << 8;
      break;
    }
    case 0x0d: {
      ppu->m7matrix[6] = ((val << 8) | ppu->m7prev) & 0x1fff;
      ppu->m7prev = val;
      // fallthrough to normal layer BG-HOFS
    }
    case 0x0f:
    case 0x11:
    case 0x13: {
      ppu->bgLayer[(adr - 0xd) / 2].hScroll = ((val << 8) | (ppu->scrollPrev & 0xf8) | (ppu->scrollPrev2 & 0x7)) & 0x3ff;
      ppu->scrollPrev = val;
      ppu->scrollPrev2 = val;
      break;
    }
    case 0x0e: {
      ppu->m7matrix[7] = ((val << 8) | ppu->m7prev) & 0x1fff;
      ppu->m7prev = val;
      // fallthrough to normal layer BG-VOFS
    }
    case 0x10:
    case 0x12:
    case 0x14: {
      ppu->bgLayer[(adr - 0xe) / 2].vScroll = ((val << 8) | ppu->scrollPrev) & 0x3ff;
      ppu->scrollPrev = val;
      break;
    }
    case 0x15: {
      if((val & 3) == 0) {
        ppu->vramIncrement = 1;
      } else if((val & 3) == 1) {
        ppu->vramIncrement = 32;
      } else {
        ppu->vramIncrement = 128;
      }
      ppu->vramRemapMode = (val & 0xc) >> 2;
      ppu->vramIncrementOnHigh = val & 0x80;
      break;
    }
    case 0x16: {
      ppu->vramPointer = (ppu->vramPointer & 0xff00) | val;
      ppu->vramReadBuffer = ppu->vram[ppu_getVramRemap(ppu) & 0x7fff];
      break;
    }
    case 0x17: {
      ppu->vramPointer = (ppu->vramPointer & 0x00ff) | (val << 8);
      ppu->vramReadBuffer = ppu->vram[ppu_getVramRemap(ppu) & 0x7fff];
      break;
    }
    case 0x18: {
      ppu_port_vmdatal(ppu, val);
      break;
    }
    case 0x19: {
      ppu_port_vmdatah(ppu, val);
      break;
    }
    case 0x1a: {
      ppu->m7largeField = val & 0x80;
      ppu->m7charFill = val & 0x40;
      ppu->m7yFlip = val & 0x2;
      ppu->m7xFlip = val & 0x1;
      break;
    }
    case 0x1b:
    case 0x1c:
    case 0x1d:
    case 0x1e: {
      ppu->m7matrix[adr - 0x1b] = (val << 8) | ppu->m7prev;
      ppu->m7prev = val;
      break;
    }
    case 0x1f:
    case 0x20: {
      ppu->m7matrix[adr - 0x1b] = ((val << 8) | ppu->m7prev) & 0x1fff;
      ppu->m7prev = val;
      break;
    }
    case 0x21: {
      ppu->cgramPointer = val;
      ppu->cgramSecondWrite = false;
      break;
    }
    case 0x22: {
      ppu_port_cgdata(ppu, val);
      break;
    }
    case 0x23:
    case 0x24:
    case 0x25: {

      if (adr == 0x23)
        ppu->windowsel = (ppu->windowsel & ~0xff) | val;
      else if (adr == 0x24)
        ppu->windowsel = (ppu->windowsel & ~0xff00) | (val << 8);
      else if (adr == 0x25)
        ppu->windowsel = (ppu->windowsel & ~0xff0000) | (val << 16);

      ppu->windowLayer[(adr - 0x23) * 2].window1inversed = val & 0x1;
      ppu->windowLayer[(adr - 0x23) * 2].window1enabled = val & 0x2;
      ppu->windowLayer[(adr - 0x23) * 2].window2inversed = val & 0x4;
      ppu->windowLayer[(adr - 0x23) * 2].window2enabled = val & 0x8;
      ppu->windowLayer[(adr - 0x23) * 2 + 1].window1inversed = val & 0x10;
      ppu->windowLayer[(adr - 0x23) * 2 + 1].window1enabled = val & 0x20;
      ppu->windowLayer[(adr - 0x23) * 2 + 1].window2inversed = val & 0x40;
      ppu->windowLayer[(adr - 0x23) * 2 + 1].window2enabled = val & 0x80;
      break;
    }
    case 0x26: {
      ppu->window1left = val;
      break;
    }
    case 0x27: {
      ppu->window1right = val;
      break;
    }
    case 0x28: {
      ppu->window2left = val;
      break;
    }
    case 0x29: {
      ppu->window2right = val;
      break;
    }
    case 0x2a: {
      ppu->windowLayer[0].maskLogic = val & 0x3;
      ppu->windowLayer[1].maskLogic = (val >> 2) & 0x3;
      ppu->windowLayer[2].maskLogic = (val >> 4) & 0x3;
      ppu->windowLayer[3].maskLogic = (val >> 6) & 0x3;
      break;
    }
    case 0x2b: {
      ppu->windowLayer[4].maskLogic = val & 0x3;
      ppu->windowLayer[5].maskLogic = (val >> 2) & 0x3;
      break;
    }
    case 0x2c: {
      ppu->screenEnabled[0] = val;
      ppu->layer[0].mainScreenEnabled = val & 0x1;
      ppu->layer[1].mainScreenEnabled = val & 0x2;
      ppu->layer[2].mainScreenEnabled = val & 0x4;
      ppu->layer[3].mainScreenEnabled = val & 0x8;
      ppu->layer[4].mainScreenEnabled = val & 0x10;
      break;
    }
    case 0x2d: {
      ppu->screenEnabled[1] = val;
      ppu->layer[0].subScreenEnabled = val & 0x1;
      ppu->layer[1].subScreenEnabled = val & 0x2;
      ppu->layer[2].subScreenEnabled = val & 0x4;
      ppu->layer[3].subScreenEnabled = val & 0x8;
      ppu->layer[4].subScreenEnabled = val & 0x10;
      break;
    }
    case 0x2e: {
      ppu->screenWindowed[0] = val;
      ppu->layer[0].mainScreenWindowed = val & 0x1;
      ppu->layer[1].mainScreenWindowed = val & 0x2;
      ppu->layer[2].mainScreenWindowed = val & 0x4;
      ppu->layer[3].mainScreenWindowed = val & 0x8;
      ppu->layer[4].mainScreenWindowed = val & 0x10;
      break;
    }
    case 0x2f: {
      ppu->screenWindowed[1] = val;
      ppu->layer[0].subScreenWindowed = val & 0x1;
      ppu->layer[1].subScreenWindowed = val & 0x2;
      ppu->layer[2].subScreenWindowed = val & 0x4;
      ppu->layer[3].subScreenWindowed = val & 0x8;
      ppu->layer[4].subScreenWindowed = val & 0x10;
      break;
    }
    case 0x30: {
      ppu->directColor = val & 0x1;
      ppu->addSubscreen = val & 0x2;
      ppu->preventMathMode = (val & 0x30) >> 4;
      ppu->clipMode = (val & 0xc0) >> 6;
      break;
    }
    case 0x31: {
      ppu->subtractColor = val & 0x80;
      ppu->halfColor = val & 0x40;
      for(int i = 0; i < 6; i++) {
        ppu->mathEnabled[i] = val & (1 << i);
      }
      ppu->mathEnabledMask = (uint8_t)(val & 0x3f);   /* bit i == mathEnabled[i] */
      break;
    }
    case 0x32: {
      if(val & 0x80) ppu->fixedColorB = val & 0x1f;
      if(val & 0x40) ppu->fixedColorG = val & 0x1f;
      if(val & 0x20) ppu->fixedColorR = val & 0x1f;
      break;
    }
    case 0x33: {
      ppu->interlace = val & 0x1;
      if (ppu->objInterlace != (bool)(val & 0x2))
        ppu->objCacheValid = 0;   /* sprite heights halve/double */
      ppu->objInterlace = val & 0x2;
      ppu->overscan = val & 0x4;
      ppu->pseudoHires = val & 0x8;
      ppu->m7extBg = val & 0x40;
      break;
    }
    default: {
      break;
    }
  }
}

bool ppu_dma_ports(const uint8_t regs[4]) {
  int vram = 0;
  for (int k = 0; k < 4; k++) vram += regs[k] == 0x18 || regs[k] == 0x19;
  return vram == 4 ||
         (regs[0] == 0x04 && regs[1] == 0x04 && regs[2] == 0x04 && regs[3] == 0x04) ||
         (regs[0] == 0x22 && regs[1] == 0x22 && regs[2] == 0x22 && regs[3] == 0x22);
}

void ppu_dma_write(Ppu* ppu, const uint8_t regs[4], unsigned oi, const uint8_t* buf, uint32_t n) {
  if (regs[0] == 0x04) {
    for (uint32_t i = 0; i < n; i++) ppu_port_oamdata(ppu, buf[i]);
  } else if (regs[0] == 0x22) {
    for (uint32_t i = 0; i < n; i++) ppu_port_cgdata(ppu, buf[i]);
  } else {
    /* A word upload (VMDATAL, VMDATAH alternating; VMAIN increments after the
     * high byte): each low/high pair writes one VRAM word, the pointer moving
     * only after the high byte, so the pair is one remap and one store. Same
     * end state as the two read-modify-writes (the diagnostics above are the
     * only ones that see the half-written word). A transfer starting on the
     * high byte or ending on a low one does that byte alone. */
    if (ppu->vramIncrementOnHigh && regs[0] == 0x18 && regs[1] == 0x19 && regs[2] == 0x18 && regs[3] == 0x19) {
      uint32_t i = 0;
      if (oi & 1) ppu_port_vmdatah(ppu, buf[i++]);
      for (; i + 1 < n; i += 2) {
        ppu->vram[ppu_getVramRemap(ppu) & 0x7fff] = (uint16_t)(buf[i] | (buf[i + 1] << 8));
        ppu->vramPointer += ppu->vramIncrement;
      }
      if (i < n) ppu_port_vmdatal(ppu, buf[i]);
      return;
    }
    for (uint32_t i = 0; i < n; i++, oi++) {
      if (regs[oi & 3] == 0x18) ppu_port_vmdatal(ppu, buf[i]);
      else ppu_port_vmdatah(ppu, buf[i]);
    }
  }
}

int PpuGetCurrentRenderScale(Ppu *ppu, uint32_t render_flags) {
  return 1;
}
