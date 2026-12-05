/*
 * Copyright (c) 2026 Artem Yurov
 * SPDX-License-Identifier: MIT
 *
 * Vendored from github.com/ArtemYurov/zmk-central-states-relay @ b06a339 (MIT) and
 * changed for zmk-halcyon-config: payload also carries the output (USB/BLE) and the
 * split peripherals' batteries, so the left half can show the mode and the other half.
 *
 * Central states relay payload and ZMK event definitions.
 */

#pragma once

#include <zephyr/kernel.h>
#include <zmk/event_manager.h>

/**
 * ZMK event raised on peripheral when states are received from central.
 * Payload: 16 bytes, each field is a separate byte for clarity.
 */
#define CSR_LAYER_NAME_MAX 9
#define CSR_BATT_SLOTS 2
#define CSR_BATTERY_UNKNOWN 255

/* Bit flags for the flags field (device connection state) */
#define CSR_FLAG_CONNECTED  BIT(0)  /* BT profile connected to host */
#define CSR_FLAG_USB        BIT(1)  /* USB output active */
#define CSR_FLAG_BONDED     BIT(2)  /* BT profile bonded */

struct zmk_central_states_changed {
    uint8_t active_profile;                /* 1 — 0..4 BT profile index */
    uint8_t flags;                         /* 1 — CSR_FLAG_* device state */
    uint8_t hid_indicators;               /* 1 — HID indicators from host (caps/num/scroll) */
    uint8_t central_battery;               /* 1 — 0..100 percent */
    uint8_t active_layer;                  /* 1 — active layer index */
    uint8_t mods;                          /* 1 — explicit modifiers (ctrl/shift/alt/gui) */
    uint8_t wpm;                           /* 1 — 0..255 words per minute */
    char layer_name[CSR_LAYER_NAME_MAX];   /* 9 — layer name, null-terminated */
    uint8_t transport;                     /* 1 — preferred output, enum zmk_transport (1 USB, 2 BLE) */
    uint8_t peripheral_battery[CSR_BATT_SLOTS]; /* 2 — split halves by central slot, 255 = unknown */
    uint8_t you;                           /* 1 — the receiving half's slot, 255 = unknown */
    /* TODO: RAW HID fields (time, volume, layout, temperature)
     * can be added here via zmk-raw-hid module or csr_set_*() API */
} __packed;                                /* = 20 bytes, fits a 23-byte ATT MTU */

ZMK_EVENT_DECLARE(zmk_central_states_changed);
