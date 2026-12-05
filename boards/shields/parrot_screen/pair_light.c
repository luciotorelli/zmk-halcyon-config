/*
 * Pairing light for the left half: one underglow LED (pixel 0 of the zmk,underglow strip)
 * says what the dongle's Bluetooth profile is doing, from the state the dongle relays
 * (csr_relay, zmk_central_states_changed).
 *
 *   pairing (BLE output, profile open/not bonded)  -> pixel 0 blinks (blue by default), ~1 Hz
 *   pairing ends with the profile connected        -> pixel 0 solid (green) for 3 s, then off
 * The two colours are HALCYON_PAIR_LIGHT_PAIRING_COLOR / _CONNECTED_COLOR.
 *   anything else                                  -> the light leaves the strip alone
 *
 * Underglow wins: while rgb_underglow is on, its 50 ms tick owns every pixel, so the light
 * does nothing (and stops at once if underglow is switched on mid-blink). While underglow is
 * off, the light switches the LED power (ext_power) on itself if it is off, and switches it
 * back off when it is done, only if it was the one that switched it on.
 * All strip writes run on the low-priority work queue, the same queue as underglow's tick and
 * off handler, so the two never write the strip at the same moment.
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/device.h>
#include <zephyr/devicetree.h>
#include <zephyr/drivers/led_strip.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <drivers/ext_power.h>
#include <zmk/event_manager.h>
#include <zmk/endpoints_types.h>
#include <zmk/rgb_underglow.h>
#include <zmk/workqueue.h>
#include <zmk/split/central-states/event.h>

#define STRIP_NODE DT_CHOSEN(zmk_underglow)
#define HAS_EXT_POWER DT_HAS_COMPAT_STATUS_OKAY(zmk_ext_power_generic)

#define BLINK_HALF K_MSEC(500)   /* 500 ms on, 500 ms off = 1 Hz */
#define DONE_HOLD K_MSEC(3000)   /* green after connecting */
#define POWER_SETTLE K_MSEC(60)  /* EXT_POWER init-delay-ms is 50 */
/* 0xRRGGBB from config/dori-settings.json; defaults blue 0x30 and green 0x30 (~19 %) */
#define PAIRING_RGB CONFIG_HALCYON_PAIR_LIGHT_PAIRING_COLOR
#define CONNECTED_RGB CONFIG_HALCYON_PAIR_LIGHT_CONNECTED_COLOR
#define R_OF(c) (((c) >> 16) & 0xFF)
#define G_OF(c) (((c) >> 8) & 0xFF)
#define B_OF(c) ((c) & 0xFF)

static const struct device *const strip = DEVICE_DT_GET(STRIP_NODE);
#if HAS_EXT_POWER
static const struct device *const ext_power = DEVICE_DT_GET(DT_INST(0, zmk_ext_power_generic));
#endif

enum light_mode { LIGHT_IDLE, LIGHT_PAIRING, LIGHT_CONNECTED };

/* written by the event listener, read by the work handler; one byte each */
static volatile uint8_t want = LIGHT_IDLE;

/* work-queue state only */
static uint8_t showing = LIGHT_IDLE;
static bool lit;        /* pixel 0 currently written non-black by us */
static bool own_power;  /* we switched ext_power on */
static bool done_armed; /* the green hold has started */

static void pair_light_tick(struct k_work *work);
static K_WORK_DELAYABLE_DEFINE(light_work, pair_light_tick);

static bool underglow_on(void) {
    bool on = false;
    return zmk_rgb_underglow_get_state(&on) == 0 && on;
}

static void put(uint8_t r, uint8_t g, uint8_t b) {
    struct led_rgb px = {.r = r, .g = g, .b = b};
    int err = led_strip_update_rgb(strip, &px, 1);
    if (err < 0) {
        LOG_WRN("pair light: strip update failed (%d)", err);
    }
    lit = r || g || b;
}

/* make sure the LEDs have power; returns true when the strip can be written now */
static bool power_ready(void) {
#if HAS_EXT_POWER
    if (device_is_ready(ext_power) && ext_power_get(ext_power) <= 0) {
        if (ext_power_enable(ext_power) == 0) {
            own_power = true;
        }
        k_work_reschedule_for_queue(zmk_workqueue_lowprio_work_q(), &light_work, POWER_SETTLE);
        return false;
    }
#endif
    return true;
}

static void release(void) {
    if (lit) {
        put(0, 0, 0);
    }
#if HAS_EXT_POWER
    if (own_power && !underglow_on() && device_is_ready(ext_power)) {
        ext_power_disable(ext_power);
    }
#endif
    own_power = false;
    showing = LIGHT_IDLE;
    done_armed = false;
}

static void pair_light_tick(struct k_work *work) {
    uint8_t w = want;

    if (underglow_on()) {
        /* underglow owns the strip and the power; let go without touching either */
        lit = false;
        own_power = false;
        showing = LIGHT_IDLE;
        done_armed = false;
        if (w == LIGHT_CONNECTED) {
            want = LIGHT_IDLE;
        }
        return;
    }

    if (w == LIGHT_IDLE) {
        release();
        return;
    }

    if (!power_ready()) {
        return; /* called again once the power has settled */
    }

    if (w == LIGHT_PAIRING) {
        done_armed = false;
        if (showing != LIGHT_PAIRING) {
            showing = LIGHT_PAIRING;
            lit = false;
        }
        if (lit) {
            put(0, 0, 0);
        } else {
            put(R_OF(PAIRING_RGB), G_OF(PAIRING_RGB), B_OF(PAIRING_RGB));
        }
        k_work_reschedule_for_queue(zmk_workqueue_lowprio_work_q(), &light_work, BLINK_HALF);
        return;
    }

    /* LIGHT_CONNECTED: solid green for DONE_HOLD, then off */
    if (!done_armed) {
        showing = LIGHT_CONNECTED;
        done_armed = true;
        put(R_OF(CONNECTED_RGB), G_OF(CONNECTED_RGB), B_OF(CONNECTED_RGB));
        k_work_reschedule_for_queue(zmk_workqueue_lowprio_work_q(), &light_work, DONE_HOLD);
        return;
    }
    want = LIGHT_IDLE;
    release();
}

static bool was_pairing;

static int pair_light_listener(const zmk_event_t *eh) {
    const struct zmk_central_states_changed *ev = as_zmk_central_states_changed(eh);
    if (!ev || !device_is_ready(strip)) {
        return ZMK_EV_EVENT_BUBBLE;
    }

    bool ble = ev->transport == ZMK_TRANSPORT_BLE;
    bool pairing = ble && !(ev->flags & CSR_FLAG_BONDED);
    bool connected = ble && (ev->flags & CSR_FLAG_CONNECTED);

    uint8_t next = want;
    if (pairing) {
        next = LIGHT_PAIRING;
    } else if (was_pairing && connected) {
        next = LIGHT_CONNECTED;
    } else if (was_pairing || want == LIGHT_PAIRING) {
        next = LIGHT_IDLE; /* pairing stopped without a connection (profile or output changed) */
    }
    was_pairing = pairing;

    if (next != want) {
        want = next;
        k_work_reschedule_for_queue(zmk_workqueue_lowprio_work_q(), &light_work, K_NO_WAIT);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(pair_light, pair_light_listener);
ZMK_SUBSCRIPTION(pair_light, zmk_central_states_changed);
