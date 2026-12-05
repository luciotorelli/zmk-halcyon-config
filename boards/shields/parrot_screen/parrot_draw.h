/* Parrot screen for the Halcyon e-paper, 88x184 portrait: the battery of both halves, where
 * the keys are going (dongle, a Bluetooth profile or cable) and the active layer, with a
 * different green-cheeked conure for each layer. */
#pragma once
#include <stdbool.h>
#include <stdint.h>

#define PARROT_PW 88  /* portrait width  = landscape height */
#define PARROT_PH 184 /* portrait height = landscape width  */

#define PARROT_BATTERY_UNKNOWN 255

/* All fields are one byte so memcmp() on the struct is safe (no padding). */
struct parrot_state {
    uint8_t battery;       /* this (left) half, 0..100 */
    bool link;             /* this half connected to the dongle */
    uint8_t layer;         /* active layer index, 0-based */
    uint8_t usb;           /* enum parrot_usb, this half */
    uint8_t battery_right; /* the other half, 0..100 or PARROT_BATTERY_UNKNOWN */
    uint8_t mode;          /* enum parrot_mode: where the keys are going */
    uint8_t profile;       /* Bluetooth profile, 0-based (shown 1..5) */
};

enum parrot_usb {
    PARROT_USB_NONE = 0,  /* on battery */
    PARROT_USB_POWER = 1, /* USB power only: a charger or a charge-only cable */
    PARROT_USB_PC = 2,    /* a computer enumerated this half over USB (data connection) */
};

enum parrot_mode {
    PARROT_MODE_DONGLE = 0,  /* the dongle types to its computer over USB */
    PARROT_MODE_BT = 1,      /* typing to a Bluetooth profile that is connected */
    PARROT_MODE_BT_AWAY = 2, /* a Bluetooth profile is selected but its device is not connected */
    PARROT_MODE_CABLE = 3,   /* a half is the main half and types over its own USB cable */
    PARROT_MODE_PAIRING = 4, /* the selected Bluetooth profile is open: advertising, waiting to pair */
};

/* What the screen shows, from the HALCYON_PARROT_* Kconfig options (config/dori-settings.json
 * in the keyboard app). parrot_default_opts is the original look. */
struct parrot_opts {
    bool right_battery;   /* the R row with the other half's battery */
    bool mode;            /* the DONGLE / BT n / PAIR n / CABLE / LOST pill */
    bool percent;         /* the battery as a number next to the icon; false = icon only */
    bool invert;          /* white panel and black ink, everything swapped */
    uint8_t layer_art[4]; /* which conure (0 sitting, 1 hanging, 2 wings up, 3 two) per layer */
};

extern const struct parrot_opts parrot_default_opts;

/* Draws the whole screen into an 8-bit (L8) landscape buffer, PARROT_PH wide and PARROT_PW
 * tall with the given row stride. 0x00 = black, 0xFF = white. The portrait picture is rotated
 * 90 degrees counter-clockwise, the same mapping lv_draw_sw_rotate(…, LV_DISPLAY_ROTATION_90)
 * gives the stock splitkb screen. */
void parrot_render_opts(uint8_t *buf, int stride, const struct parrot_state *s,
                        const struct parrot_opts *o);

/* parrot_render_opts with parrot_default_opts */
void parrot_render(uint8_t *buf, int stride, const struct parrot_state *s);
