/* Host preview of the real screen drawing: renders a few states to portrait PGM files.
 * cc -Wall -I.. -o host_test host_test.c ../parrot_draw.c ../parrot_art.c ../parrot_assets.c
 * ./host_test OUTDIR  (then tools/preview.py turns them into PNGs) */
#include <stdio.h>
#include "parrot_draw.h"

static uint8_t buf[PARROT_PW * PARROT_PH];

static void dump(const char *dir, const char *name, struct parrot_state s) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.pgm", dir, name);
    parrot_render(buf, PARROT_PH, &s);
    FILE *f = fopen(path, "wb");
    fprintf(f, "P5\n%d %d\n255\n", PARROT_PW, PARROT_PH);
    for (int y = 0; y < PARROT_PH; y++) {
        for (int x = 0; x < PARROT_PW; x++) {
            fputc(buf[(PARROT_PW - 1 - x) * PARROT_PH + y], f);
        }
    }
    fclose(f);
}

int main(int argc, char **argv) {
    const char *dir = argc > 1 ? argv[1] : ".";
    /* battery, link, layer, usb */
    dump(dir, "layer1-pc-82", (struct parrot_state){82, true, 0, PARROT_USB_PC});
    dump(dir, "layer2-battery-41", (struct parrot_state){41, true, 1, PARROT_USB_NONE});
    dump(dir, "layer3-charge-100", (struct parrot_state){100, true, 2, PARROT_USB_POWER});
    dump(dir, "layer4-pc-lost-12", (struct parrot_state){12, false, 3, PARROT_USB_PC});
    dump(dir, "bat-5", (struct parrot_state){5, true, 0, PARROT_USB_NONE});
    dump(dir, "bat-100-pc", (struct parrot_state){100, true, 0, PARROT_USB_PC});
    dump(dir, "bat-0-charge", (struct parrot_state){0, true, 0, PARROT_USB_POWER});
    dump(dir, "bat-41-pc", (struct parrot_state){41, true, 0, PARROT_USB_PC});
    return 0;
}
