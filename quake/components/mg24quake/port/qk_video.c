// Quake's picture through Retro-Go's display. The engine draws the next frame while this one is
// still being sent and waits on displayDmaLineBuffersSent, so the frame cannot go through
// rg_display_submit(): it is sent here in bands, and the counter follows them.
// After esp_graphics.c of recrof/Quake-ESP32S3 (from MG24Quake by Nicola Wrachien).
// GPL-2.0-or-later
#include <rg_system.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "quakedef.h"
#include "graphics.h"
#include "quake_port.h"
#undef printf

#define BAND_LINES      8       // panel lines per transfer
#define STATUS_LINES    (SCREEN_HEIGHT - DRAW_BUFFER_HEIGHT)

displayData_t displayData;
static TaskHandle_t videoTask;
static uint16_t *band;
static uint8_t *statusBar;      // the engine reuses the memory of the status bar once it is sent
static uint16_t blackPalette[256];

static inline const uint8_t *sourceLine(int y)
{
    return y < DRAW_BUFFER_HEIGHT ? &displayData.displayFrameBuffer[0][y * SCREEN_WIDTH]
                                  : statusBar + (y - DRAW_BUFFER_HEIGHT) * SCREEN_WIDTH;
}

static void video_task(void *arg)
{
    int lastTop = -1;
    while (1)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        // Full: 320x200 on all 240 lines, the 4:3 picture Quake was drawn for. Otherwise line for line.
        const int outTotal = rg_display_get_scaling() == RG_DISPLAY_SCALING_FULL ? LCD_HEIGHT : SCREEN_HEIGHT;
        const int top = (LCD_HEIGHT - outTotal) / 2;
        const bool all = displayData.updateAll || top != lastTop;
        const int outLines = all ? outTotal : (DRAW_BUFFER_HEIGHT * outTotal + SCREEN_HEIGHT - 1) / SCREEN_HEIGHT;
        const uint16_t *palette = (const uint16_t *)displayData.pPalette;

        if (top != lastTop && top > 0)
        {
            rg_display_clear_rect(0, 0, LCD_WIDTH, top, C_BLACK);
            rg_display_clear_rect(0, top + outTotal, LCD_WIDTH, top, C_BLACK);
        }
        lastTop = top;
        if (displayData.updateAll)
            memcpy(statusBar, aux_buffer, STATUS_LINES * SCREEN_WIDTH);

        for (int y = 0; y < outLines; y += BAND_LINES)
        {
            int lines = RG_MIN(BAND_LINES, outLines - y);
            int source = 0;
            uint16_t *dest = band;
            for (int i = 0; i < lines; i++)
            {
                source = (y + i) * SCREEN_HEIGHT / outTotal;
                const uint32_t *src = (const uint32_t *)sourceLine(source);
                for (int x = 0; x < SCREEN_WIDTH / 4; x++)
                {
                    uint32_t p = *src++;
                    *dest++ = palette[p & 0xFF];
                    *dest++ = palette[(p >> 8) & 0xFF];
                    *dest++ = palette[(p >> 16) & 0xFF];
                    *dest++ = palette[p >> 24];
                }
            }
            // these source lines are free to be drawn over now
            displayData.displayDmaLineBuffersSent = (source + 1) / (PIXELS_PER_DMA_LINE / SCREEN_WIDTH);
            rg_display_write_rect(0, top + y, SCREEN_WIDTH, lines, 0, band,
                                  RG_DISPLAY_WRITE_NOSYNC | RG_DISPLAY_WRITE_NOSWAP);
        }
        displayData.displayDmaLineBuffersSent = NUMBER_OF_DMA_LINES + 1;
        displayData.dmaBusy = 0;
    }
}

void qk_video_init(void)
{
#ifdef QK_SELFTEST
    extern void qk_selftest_kit_memory(void);
    qk_selftest_kit_memory();
#endif
    band = rg_alloc(SCREEN_WIDTH * BAND_LINES * 2, MEM_FAST);
    statusBar = rg_alloc(SCREEN_WIDTH * STATUS_LINES, MEM_SLOW);
    memset(&displayData, 0, sizeof(displayData));
    displayData.pPalette = blackPalette;
    displayData.displayDmaLineBuffersSent = NUMBER_OF_DMA_LINES + 1;
    // Core 1, like Retro-Go's own display task, which stays idle in this app
    if (xTaskCreatePinnedToCore(video_task, "qk_video", 3072, NULL, RG_TASK_PRIORITY_6, &videoTask, 1) != pdPASS)
        RG_PANIC("No memory for the display task");
}

void startDisplayRefresh(uint8_t bufferNumber, int updateAll)
{
    qk_video_wait();
    displayData.updateAll = updateAll;
    displayData.displayDmaLineBuffersSent = 0;
    displayData.dmaBusy = 1;
    xTaskNotifyGive(videoTask);
}

void qk_video_wait(void)
{
    while (displayData.dmaBusy)
        continue;
}

const uint16_t *qk_video_palette(void)
{
    return (const uint16_t *)displayData.pPalette;
}

void qk_video_copy(uint8_t *dest)
{
    qk_video_wait();
    for (int y = 0; y < SCREEN_HEIGHT; y++)
        memcpy(dest + y * SCREEN_WIDTH, sourceLine(y), SCREEN_WIDTH);
}

void qk_video_redraw(void)
{
    qk_video_wait();
    // all lines, with the status bar from its copy
    memcpy(aux_buffer, statusBar, STATUS_LINES * SCREEN_WIDTH);
    startDisplayRefresh(0, 1);
    qk_video_wait();
}
