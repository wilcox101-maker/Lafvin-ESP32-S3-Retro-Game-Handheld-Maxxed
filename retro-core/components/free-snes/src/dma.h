
#ifndef DMA_H
#define DMA_H

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct Dma Dma;

#include "snes.h"

typedef struct DmaChannel {
  uint8_t bAdr;
  uint16_t aAdr;
  uint8_t aBank;
  uint16_t size; // also indirect hdma adr
  uint8_t indBank; // hdma
  uint16_t tableAdr; // hdma
  uint8_t repCount; // hdma
  uint8_t unusedByte;
  bool dmaActive;
  bool hdmaActive;
  uint8_t mode;
  bool fixed;
  bool decrement;
  bool indirect; // hdma
  bool fromB;
  bool unusedBit;
  bool doTransfer; // hdma
  bool terminated; // hdma
  uint8_t offIndex;
} DmaChannel;

struct Dma {
  Snes* snes;
  DmaChannel channel[8];
  uint16_t hdmaTimer;
  uint8_t hclip;         /* H-IRQ dot moved mid-span: run_dots re-ends the span */
  bool dmaBusy;          /* these three are read as one word: dma_attention */
  uint32_t dmaTimer;
  uint8_t hdmaEnabled;   /* $420C mask: nonzero if any HDMA channel armed (empty-scan guard) */
  uint8_t pad[6];
};
_Static_assert(offsetof(Dma, hdmaTimer) % 4 == 0 && offsetof(Dma, dmaBusy) == offsetof(Dma, hdmaTimer) + 3,
               "dma_attention reads hdmaTimer to dmaBusy as one word");
typedef uint32_t __attribute__((may_alias)) DmaWord;
static inline bool dma_attention(const Dma* dma) { return *(const DmaWord*) &dma->hdmaTimer != 0; }

Dma* dma_init(Snes* snes);
void dma_free(Dma* dma);
void dma_reset(Dma* dma);
uint8_t dma_read(Dma* dma, uint16_t adr); // 43x0-43xf
void dma_write(Dma* dma, uint16_t adr, uint8_t val); // 43x0-43xf
void dma_doDma(Dma* dma);
void dma_initHdma(Dma* dma);
void dma_doHdma(Dma* dma);
bool dma_cycle(Dma* dma);
void dma_startDma(Dma* dma, uint8_t val, bool hdma);
void dma_saveload(Dma *dma, SaveLoadFunc *func, void *ctx);

#endif
