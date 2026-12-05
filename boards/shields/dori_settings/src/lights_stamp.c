/*
 * Lights stamp: apply the underglow start values once, over the saved state.
 *
 * ZMK sets the underglow state from the ZMK_RGB_UNDERGLOW_*_START options at init, then
 * settings_load() replaces it with the state saved on the board ("rgb/underglow/state"), so
 * new start values never show on a board that has used its light keys. Here, after settings
 * are loaded (h_commit), if the stamp saved under "dori/lights/stamp" differs from
 * CONFIG_DORI_LIGHTS_STAMP, the start values are applied through the public underglow API
 * (which saves the state as usual) and the new stamp is saved. Later boots keep whatever the
 * light keys changed, exactly like stock ZMK.
 *
 * SPDX-License-Identifier: MIT
 */

#include <zephyr/kernel.h>
#include <zephyr/settings/settings.h>
#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/rgb_underglow.h>
#include <zmk/workqueue.h>
#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_AUTO_OFF_USB)
#include <zmk/usb.h>
#endif

#define STAMP_KEY "dori/lights/stamp"
#define APPLY_DELAY K_MSEC(1000) /* after boot work settles; underglow is up by then */

static uint32_t saved_stamp;

static void lights_stamp_apply(struct k_work *work) {
    const uint32_t want = (uint32_t)CONFIG_DORI_LIGHTS_STAMP;
    if (saved_stamp == want) {
        return;
    }
    LOG_INF("lights stamp %u -> %u: applying the start values", (unsigned int)saved_stamp,
            (unsigned int)want);

    zmk_rgb_underglow_select_effect(CONFIG_ZMK_RGB_UNDERGLOW_EFF_START);
    zmk_rgb_underglow_set_hsb((struct zmk_led_hsb){
        .h = CONFIG_ZMK_RGB_UNDERGLOW_HUE_START,
        .s = CONFIG_ZMK_RGB_UNDERGLOW_SAT_START,
        .b = CONFIG_ZMK_RGB_UNDERGLOW_BRT_START,
    });
    /* no set-speed call: walk down to 1, then up to the start speed (1..5) */
    for (int i = 0; i < 5; i++) {
        zmk_rgb_underglow_change_spd(-1);
    }
    for (int i = 1; i < CONFIG_ZMK_RGB_UNDERGLOW_SPD_START; i++) {
        zmk_rgb_underglow_change_spd(1);
    }

    bool on = IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_ON_START);
#if IS_ENABLED(CONFIG_ZMK_RGB_UNDERGLOW_AUTO_OFF_USB)
    on = zmk_usb_is_powered(); /* the same rule ZMK's own init uses */
#endif
    if (on) {
        zmk_rgb_underglow_on();
    } else {
        zmk_rgb_underglow_off();
    }
    /* on() and off() schedule the debounced save of the whole state, set_hsb's colour too */

    saved_stamp = want;
    int err = settings_save_one(STAMP_KEY, &saved_stamp, sizeof(saved_stamp));
    if (err < 0) {
        LOG_WRN("lights stamp: save failed (%d)", err);
    }
}

static K_WORK_DELAYABLE_DEFINE(stamp_work, lights_stamp_apply);

static int stamp_set(const char *name, size_t len, settings_read_cb read_cb, void *cb_arg) {
    const char *next;
    if (settings_name_steq(name, "stamp", &next) && !next) {
        if (len != sizeof(saved_stamp)) {
            return -EINVAL;
        }
        int rc = read_cb(cb_arg, &saved_stamp, sizeof(saved_stamp));
        return rc >= 0 ? 0 : rc;
    }
    return -ENOENT;
}

/* runs after every settings_load(), once the saved underglow state is in place */
static int stamp_commit(void) {
    k_work_reschedule_for_queue(zmk_workqueue_lowprio_work_q(), &stamp_work, APPLY_DELAY);
    return 0;
}

SETTINGS_STATIC_HANDLER_DEFINE(dori_lights, "dori/lights", NULL, stamp_set, stamp_commit, NULL);
