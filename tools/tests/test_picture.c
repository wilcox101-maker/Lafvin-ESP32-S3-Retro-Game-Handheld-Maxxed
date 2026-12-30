// Host test for launcher/main/picture.c: loads a picture as the launcher does and writes what the screen would show.
//   L=components/retro-go/libs
//   F="-DLODEPNG_NO_COMPILE_ANCILLARY_CHUNKS -DLODEPNG_NO_COMPILE_ERROR_TEXT" # as in the kit's build
//   cc -O2 $F -Ilauncher/main -I$L/lodepng -I$L/miniz tools/tests/test_picture.c launcher/main/picture.c launcher/main/tjpgd.c $L/lodepng/lodepng.c $L/miniz/miniz.c -o /tmp/test_picture
//   /tmp/test_picture photo.jpg screen.ppm
#include <stdio.h>
#include "picture.h"

int main(int argc, char **argv)
{
    static uint16_t pixels[320 * 240];
    const char *reason = argc > 1 ? picture_load(argv[1], pixels, 320, 240) : "no file named";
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
