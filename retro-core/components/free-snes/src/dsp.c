
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "dsp.h"
#include "apu.h"
#include "snes_gnw_alloc.h"

#define MY_CHANGES 1


static const int rateValues[32] = {
  0, 2048, 1536, 1280, 1024, 768, 640, 512,
  384, 320, 256, 192, 160, 128, 96, 80,
  64, 48, 40, 32, 24, 20, 16, 12,
  10, 8, 6, 5, 4, 3, 2, 1
};

static void dsp_handleGain(Dsp* dsp, int ch);
static void dsp_decodeBrr(Dsp* dsp, int ch);
static void dsp_echoArea(Dsp* dsp);

Dsp* dsp_init(uint8_t *ram) {
  Dsp* dsp = snes_zalloc(sizeof(Dsp));
  if (!dsp) return NULL;
  dsp->apu_ram = ram;
  return dsp;
}

void dsp_free(Dsp* dsp) {
  snes_zfree(dsp);
}

void dsp_reset(Dsp* dsp) {
  dsp_flush(dsp);
  memset(dsp->known, 0, sizeof(dsp->known));
  memset(dsp->ram, 0, sizeof(dsp->ram));
  dsp->ram[0x7c] = 0xff; // set ENDx
  for(int i = 0; i < 8; i++) {
    dsp->channel[i].pitch = 0;
    dsp->channel[i].pitchCounter = 0;
    dsp->channel[i].pitchModulation = false;
    memset(dsp->channel[i].decodeBuffer, 0, sizeof(dsp->channel[i].decodeBuffer));
    dsp->channel[i].srcn = 0;
    dsp->channel[i].decodeOffset = 0;
    dsp->channel[i].previousFlags = 0;
    dsp->channel[i].old = 0;
    dsp->channel[i].older = 0;
    dsp->channel[i].useNoise = false;
    memset(dsp->channel[i].adsrRates, 0, sizeof(dsp->channel[i].adsrRates));
    dsp->channel[i].rateCounter = 0;
    dsp->channel[i].adsrState = 0;
    dsp->channel[i].sustainLevel = 0;
    dsp->channel[i].useGain = false;
    dsp->channel[i].gainMode = 0;
    dsp->channel[i].directGain = false;
    dsp->channel[i].gainValue = 0;
    dsp->channel[i].gain = 0;
    dsp->channel[i].keyOn = false;
    dsp->channel[i].keyOff = false;
    dsp->channel[i].sampleOut = 0;
    dsp->channel[i].volumeL = 0;
    dsp->channel[i].volumeR = 0;
    dsp->channel[i].echoEnable = false;
  }
  dsp->dirPage = 0;
  dsp->evenCycle = false;
  dsp->mute = true;
  dsp->reset = true;
  dsp->masterVolumeL = 0;
  dsp->masterVolumeR = 0;
  dsp->noiseSample = -0x4000;
  dsp->noiseRate = 0;
  dsp->noiseCounter = 0;
  dsp->echoWrites = false;
  dsp->echoVolumeL = 0;
  dsp->echoVolumeR = 0;
  dsp->feedbackVolume = 0;
  dsp->echoBufferAdr = 0;
  dsp->echoDelay = 1;
  dsp->echoRemain = 1;
  dsp->echoBufferIndex = 0;
  dsp->firBufferIndex = 0;
  memset(dsp->firValues, 0, sizeof(dsp->firValues));
  memset(dsp->firBufferL, 0, sizeof(dsp->firBufferL));
  memset(dsp->firBufferR, 0, sizeof(dsp->firBufferR));
  memset(dsp->sampleBuffer, 0, sizeof(dsp->sampleBuffer));
  dsp->sampleOffset = 0;
  dsp->frameSamples = DSP_SAMPLES_NTSC;
  dsp_echoArea(dsp);
}

uint8_t saved_padding[2];
#define DSP_SAVED (offsetof(Dsp, frameSamples) + sizeof(uint16_t) - offsetof(Dsp, ram))

void dsp_saveload(Dsp *dsp, SaveLoadFunc *func, void *ctx) {
  dsp_flush(dsp);
  SAVED_BYTES(DSP_SAVED, 3448);
  func(ctx, &dsp->ram, DSP_SAVED);
  func(ctx, saved_padding, sizeof(saved_padding)); /* 1.0.20 wrote two bytes of the struct's padding here */
  memset(dsp->known, 0, sizeof(dsp->known));
  dsp_echoArea(dsp);
}

/* LAFVIN kit: SAMPLES IN BATCHES. The chip makes a sample every 32 clocks of the
 * sound processor, eight voices and the echo each time. Here the samples are owed
 * (dsp_cycles) and made voice by voice when 32 have come together, or before
 * something would be different by then:
 *  - a register is read or written: dsp_read and dsp_write flush first;
 *  - the sound processor writes into the sound RAM where a voice or the echo may
 *    read during the batch, or reads or writes where the echo may write. dsp_plan
 *    marks those pages, and apu_cpuRead and apu_cpuWrite look at the marks;
 *  - the samples are fetched, or the state is saved.
 * Within a batch the voices read the sound RAM before the echo writes it. If both
 * are after the same page, the batch is one sample long, as on the chip.
 * So the result is the same as with one sample at a time. tools/tests/snes/dsp.c
 * compares the two. */
static inline int clamp16(int v) {
  return v < -0x8000 ? -0x8000 : (v > 0x7fff ? 0x7fff : v);
}

static void dsp_watch(Dsp* dsp, uint16_t adr, int len, int what) {
  int i = dsp->nwatched++;
  dsp->watched[i].start = adr;
  dsp->watched[i].len = len;
  dsp->watched[i].what = what;
  for (int page = adr >> 8; page <= (adr + len - 1) >> 8; page++)
    dsp->watch[page & 0xff] |= what;
}

void dsp_plan(Dsp* dsp) {
  const int echo = dsp->echoWrites ? DSP_WATCH_ECHO_READ | DSP_WATCH_ECHO_WRITE : DSP_WATCH_ECHO_READ;
  int here = dsp->echoRemain ? dsp->echoRemain : DSP_BATCH, again = dsp->echoDelay;
  if (here > DSP_BATCH) here = DSP_BATCH;
  if (again > DSP_BATCH) again = DSP_BATCH;
  dsp->nwatched = 0;
  dsp->batch = DSP_BATCH;
  dsp_watch(dsp, dsp->echoBufferAdr + dsp->echoBufferIndex * 4, here * 4, echo);
  if (here < DSP_BATCH)
    dsp_watch(dsp, dsp->echoBufferAdr, again * 4, echo);
  for (int i = 0; i < 8; i++) {
    const DspChannel* c = &dsp->channel[i];
    if (c->gain == 0 && c->adsrState == 4 && !dsp->reset)
      continue; /* silent until a register is written */
    uint32_t pitch = i > 0 && c->pitchModulation ? 0x3fff : c->pitch;
    int len = ((c->pitchCounter + pitch * DSP_BATCH) >> 16) * 9;
    if (!len)
      continue;
    uint16_t entry = dsp->dirPage + 4 * c->srcn + 2;
    dsp_watch(dsp, c->decodeOffset, len, DSP_WATCH_READ);
    dsp_watch(dsp, entry, 2, DSP_WATCH_READ);
    dsp_watch(dsp, dsp->apu_ram[entry] | dsp->apu_ram[(entry + 1) & 0xffff] << 8, len, DSP_WATCH_READ);
  }
  if (dsp->echoWrites) {
    for (int i = 0; i < dsp->nwatched; i++) {
      for (int page = dsp->watched[i].start >> 8; page <= (dsp->watched[i].start + dsp->watched[i].len - 1) >> 8; page++) {
        int w = dsp->watch[page & 0xff];
        if ((w & DSP_WATCH_READ) && (w & DSP_WATCH_ECHO_WRITE))
          dsp->batch = 1;
      }
    }
  }
}

/* Where the echo writes or will write, until one of its registers changes */
static void dsp_echoArea(Dsp* dsp) {
  int len = dsp->echoRemain ? dsp->echoBufferIndex + dsp->echoRemain : 0x4000;
  if (len < dsp->echoDelay) len = dsp->echoDelay;
  if (len > 0x4000) len = 0x4000;
  for (int page = 0; page < 256; page++)
    dsp->watch[page] &= ~DSP_WATCH_ECHO_AREA;
  for (int i = 0; dsp->echoWrites && i <= (len * 4 - 1) >> 8; i++)
    dsp->watch[(dsp->echoBufferAdr + i * 256) >> 8 & 0xff] |= DSP_WATCH_ECHO_AREA;
}

/* The sound processor writes (what: all) or reads (what: DSP_WATCH_ECHO_WRITE) in a marked page */
void dsp_touch(Dsp* dsp, uint16_t adr, int what) {
  for (int i = 0; i < dsp->nwatched; i++) {
    if ((uint16_t)(adr - dsp->watched[i].start) < dsp->watched[i].len && (dsp->watched[i].what & what)) {
      dsp_flush(dsp);
      return;
    }
  }
}

static void dsp_noise(Dsp* dsp, int n, int16_t* noise) {
  for (int t = 0; t < n; t++) {
    noise[t] = dsp->noiseSample;
    if (dsp->noiseRate != 0 && ++dsp->noiseCounter >= dsp->noiseRate) {
      int bit = (dsp->noiseSample & 1) ^ ((dsp->noiseSample >> 1) & 1);
      dsp->noiseSample = ((dsp->noiseSample >> 1) & 0x3fff) | (bit << 14);
      dsp->noiseSample = ((int16_t) ((dsp->noiseSample & 0x7fff) << 1)) >> 1;
      dsp->noiseCounter = 0;
    }
  }
}

/* n samples of a voice. before: the voice before it, if that one changes this one's
 * pitch. Returns false for a voice that is silent all the time: out is not filled. */
static bool dsp_voice(Dsp* dsp, int ch, int n, const int16_t* before, const int16_t* noise, int16_t* out) {
  DspChannel* c = &dsp->channel[ch];
  uint32_t counter = c->pitchCounter;
  uint32_t pitch = c->pitch;
  uint32_t gain = c->gain;
  int state = c->adsrState;
  if (gain == 0 && state == 4 && !dsp->reset && !before) {
    c->pitchCounter = counter + pitch * n;
    c->sampleOut = 0;
    return false;
  }
  if (!c->useNoise)
    noise = NULL;
  const bool useGain = c->useGain;
  const bool direct = useGain && c->directGain;
  uint32_t rateCounter = c->rateCounter;
  uint32_t rate = state == 4 ? 0 : c->adsrRates[useGain ? 3 : state];
  bool heard = false;
  int sample = 0;
  for (int t = 0; t < n; t++) {
    if (before) {
      int factor = (before[t] >> 4) + 0x400;
      pitch = (uint16_t)((c->pitch * factor) >> 10);
      if (pitch > 0x3fff) pitch = 0x3fff;
    }
    /* A voice in release that has reached 0 only counts on */
    if (gain == 0 && state == 4 && !dsp->reset) {
      counter = (counter + pitch) & 0xffff;
      out[t] = sample = 0;
      continue;
    }
    counter += pitch;
    if (counter > 0xffff) {
      counter &= 0xffff;
      c->gain = gain, c->adsrState = state;
      dsp_decodeBrr(dsp, ch);
      gain = c->gain, state = c->adsrState;
    }
    if (noise) {
      sample = noise[t];
    } else {
      /* 2-point linear instead of the chip's 4-point Gaussian */
      const int16_t* p = &c->decodeBuffer[(counter >> 12) + 2];
      sample = (int16_t)(p[0] + (((p[1] - p[0]) * (int)((counter >> 4) & 0xff)) >> 8));
    }
    if (dsp->reset) {
      state = 4;
      gain = 0;
    }
    if (state == 4) {
      gain = gain > 8 ? gain - 8 : 0;
    } else if (direct) {
      gain = c->gainValue;
    } else if (rate != 0 && ++rateCounter >= rate) {
      rateCounter = 0;
      c->gain = gain, c->adsrState = state;
      dsp_handleGain(dsp, ch);
      gain = c->gain;
      if (state != c->adsrState) {
        state = c->adsrState;
        rate = c->adsrRates[useGain ? 3 : state];
      }
    }
    sample = (sample * (int)gain) >> 11;
    out[t] = sample;
    dsp->ram[(ch << 4) | 8] = gain >> 4;
    dsp->ram[(ch << 4) | 9] = sample >> 7;
    heard = true;
  }
  c->pitchCounter = counter;
  c->gain = gain;
  c->adsrState = state;
  c->rateCounter = rateCounter;
  c->sampleOut = sample;
  return heard;
}

static void dsp_echo(Dsp* dsp, int n, int* totalL, int* totalR, const int* inputL, const int* inputR) {
  /* If echo cannot affect this output or ARAM, the FIR sum and the feedback mix are
   * dead work. Loading the current delay-line values and advancing both indexes
   * preserves the exact history for a later enable. */
  const bool idle = !dsp->echoWrites && dsp->echoVolumeL == 0 && dsp->echoVolumeR == 0;
  uint8_t* ram = dsp->apu_ram;
  int index = dsp->firBufferIndex;
  for (int t = 0; t < n; t++) {
    uint16_t adr = dsp->echoBufferAdr + dsp->echoBufferIndex * 4;
    dsp->firBufferL[index] = (int16_t)(ram[adr] + (ram[(adr + 1) & 0xffff] << 8)) >> 1;
    dsp->firBufferR[index] = (int16_t)(ram[(adr + 2) & 0xffff] + (ram[(adr + 3) & 0xffff] << 8)) >> 1;
    if (!idle) {
      int sumL = 0, sumR = 0;
      for (int i = 0; i < 7; i++) {
        int fir = dsp->firValues[i];
        if (!fir) continue;
        sumL += (dsp->firBufferL[(index + i + 1) & 0x7] * fir) >> 6;
        sumR += (dsp->firBufferR[(index + i + 1) & 0x7] * fir) >> 6;
      }
      /* the first seven wrap at 16 bits, the last addition is clamped */
      sumL = clamp16((int16_t)sumL + ((dsp->firBufferL[index] * dsp->firValues[7]) >> 6));
      sumR = clamp16((int16_t)sumR + ((dsp->firBufferR[index] * dsp->firValues[7]) >> 6));
      totalL[t] = clamp16(totalL[t] + ((sumL * dsp->echoVolumeL) >> 7));
      totalR[t] = clamp16(totalR[t] + ((sumR * dsp->echoVolumeR) >> 7));
      if (dsp->echoWrites) {
        int inL = clamp16(inputL[t] + ((sumL * dsp->feedbackVolume) >> 7)) & 0xfffe;
        int inR = clamp16(inputR[t] + ((sumR * dsp->feedbackVolume) >> 7)) & 0xfffe;
        ram[adr] = inL & 0xff;
        ram[(adr + 1) & 0xffff] = inL >> 8;
        ram[(adr + 2) & 0xffff] = inR & 0xff;
        ram[(adr + 3) & 0xffff] = inR >> 8;
      }
    }
    index = (index + 1) & 7;
    dsp->echoBufferIndex++;
    if (--dsp->echoRemain == 0) {
      dsp->echoRemain = dsp->echoDelay;
      dsp->echoBufferIndex = 0;
    }
  }
  dsp->firBufferIndex = index;
}

void dsp_flush(Dsp* dsp) {
  const int n = dsp->owed;
  /* The marks go too: what they say depends on the registers and on where the voices are */
  if (dsp->batch) {
    for (int i = 0; i < dsp->nwatched; i++) {
      for (int page = dsp->watched[i].start >> 8; page <= (dsp->watched[i].start + dsp->watched[i].len - 1) >> 8; page++)
        dsp->watch[page & 0xff] &= DSP_WATCH_ECHO_AREA;
    }
    dsp->batch = 0;
  }
  if (!n)
    return;
  dsp->owed = 0;

  /* static: the sound helper's stack is small, and only one core is in here at a time */
  static int16_t voices[2][DSP_BATCH], noise[DSP_BATCH];
  static int totalL[DSP_BATCH], totalR[DSP_BATCH], echoL[DSP_BATCH], echoR[DSP_BATCH];
  memset(totalL, 0, n * sizeof(int));
  memset(totalR, 0, n * sizeof(int));
  memset(echoL, 0, n * sizeof(int));
  memset(echoR, 0, n * sizeof(int));
  dsp_noise(dsp, n, noise);

  for (int i = 0; i < 8; i++) {
    int16_t* out = voices[i & 1];
    const int16_t* before = i > 0 && dsp->channel[i].pitchModulation ? voices[~i & 1] : NULL;
    if (!dsp_voice(dsp, i, n, before, noise, out)) {
      if (i < 7 && dsp->channel[i + 1].pitchModulation)
        memset(out, 0, n * sizeof(int16_t));
      continue;
    }
    const int volumeL = dsp->channel[i].volumeL, volumeR = dsp->channel[i].volumeR;
    if (dsp->channel[i].echoEnable && dsp->echoWrites) {
      for (int t = 0; t < n; t++) {
        int l = (out[t] * volumeL) >> 6, r = (out[t] * volumeR) >> 6;
        totalL[t] = clamp16(totalL[t] + l);
        totalR[t] = clamp16(totalR[t] + r);
        echoL[t] = clamp16(echoL[t] + l);
        echoR[t] = clamp16(echoR[t] + r);
      }
    } else {
      for (int t = 0; t < n; t++) {
        totalL[t] = clamp16(totalL[t] + ((out[t] * volumeL) >> 6));
        totalR[t] = clamp16(totalR[t] + ((out[t] * volumeR) >> 6));
      }
    }
  }
  for (int t = 0; t < n; t++) {
    totalL[t] = clamp16((totalL[t] * dsp->masterVolumeL) >> 7);
    totalR[t] = clamp16((totalR[t] * dsp->masterVolumeR) >> 7);
  }
  dsp_echo(dsp, n, totalL, totalR, echoL, echoR);

  // samples past the current frame (NTSC 534, PAL 640) are dropped
  int16_t* to = &dsp->sampleBuffer[dsp->sampleOffset * 2];
  for (int t = 0; t < n && dsp->sampleOffset < dsp->frameSamples; t++) {
    *to++ = dsp->mute ? 0 : totalL[t];
    *to++ = dsp->mute ? 0 : totalR[t];
    dsp->sampleOffset++;
  }
  dsp->evenCycle ^= n & 1;
}

/* A voice that is not in release follows GAIN or ADSR by what ADSR1 says now, not
 * by what it said at key-on: drivers fade a playing voice by switching to GAIN
 * (Super Bomberman 2 waits for that fade). The ADSR phase goes on underneath. */
static void dsp_handleGain(Dsp* dsp, int ch) {
  const int phase = dsp->channel[ch].adsrState;
  switch(phase != 4 && dsp->channel[ch].useGain ? 3 : phase) {
    case 0: { // attack
      uint16_t rate = dsp->channel[ch].adsrRates[dsp->channel[ch].adsrState];
      dsp->channel[ch].gain += rate == 1 ? 1024 : 32;
      if(dsp->channel[ch].gain >= 0x7e0) dsp->channel[ch].adsrState = 1;
      if(dsp->channel[ch].gain > 0x7ff) dsp->channel[ch].gain = 0x7ff;
      break;
    }
    case 1: { // decay
      dsp->channel[ch].gain -= ((dsp->channel[ch].gain - 1) >> 8) + 1;
      if(dsp->channel[ch].gain < dsp->channel[ch].sustainLevel) dsp->channel[ch].adsrState = 2;
      break;
    }
    case 2: { // sustain
      dsp->channel[ch].gain -= ((dsp->channel[ch].gain - 1) >> 8) + 1;
      break;
    }
    case 3: { // gain
      switch(dsp->channel[ch].gainMode) {
        case 0: { // linear decrease
          dsp->channel[ch].gain -= 32;
          // decreasing below 0 will underflow to above 0x7ff
          if(dsp->channel[ch].gain > 0x7ff) dsp->channel[ch].gain = 0;
          break;
        }
        case 1: { // exponential decrease
          dsp->channel[ch].gain -= ((dsp->channel[ch].gain - 1) >> 8) + 1;
          break;
        }
        case 2: { // linear increase
          dsp->channel[ch].gain += 32;
          if(dsp->channel[ch].gain > 0x7ff) dsp->channel[ch].gain = 0x7ff;
          break;
        }
        case 3: { // bent increase
          dsp->channel[ch].gain += dsp->channel[ch].gain < 0x600 ? 32 : 8;
          if(dsp->channel[ch].gain > 0x7ff) dsp->channel[ch].gain = 0x7ff;
          break;
        }
      }
      if(phase == 0 && dsp->channel[ch].gain == 0x7ff) dsp->channel[ch].adsrState = 1;
      if(phase == 1 && dsp->channel[ch].gain < dsp->channel[ch].sustainLevel) dsp->channel[ch].adsrState = 2;
      break;
    }
    case 4: { // release
      dsp->channel[ch].gain -= 8;
      // decreasing below 0 will underflow to above 0x7ff
      if(dsp->channel[ch].gain > 0x7ff) dsp->channel[ch].gain = 0;
      break;
    }
  }
}

static void dsp_decodeBrr(Dsp* dsp, int ch) {
  // copy last 3 samples (16-18) to first 3 for interpolation
  dsp->channel[ch].decodeBuffer[0] = dsp->channel[ch].decodeBuffer[16];
  dsp->channel[ch].decodeBuffer[1] = dsp->channel[ch].decodeBuffer[17];
  dsp->channel[ch].decodeBuffer[2] = dsp->channel[ch].decodeBuffer[18];
  // handle flags from previous block
  if(dsp->channel[ch].previousFlags == 1 || dsp->channel[ch].previousFlags == 3) {
    // loop sample
    uint16_t samplePointer = dsp->dirPage + 4 * dsp->channel[ch].srcn;
    dsp->channel[ch].decodeOffset = dsp->apu_ram[(samplePointer + 2) & 0xffff];
    dsp->channel[ch].decodeOffset |= (dsp->apu_ram[(samplePointer + 3) & 0xffff]) << 8;
    if(dsp->channel[ch].previousFlags == 1) {
      // also release and clear gain
      dsp->channel[ch].adsrState = 4;
      dsp->channel[ch].gain = 0;
    }
    dsp->ram[0x7c] |= 1 << ch; // set ENDx
  }
  uint8_t header = dsp->apu_ram[dsp->channel[ch].decodeOffset++];
  int shift = header >> 4;
  int filter = (header & 0xc) >> 2;
  dsp->channel[ch].previousFlags = header & 0x3;
  uint8_t curByte = 0;
  int old = dsp->channel[ch].old;
  int older = dsp->channel[ch].older;
  for(int i = 0; i < 16; i++) {
    int s = 0;
    if(i & 1) {
      s = curByte & 0xf;
    } else {
      curByte = dsp->apu_ram[dsp->channel[ch].decodeOffset++];
      s = curByte >> 4;
    }
    if(s > 7) s -= 16;
    if(shift <= 0xc) {
      s = (s << shift) >> 1;
    } else {
      s = (s >> 3) << 12;
    }
    switch(filter) {
      case 1: s += old + (-old >> 4); break;
      case 2: s += 2 * old + ((3 * -old) >> 5) - older + (older >> 4); break;
      case 3: s += 2 * old + ((13 * -old) >> 6) - older + ((3 * older) >> 4); break;
    }
    s = s < -0x8000 ? -0x8000 : (s > 0x7fff ? 0x7fff : s); // clamp 16-bit
    s = ((int16_t) ((s & 0x7fff) << 1)) >> 1; // clip 15-bit
    older = old;
    old = s;
    dsp->channel[ch].decodeBuffer[i + 3] = s;
  }
  dsp->channel[ch].older = older;
  dsp->channel[ch].old = old;
}

uint8_t dsp_read(Dsp* dsp, uint8_t adr) {
  dsp_flush(dsp);
  return dsp->ram[adr];
}

void dsp_write(Dsp* dsp, uint8_t adr, uint8_t val) {
  /* Sound programs write many registers again and again with the same value. Only key on
   * and off and the voices' own values (ENVX, OUTX, ENDX) do something then. */
  if (dsp->known[adr] && dsp->ram[adr] == val && adr != 0x4c && adr != 0x5c && adr != 0x7c && (adr & 0xe) != 8)
    return;
  /* And they write 0 to key on and off after each use, which starts and ends nothing */
  if (val == 0 && (adr == 0x4c || adr == 0x5c)) {
    for (int i = 0; adr == 0x5c && i < 8; i++)
      dsp->channel[i].keyOff = false;
    dsp->ram[adr] = 0;
    return;
  }
  dsp_flush(dsp);
  dsp->known[adr] = 1;
  int ch = adr >> 4;
  switch(adr) {
    case 0x00: case 0x10: case 0x20: case 0x30: case 0x40: case 0x50: case 0x60: case 0x70: {
      dsp->channel[ch].volumeL = val;
      break;
    }
    case 0x01: case 0x11: case 0x21: case 0x31: case 0x41: case 0x51: case 0x61: case 0x71: {
      dsp->channel[ch].volumeR = val;
      break;
    }
    case 0x02: case 0x12: case 0x22: case 0x32: case 0x42: case 0x52: case 0x62: case 0x72: {
      dsp->channel[ch].pitch = (dsp->channel[ch].pitch & 0x3f00) | val;
      break;
    }
    case 0x03: case 0x13: case 0x23: case 0x33: case 0x43: case 0x53: case 0x63: case 0x73: {
      dsp->channel[ch].pitch = ((dsp->channel[ch].pitch & 0x00ff) | (val << 8)) & 0x3fff;
      break;
    }
    case 0x04: case 0x14: case 0x24: case 0x34: case 0x44: case 0x54: case 0x64: case 0x74: {
      dsp->channel[ch].srcn = val;
      break;
    }
    case 0x05: case 0x15: case 0x25: case 0x35: case 0x45: case 0x55: case 0x65: case 0x75: {
      dsp->channel[ch].adsrRates[0] = rateValues[(val & 0xf) * 2 + 1];
      dsp->channel[ch].adsrRates[1] = rateValues[((val & 0x70) >> 4) * 2 + 16];
      dsp->channel[ch].useGain = (val & 0x80) == 0;
      break;
    }
    case 0x06: case 0x16: case 0x26: case 0x36: case 0x46: case 0x56: case 0x66: case 0x76: {
      dsp->channel[ch].adsrRates[2] = rateValues[val & 0x1f];
      dsp->channel[ch].sustainLevel = (((val & 0xe0) >> 5) + 1) * 0x100;
      break;
    }
    case 0x07: case 0x17: case 0x27: case 0x37: case 0x47: case 0x57: case 0x67: case 0x77: {
      dsp->channel[ch].directGain = (val & 0x80) == 0;
      if(val & 0x80) {
        dsp->channel[ch].gainMode = (val & 0x60) >> 5;
        dsp->channel[ch].adsrRates[3] = rateValues[val & 0x1f];
      } else {
        dsp->channel[ch].gainValue = (val & 0x7f) * 16;
      }
      break;
    }
    case 0x0c: {
      dsp->masterVolumeL = val;
      break;
    }
    case 0x1c: {
      dsp->masterVolumeR = val;
      break;
    }
    case 0x2c: {
      dsp->echoVolumeL = val;
      break;
    }
    case 0x3c: {
      dsp->echoVolumeR = val;
      break;
    }
    case 0x4c: {
      for(int ch = 0; ch < 8; ch++) {
        dsp->channel[ch].keyOn = val & (1 << ch);
        if (dsp->channel[ch].keyOn) {
          dsp->channel[ch].keyOn = false;
          // restart current sample
          dsp->channel[ch].previousFlags = 0;
          uint16_t samplePointer = dsp->dirPage + 4 * dsp->channel[ch].srcn;
          dsp->channel[ch].decodeOffset = dsp->apu_ram[samplePointer];
          dsp->channel[ch].decodeOffset |= dsp->apu_ram[(samplePointer + 1) & 0xffff] << 8;
          memset(dsp->channel[ch].decodeBuffer, 0, sizeof(dsp->channel[ch].decodeBuffer));
          dsp->channel[ch].gain = 0;
          dsp->channel[ch].adsrState = 0;
          dsp->ram[0x7c] &= ~(1 << ch); // key-on clears this voice's ENDx (dinkc64 b6f5839)
        }
      }
      break;
    }
    case 0x5c: {
      for(int ch = 0; ch < 8; ch++) {
        dsp->channel[ch].keyOff = val & (1 << ch);
        if (dsp->channel[ch].keyOff) {
          // go to release
          dsp->channel[ch].adsrState = 4;
        }
      }
      break;
    }
    case 0x6c: {
      dsp->reset = val & 0x80;
      dsp->mute = val & 0x40;
      dsp->echoWrites = (val & 0x20) == 0;
      dsp->noiseRate = rateValues[val & 0x1f];
      break;
    }
    case 0x7c: {
      val = 0; // any write clears ENDx
      break;
    }
    case 0x0d: {
      dsp->feedbackVolume = val;
      break;
    }
    case 0x2d: {
      for(int i = 0; i < 8; i++) {
        dsp->channel[i].pitchModulation = val & (1 << i);
      }
      break;
    }
    case 0x3d: {
      for(int i = 0; i < 8; i++) {
        dsp->channel[i].useNoise = val & (1 << i);
      }
      break;
    }
    case 0x4d: {
      for(int i = 0; i < 8; i++) {
        dsp->channel[i].echoEnable = val & (1 << i);
      }
      break;
    }
    case 0x5d: {
      dsp->dirPage = val << 8;
      break;
    }
    case 0x6d: {
      dsp->echoBufferAdr = val << 8;
      break;
    }
    case 0x7d: {
      dsp->echoDelay = (val & 0xf) * 512; // 2048-byte steps, stereo sample is 4 bytes
      if(dsp->echoDelay == 0) dsp->echoDelay = 1;
      break;
    }
    case 0x0f: case 0x1f: case 0x2f: case 0x3f: case 0x4f: case 0x5f: case 0x6f: case 0x7f: {
      dsp->firValues[ch] = val;
      break;
    }
  }
  dsp->ram[adr] = val;
  if (adr == 0x6c || adr == 0x6d || adr == 0x7d)
    dsp_echoArea(dsp);
}

void dsp_getSamples(Dsp* dsp, int16_t* sampleData, int samplesPerFrame, int numChannels) {
  dsp_flush(dsp);
  const int src = dsp->frameSamples ? dsp->frameSamples : DSP_SAMPLES_NTSC;
  // resample from native DSP samples/frame (534 NTSC / 640 PAL) to wanted value
  double adder = (double)src / samplesPerFrame;
  double location = 0.0;
  if (numChannels == 1) {
    // The Game & Watch's SAI is mono. Downmix rather than writing two samples per
    // frame into a buffer that only has room for one — which is what a stereo
    // write into a mono buffer does, and it runs off the end of it.
    //
    // And average the samples we pass over instead of picking one and dropping the
    // rest. The DSP runs at 32 kHz and the SAI at 16, so point-sampling folds
    // everything above 8 kHz back down into the audible band — which is heard as a
    // buzz on bright material (the title theme) and on nothing else. Averaging the
    // source samples that fall in each output sample is a one-pole-cheap box filter
    // and it is the difference between "aliased" and "clean" here.
    for(int i = 0; i < samplesPerFrame; i++) {
      int start = (int)location;
      location += adder;
      int end = (int)location;
      if (end <= start) end = start + 1;
      if (end > src) end = src;

      int32_t sum = 0;
      for (int s = start; s < end; s++)
        sum += dsp->sampleBuffer[s * 2] + dsp->sampleBuffer[s * 2 + 1];

      sampleData[i] = (int16_t)(sum / (2 * (end - start)));
    }
  } else {
    for(int i = 0; i < samplesPerFrame; i++) {
      sampleData[i * 2] = dsp->sampleBuffer[((int) location) * 2];
      sampleData[i * 2 + 1] = dsp->sampleBuffer[((int) location) * 2 + 1];
      location += adder;
    }
  }
  dsp->sampleOffset = 0;
}
