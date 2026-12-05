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
    /* battery, link, layer, usb, battery_right, mode, profile */
    dump(dir, "dongle-pc-82-64", (struct parrot_state){82, true, 0, PARROT_USB_PC, 64, PARROT_MODE_DONGLE, 0});
    dump(dir, "bt1-battery-41-100", (struct parrot_state){41, true, 1, PARROT_USB_NONE, 100, PARROT_MODE_BT, 0});
    dump(dir, "bt2-away-charge-100-7", (struct parrot_state){100, true, 2, PARROT_USB_POWER, 7, PARROT_MODE_BT_AWAY, 1});
    dump(dir, "lost-12", (struct parrot_state){12, false, 3, PARROT_USB_PC, 55, PARROT_MODE_DONGLE, 0});
    dump(dir, "cable-90-right-unknown", (struct parrot_state){90, true, 0, PARROT_USB_PC, PARROT_BATTERY_UNKNOWN, PARROT_MODE_CABLE, 0});
    dump(dir, "pair3-battery-60-80", (struct parrot_state){60, true, 1, PARROT_USB_NONE, 80, PARROT_MODE_PAIRING, 2});
    dump(dir, "bt5-5-0", (struct parrot_state){5, true, 0, PARROT_USB_NONE, 0, PARROT_MODE_BT, 4});
    return 0;
}
