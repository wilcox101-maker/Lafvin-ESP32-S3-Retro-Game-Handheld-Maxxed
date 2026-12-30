// Host test for launcher/main/picture.c: loads a picture as the launcher does and writes what the screen would show.
//   L=components/retro-go/libs
//   cc -O2 -Ilauncher/main -I$L/lodepng -I$L/miniz tools/tests/test_picture.c launcher/main/picture.c launcher/main/tjpgd.c $L/lodepng/lodepng.c $L/miniz/miniz.c -o /tmp/test_picture
//   /tmp/test_picture photo.jpg screen.ppm [x y]     x y: the 2x zoom, with this place in the top left corner
#include <stdio.h>
#include <stdlib.h>
#include "picture.h"

int main(int argc, char **argv)
{
    static uint16_t pixels[320 * 240], large[640 * 480];
    int width, height, large_width, large_height;
    const char *reason = argc > 1 ? picture_load(argv[1], pixels, 320, 240, &width, &height) : "no file named";
    if (!reason && argc > 4)
    {
        int x = atoi(argv[3]), y = atoi(argv[4]);
        reason = picture_load(argv[1], large, 640, 480, &large_width, &large_height);
        picture_window(large, large_width, large_height, width * 2, height * 2, pixels, 320, 240, &x, &y);
        printf("%d x %d, from %d x %d, at %d, %d\n", width * 2, height * 2, large_width, large_height, x, y);
    }
    FILE *fp = !reason && argc > 2 ? fopen(argv[2], "wb") : NULL;
    if (fp)
    {
        fprintf(fp, "P6 320 240 255\n");
        for (int i = 0; i < 320 * 240; i++)
        {
            const int r = pixels[i] >> 11, g = (pixels[i] >> 5) & 63, b = pixels[i] & 31;
            fputc(r << 3 | r >> 2, fp), fputc(g << 2 | g >> 4, fp), fputc(b << 3 | b >> 2, fp);
        }
        fclose(fp);
    }
    printf("%s\n", reason ? reason : "ok");
    return reason != NULL;
}
