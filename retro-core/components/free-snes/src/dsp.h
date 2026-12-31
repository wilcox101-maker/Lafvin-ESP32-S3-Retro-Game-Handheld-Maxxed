
#ifndef DSP_H
#define DSP_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "saveload.h"

typedef struct Dsp Dsp;

typedef struct Apu Apu;

/* Native DSP output is 32040 Hz: 534 samples/frame NTSC, 640 PAL. */
#define DSP_SAMPLES_NTSC 534
#define DSP_SAMPLES_PAL  640
#define DSP_SAMPLES_MAX  DSP_SAMPLES_PAL

typedef struct DspChannel {
  // pitch
  uint16_t pitch;
  uint16_t pitchCounter;
  bool pitchModulation;
  // brr decoding
  int16_t decodeBuffer[19]; // 16 samples per brr-block, +3 for interpolation
  uint8_t srcn;
  uint16_t decodeOffset;
  uint8_t previousFlags; // from last sample
  int16_t old;
  int16_t older;
  bool useNoise;
  // adsr, envelope, gain
  uint16_t adsrRates[4]; // attack, decay, sustain, gain
  uint16_t rateCounter;
  uint8_t adsrState; // 0: attack, 1: decay, 2: sustain, 4: release
  uint16_t sustainLevel;
  bool useGain;
  uint8_t gainMode;
  bool directGain;
  uint16_t gainValue; // for direct gain
  uint16_t gain;
  // keyon/off
  bool keyOn;
  bool keyOff;
  // output
  int16_t sampleOut; // final sample, to be multiplied by channel volume
  int8_t volumeL;
  int8_t volumeR;
  bool echoEnable;
} DspChannel;

/* Samples are made in batches of up to this many: see dsp_flush */
#ifndef DSP_BATCH
#define DSP_BATCH 32
#endif
#define DSP_WATCH_READ 1       /* a voice may read this page of the sound RAM */
#define DSP_WATCH_ECHO_WRITE 2 /* the echo may write it */
#define DSP_WATCH_ECHO_READ 4
#define DSP_WATCH_ECHO_AREA 8  /* some of the echo's buffer, while it writes: stays marked between batches */

struct Dsp {
  uint8_t *apu_ram;
  // the batch: all of this is empty after dsp_flush and not part of a savestate
  uint16_t owed;       // samples not made yet
  uint16_t batch;      // how many may be owed, 0: not known yet, see dsp_plan
  uint8_t nwatched;
  struct { uint16_t start, len, what; } watched[28]; // the bytes, below 64 KB in each: 2 of the echo, 3 of a voice
  uint8_t watch[256];  // DSP_WATCH_* for every page of the sound RAM that has some of them
  uint8_t known[0x80]; // registers written since the reset, whose value is therefore in force
  // mirror ram
  uint8_t ram[0x80];
  // 8 channels
  DspChannel channel[8];
  // overarching
  uint16_t dirPage;
  bool evenCycle;
  bool mute;
  bool reset;
  int8_t masterVolumeL;
  int8_t masterVolumeR;
  // noise
  int16_t noiseSample;
  uint16_t noiseRate;
  uint16_t noiseCounter;
  // echo
  bool echoWrites;
  int8_t echoVolumeL;
  int8_t echoVolumeR;
  int8_t feedbackVolume;
  uint16_t echoBufferAdr;
  uint16_t echoDelay;
  uint16_t echoRemain;
  uint16_t echoBufferIndex;
  uint8_t firBufferIndex;
  int8_t firValues[8];
  int16_t firBufferL[8];
  int16_t firBufferR[8];
  int16_t sampleBuffer[DSP_SAMPLES_MAX * 2];
  uint16_t sampleOffset;
  uint16_t frameSamples; /* DSP_SAMPLES_NTSC or DSP_SAMPLES_PAL */
};

typedef struct DspRegWriteHistory {
  uint32_t count;
  uint8_t addr[256];
  uint8_t val[256];
} DspRegWriteHistory;

Dsp *dsp_init(uint8_t *ram);
void dsp_free(Dsp* dsp);
void dsp_reset(Dsp* dsp);
void dsp_flush(Dsp* dsp);
void dsp_plan(Dsp* dsp);
void dsp_touch(Dsp* dsp, uint16_t adr, int what);

/* The sound chip has reached the time of n more samples */
static inline void dsp_cycles(Dsp* dsp, int n) {
  while (n > 0) {
    if (!dsp->batch) dsp_plan(dsp);
    int m = dsp->batch - dsp->owed;
    if (m > n) m = n;
    dsp->owed += m;
    n -= m;
    if (dsp->owed >= dsp->batch) dsp_flush(dsp);
  }
}
uint8_t dsp_read(Dsp* dsp, uint8_t adr);
void dsp_write(Dsp* dsp, uint8_t adr, uint8_t val);
void dsp_getSamples(Dsp* dsp, int16_t* sampleData, int samplesPerFrame, int numChannels);
void dsp_saveload(Dsp *dsp, SaveLoadFunc *func, void *ctx);

#endif
