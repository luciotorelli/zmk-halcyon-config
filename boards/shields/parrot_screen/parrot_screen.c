/*
 * Halcyon e-paper status screen, with a conure per layer, for the left (peripheral) half.
 * Battery, USB (power only or a computer) and link come from this half; the active layer,
 * the output mode (dongle USB or a BT profile) and the other half's battery come from the
 * dongle through the csr_relay shield. The screen is only redrawn when what it shows changes.
 *
 * SPDX-License-Identifier: MIT
 */

#include <string.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <lvgl.h>

#include <zmk/battery.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/split_peripheral_status_changed.h>
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
#include <zmk/usb.h>
#include <zmk/events/usb_conn_state_changed.h>
#endif
#include <zmk/split/bluetooth/peripheral.h>
#include <zmk/split/central-states/cache.h>
#include <zmk/split/central-states/event.h>
#include <zmk/endpoints_types.h>

#include "parrot_draw.h"

#define CANVAS_W PARROT_PH /* landscape, as the panel is wired */
#define CANVAS_H PARROT_PW

static uint8_t cbuf[LV_CANVAS_BUF_SIZE(CANVAS_W, CANVAS_H, 8, LV_DRAW_BUF_STRIDE_ALIGN)];
static lv_obj_t *canvas;

static struct parrot_state shown = {.battery = 255}; /* forces the first draw */

static const struct parrot_opts opts = {
    .right_battery = IS_ENABLED(CONFIG_HALCYON_PARROT_SHOW_RIGHT_BATTERY),
    .mode = IS_ENABLED(CONFIG_HALCYON_PARROT_SHOW_MODE),
    .percent = IS_ENABLED(CONFIG_HALCYON_PARROT_BATTERY_PERCENT),
    .invert = IS_ENABLED(CONFIG_HALCYON_PARROT_INVERT),
    .layer_art = {CONFIG_HALCYON_PARROT_LAYER0_ART, CONFIG_HALCYON_PARROT_LAYER1_ART,
                  CONFIG_HALCYON_PARROT_LAYER2_ART, CONFIG_HALCYON_PARROT_LAYER3_ART},
};
static struct parrot_state cur;

static void redraw_if_changed(void) {
    if (!canvas || memcmp(&shown, &cur, sizeof(cur)) == 0) {
        return;
    }
    const uint32_t stride = lv_draw_buf_width_to_stride(CANVAS_W, LV_COLOR_FORMAT_L8);
    parrot_render_opts(cbuf, stride, &cur, &opts);
    lv_obj_invalidate(canvas);
    shown = cur;
}

/* ---- battery (this half) ---- */

struct battery_state {
    uint8_t level;
};

static void battery_update_cb(struct battery_state state) {
    cur.battery = state.level;
    redraw_if_changed();
}

static struct battery_state battery_get_state(const zmk_event_t *eh) {
    return (struct battery_state){.level = zmk_battery_state_of_charge()};
}

ZMK_DISPLAY_WIDGET_LISTENER(parrot_battery, struct battery_state, battery_update_cb,
                            battery_get_state)
ZMK_SUBSCRIPTION(parrot_battery, zmk_battery_state_changed);

/* ---- USB: none, power only, or a computer (this half) ----
 *
 * The left half runs the USB device stack (CONFIG_USB_DEVICE_STACK=y) even as a split
 * peripheral, so a computer enumerates it and sets its configuration. zmk_usb_is_hid_ready()
 * is true only after USB_DC_CONFIGURED was seen since the cable went in, so a charger or a
 * charge-only cable (power, maybe a bus suspend, never a configuration) stays "power only".
 * Plugging into a computer walks through connected -> reset -> configured within a second;
 * the state is read 1.5 s after the last USB event, so the e-paper refreshes once, not twice.
 * Typing still goes through the dongle either way: PC only means a computer sees this half. */

static uint8_t usb_state(void) {
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    if (!zmk_usb_is_powered()) {
        return PARROT_USB_NONE;
    }
    return zmk_usb_is_hid_ready() ? PARROT_USB_PC : PARROT_USB_POWER;
#else
    return PARROT_USB_NONE;
#endif
}

#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
#define USB_SETTLE K_MSEC(1500)

static void usb_settled(struct k_work *work) {
    cur.usb = usb_state();
    redraw_if_changed();
}

static K_WORK_DELAYABLE_DEFINE(usb_work, usb_settled);

static int parrot_usb_listener(const zmk_event_t *eh) {
    if (zmk_display_is_initialized()) {
        k_work_reschedule_for_queue(zmk_display_work_q(), &usb_work, USB_SETTLE);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(parrot_usb, parrot_usb_listener);
ZMK_SUBSCRIPTION(parrot_usb, zmk_usb_conn_state_changed);
#endif

/* ---- link to the dongle ---- */

struct link_state {
    bool connected;
};

static void link_update_cb(struct link_state state) {
    cur.link = state.connected;
    if (!state.connected) {
        cur.layer = 0; /* stale while lost; the dongle resends the layer on reconnect */
    }
    redraw_if_changed();
}

static struct link_state link_get_state(const zmk_event_t *eh) {
    return (struct link_state){.connected = zmk_split_bt_peripheral_is_connected()};
}

ZMK_DISPLAY_WIDGET_LISTENER(parrot_link, struct link_state, link_update_cb, link_get_state)
ZMK_SUBSCRIPTION(parrot_link, zmk_split_peripheral_status_changed);

/* ---- relayed from the dongle: layer, output mode, the other half's battery ---- */

struct relay_state {
    uint8_t layer;
    uint8_t mode;
    uint8_t profile;
    uint8_t other_battery;
};

static void relay_update_cb(struct relay_state state) {
    cur.layer = state.layer;
    cur.mode = state.mode;
    cur.profile = state.profile;
    cur.battery_right = state.other_battery;
    redraw_if_changed();
}

static struct relay_state relay_get_state(const zmk_event_t *eh) {
    struct relay_state s = {
        .layer = csr_cache_get_active_layer(),
        .profile = csr_cache_get_active_profile(),
        .mode = PARROT_MODE_DONGLE,
        .other_battery = PARROT_BATTERY_UNKNOWN,
    };
    /* USB out = typing goes through the dongle's cable; BLE = one of the dongle's BT profiles */
    if (csr_cache_get_transport() == ZMK_TRANSPORT_BLE) {
        if (!csr_cache_get_flag(CSR_FLAG_BONDED)) {
            s.mode = PARROT_MODE_PAIRING; /* open profile: advertising for a new device */
        } else {
            s.mode = csr_cache_get_flag(CSR_FLAG_CONNECTED) ? PARROT_MODE_BT : PARROT_MODE_BT_AWAY;
        }
    }
    uint8_t you = csr_cache_get_you();
    if (you < CSR_BATT_SLOTS) {
        s.other_battery = csr_cache_get_peripheral_battery(you ^ 1);
    }
    return s;
}

ZMK_DISPLAY_WIDGET_LISTENER(parrot_relay, struct relay_state, relay_update_cb, relay_get_state)
ZMK_SUBSCRIPTION(parrot_relay, zmk_central_states_changed);

/* ---- screen ---- */

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);

    canvas = lv_canvas_create(screen);
    lv_obj_align(canvas, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_canvas_set_buffer(canvas, cbuf, CANVAS_W, CANVAS_H, LV_COLOR_FORMAT_L8);

    cur.link = zmk_split_bt_peripheral_is_connected();
    cur.battery = zmk_battery_state_of_charge();
    cur.usb = usb_state();
    cur.layer = 0;
    cur.battery_right = PARROT_BATTERY_UNKNOWN;
    cur.mode = PARROT_MODE_DONGLE;
    redraw_if_changed();

    parrot_battery_init();
    parrot_link_init();
    parrot_relay_init();
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    /* a computer may finish setting the half up just after boot: look again once it settles */
    k_work_reschedule_for_queue(zmk_display_work_q(), &usb_work, USB_SETTLE);
#endif

    return screen;
}
