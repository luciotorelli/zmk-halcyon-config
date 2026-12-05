/* Parrot screen for the Halcyon e-paper, 88x184 portrait: battery, USB power, link and the
 * active layer, with a different green-cheeked conure for each layer. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define PARROT_PW 88  /* portrait width  = landscape height */
#define PARROT_PH 184 /* portrait height = landscape width  */

/* All fields are one byte so memcmp() on the struct is safe (no padding). */
struct parrot_state {
    uint8_t battery; /* 0..100 */
    bool link;       /* peripheral connected to the dongle */
    uint8_t layer;   /* active layer index, 0-based */
    bool usb;        /* this half is powered over USB */
};

/* Draws the whole screen into an 8-bit (L8) landscape buffer, PARROT_PH wide and PARROT_PW
 * tall with the given row stride. 0x00 = black, 0xFF = white. The portrait picture is rotated
 * 90 degrees counter-clockwise, the same mapping lv_draw_sw_rotate(…, LV_DISPLAY_ROTATION_90)
 * gives the stock splitkb screen. */
void parrot_render(uint8_t *buf, int stride, const struct parrot_state *s);
