/*
 *  esp32_platform.h - what the Frodo core needs from the machine it runs on
 *
 *  Implemented by the Retro-Go app (prboom-go/components/c64) and by the PC test (tools/tests/c64).
 */

#ifndef ESP32_PLATFORM_H
#define ESP32_PLATFORM_H

#include <cstddef>
#include <cstdint>
#include <string>

void * ESP32_AllocFast(size_t size);	// internal RAM if there is any left, released with free()
void * ESP32_AllocSlow(size_t size);	// PSRAM

// Processor clocks, for finding out where the time goes
#ifdef ESP_PLATFORM
#include <esp_cpu.h>
static inline uint32_t FrodoClock() { return esp_cpu_get_cycle_count(); }
#else
static inline uint32_t FrodoClock() { return 0; }
#endif

uint32_t FrodoCRC32(const uint8_t * data, size_t size);
// The part of the VIC's picture that is shown: 40 columns, 25 lines, some border. The rest is not written.
constexpr int VIEW_X = 32, VIEW_Y = 16, VIEW_W = 320, VIEW_H = 240;

uint8_t * FrodoFrameBuffer();			// where the VIC draws the next frame (DISPLAY_X * DISPLAY_Y, colour numbers)
void FrodoNotify(const std::string & text);
void FrodoDriveLED(int state);			// DRVLED_* of drive 8
void FrodoPollInput(uint8_t & joystick1, uint8_t & joystick2, uint8_t * key_matrix, uint8_t * rev_matrix);

extern std::string ESP32_AutoStartFile;	// file name for LOAD"name",8,1 at autostart (empty = "*")

#endif // ndef ESP32_PLATFORM_H
