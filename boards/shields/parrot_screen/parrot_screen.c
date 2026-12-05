/*
 * Halcyon e-paper status screen, with a conure per layer, for the left (peripheral) half.
 * Battery, USB power and link come from this half, the active layer from the dongle through
 * zmk-central-states-relay. The screen is only redrawn when what it shows changes.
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

#include "parrot_draw.h"

#define CANVAS_W PARROT_PH /* landscape, as the panel is wired */
#define CANVAS_H PARROT_PW

static uint8_t cbuf[LV_CANVAS_BUF_SIZE(CANVAS_W, CANVAS_H, 8, LV_DRAW_BUF_STRIDE_ALIGN)];
static lv_obj_t *canvas;

static struct parrot_state shown = {.battery = 255}; /* forces the first draw */
static struct parrot_state cur;

static void redraw_if_changed(void) {
    if (!canvas || memcmp(&shown, &cur, sizeof(cur)) == 0) {
        return;
    }
    const uint32_t stride = lv_draw_buf_width_to_stride(CANVAS_W, LV_COLOR_FORMAT_L8);
    parrot_render(cbuf, stride, &cur);
    lv_obj_invalidate(canvas);
    shown = cur;
}

/* ---- battery and USB power (this half) ---- */

struct battery_state {
    uint8_t level;
    bool usb;
};

static bool usb_powered(void) {
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    return zmk_usb_is_powered();
#else
    return false;
#endif
}

static void battery_update_cb(struct battery_state state) {
    cur.battery = state.level;
    cur.usb = state.usb;
    redraw_if_changed();
}

static struct battery_state battery_get_state(const zmk_event_t *eh) {
    return (struct battery_state){.level = zmk_battery_state_of_charge(), .usb = usb_powered()};
}

ZMK_DISPLAY_WIDGET_LISTENER(parrot_battery, struct battery_state, battery_update_cb,
                            battery_get_state)
ZMK_SUBSCRIPTION(parrot_battery, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(parrot_battery, zmk_usb_conn_state_changed);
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

/* ---- active layer, relayed from the dongle ---- */

struct layer_state {
    uint8_t index;
};

static void layer_update_cb(struct layer_state state) {
    cur.layer = state.index;
    redraw_if_changed();
}

static struct layer_state layer_get_state(const zmk_event_t *eh) {
    return (struct layer_state){.index = csr_cache_get_active_layer()};
}

ZMK_DISPLAY_WIDGET_LISTENER(parrot_layer, struct layer_state, layer_update_cb, layer_get_state)
ZMK_SUBSCRIPTION(parrot_layer, zmk_central_states_changed);

/* ---- screen ---- */

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);

    canvas = lv_canvas_create(screen);
    lv_obj_align(canvas, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_canvas_set_buffer(canvas, cbuf, CANVAS_W, CANVAS_H, LV_COLOR_FORMAT_L8);

    cur.link = zmk_split_bt_peripheral_is_connected();
    cur.battery = zmk_battery_state_of_charge();
    cur.usb = usb_powered();
    cur.layer = 0;
    redraw_if_changed();

    parrot_battery_init();
    parrot_link_init();
    parrot_layer_init();

    return screen;
}
