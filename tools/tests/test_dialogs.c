// Runs on a PC: every long question and message of the firmware must be seen whole, together with its answers, in every font.
// Built and started by test_dialogs.sh, which collects the texts from the sources. With DUMP=folder it writes pictures as well.
#include "rg_system.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../../components/retro-go/rg_gui.c"

static const struct {const char *title, *text; int answers;} texts[] = {
#include "texts.inc"
};

int main(void)
{
    static uint16_t pixels[320 * 240];
    int failed = 0, checked = 0;
    gui.screen_width = 320;
    gui.screen_height = 240;
    gui.screen_buffer = pixels;
    gui.style.box_background = C_NAVY;
    gui.style.box_header = gui.style.box_border = gui.style.item_message = gui.style.item_standard = C_WHITE;
    gui.style.item_highlight = C_NONE;
    for (int font = 0; font < RG_FONT_MAX; font++)
    {
        for (int i = 0; i < RG_COUNT(texts); i++)
        {
            const rg_gui_option_t options[] = {
                {0, texts[i].text, NULL, RG_DIALOG_FLAG_MESSAGE, NULL},
                {0, "", NULL, RG_DIALOG_FLAG_MESSAGE, NULL},
                {1, texts[i].answers == 2 ? "Yes" : "OK", NULL, RG_DIALOG_FLAG_NORMAL, NULL},
                {0, "No", NULL, RG_DIALOG_FLAG_NORMAL, NULL},
                RG_DIALOG_END,
            };
            const int count = 2 + texts[i].answers;
            rg_gui_use_font(font);
            memset(pixels, 0, sizeof(pixels));
            rg_gui_draw_dialog(texts[i].title, options, count, count - 1);
            bool ok = gui.font_index == font;
            // What was drawn, asked the same way: the smallest font it may go to must have been enough
            while (draw_dialog(texts[i].title, options, count, count - 1, true).height > 240 * 97 / 100)
            {
                if (gui.font_index == RG_FONT_BASIC_16) rg_gui_use_font(RG_FONT_BASIC_12);
                else if (gui.font_index == RG_FONT_DEJAVU_15) rg_gui_use_font(RG_FONT_DEJAVU_12);
                else if (gui.font_index == RG_FONT_VERA_14) rg_gui_use_font(RG_FONT_VERA_11);
                else { ok = false; break; }
            }
            checked++;
            if (gui.font_index != font && ok)
                printf("small %s in font %d is drawn in font %d\n", texts[i].title, font, gui.font_index);
            if (!ok)
                printf("FAIL  %s in font %d: \"%s\"\n", texts[i].title, font, texts[i].text), failed++;
            if (getenv("DUMP"))
            {
                char path[300];
                snprintf(path, sizeof(path), "%s/%d-%02d.ppm", getenv("DUMP"), font, i);
                FILE *fp = fopen(path, "wb");
                fprintf(fp, "P6 320 240 255\n");
                for (int p = 0; p < 320 * 240; p++)
                {
                    const uint16_t c = pixels[p];
                    fputc((c >> 11) << 3, fp), fputc(((c >> 5) & 63) << 2, fp), fputc((c & 31) << 3, fp);
                }
                fclose(fp);
            }
        }
    }
    printf("%d dialogs, %s\n", checked, failed ? "SOME DO NOT FIT" : "ALL FIT");
    exit(failed ? 1 : 0);
}
