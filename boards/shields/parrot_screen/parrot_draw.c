/*
 * Parrot screen for the splitkb Halcyon e-paper.
 * Pure pixel code (no LVGL), so the same file is compiled on the host to preview it.
 * SPDX-License-Identifier: MIT
 */
#include <string.h>
#include "parrot_draw.h"
#include "parrot_assets.h"

struct glyph {
    char ch;
    uint8_t rows[7];
};

static const struct glyph font[] = {
#include "font.inc"
};

static uint8_t *g_buf;
static int g_stride;

/* portrait (x, y) -> landscape (column y, row PW-1-x) */
static inline void put(int x, int y, bool black) {
    if (x < 0 || y < 0 || x >= PARROT_PW || y >= PARROT_PH) {
        return;
    }
    g_buf[(PARROT_PW - 1 - x) * g_stride + y] = black ? 0x00 : 0xFF;
}

static void rect(int x, int y, int w, int h, bool black) {
    for (int yy = y; yy < y + h; yy++) {
        for (int xx = x; xx < x + w; xx++) {
            put(xx, yy, black);
        }
    }
}

static void box(int x, int y, int w, int h, bool black) {
    rect(x, y, w, 1, black);
    rect(x, y + h - 1, w, 1, black);
    rect(x, y, 1, h, black);
    rect(x + w - 1, y, 1, h, black);
}

static const uint8_t *glyph_rows(char ch) {
    for (size_t i = 0; i < sizeof(font) / sizeof(font[0]); i++) {
        if (font[i].ch == ch) {
            return font[i].rows;
        }
    }
    return NULL;
}

/* x2 = twice the left edge, so half-pixel centring rounds like Math.round in the mockup */
static void glyph2xy(char ch, int x2, int y, int sx, int sy, bool black) {
    const uint8_t *rows = glyph_rows(ch);
    if (!rows) {
        return;
    }
    for (int r = 0; r < 7; r++) {
        for (int k = 0; k < 5; k++) {
            if (rows[r] & (0x10 >> k)) {
                rect((x2 + 2 * k * sx + 1) >> 1, y + r * sy, sx, sy, black);
            }
        }
    }
}

static void glyph2(char ch, int x2, int y, int s, bool black) { glyph2xy(ch, x2, y, s, s, black); }

enum align { LEFT, CENTER, RIGHT };

/* gap2 = twice the letter gap in glyph units (mockup uses 0.5 and 1) */
static void text(const char *t, int x, int y, int s, bool black, enum align a, int gap2) {
    int n = strlen(t);
    int step2 = 10 * s + gap2 * s; /* twice the advance */
    int w2 = n * step2 - gap2 * s; /* twice the width */
    int sx2 = a == CENTER ? 2 * x - w2 / 2 : a == RIGHT ? 2 * x - w2 : 2 * x;
    for (int i = 0; i < n; i++) {
        glyph2(t[i], sx2 + i * step2, y, s, black);
    }
}

__attribute__((unused)) static void bitmap(const struct pbm *p, bool black) {
    int bpr = (p->w + 7) / 8;
    for (int y = 0; y < p->h; y++) {
        for (int x = 0; x < p->w; x++) {
            if (p->bits[y * bpr + x / 8] & (0x80 >> (x % 8))) {
                put(p->x + x, p->y + y, black);
            }
        }
    }
}

static inline bool art_ink(const struct art *a, int x, int y) {
    if (x < 0 || y < 0 || x >= a->w || y >= a->h) {
        return false;
    }
    return a->rows[y][x] == '#'; /* every row is exactly w characters */
}

static void draw_art(const struct art *a, bool black) {
    for (int y = 0; y < a->h; y++) {
        for (int x = 0; x < a->w; x++) {
            if (art_ink(a, x, y)) {
                put(a->x + x, a->y + y, black);
            }
        }
    }
}

/* the art in black with a 1 px white halo, so it reads on full and on empty cells */
static void draw_art_haloed(const struct art *a) {
    for (int y = -1; y <= a->h; y++) {
        for (int x = -1; x <= a->w; x++) {
            bool near = false;
            for (int dy = -1; dy <= 1 && !near; dy++) {
                for (int dx = -1; dx <= 1 && !near; dx++) {
                    near = art_ink(a, x + dx, y + dy);
                }
            }
            if (near) {
                put(a->x + x, a->y + y, !art_ink(a, x, y));
            }
        }
    }
}

static const char *const layer_names[] = {"BASE", "LOWER", "RAISE", "BOTH"};

/* the art at (x, y) instead of where it was drawn */
static void draw_art_at(const struct art *a, int x, int y, bool haloed) {
    struct art m = *a;
    m.x = x;
    m.y = y;
    if (haloed) {
        draw_art_haloed(&m);
    } else {
        draw_art(&m, true);
    }
}

/* battery body, relative to its row */
#define BAT_X 15
#define BAT_W 25
#define BAT_H 14

/* one battery row: side letter, body with five 20% cells and a nub, this half's USB mark
 * inside the body, the percentage right-aligned at x 85 ("100%" = x 43..85), "--" if unknown */
static void battery_row(int y, char side, uint8_t level, uint8_t usb, bool percent) {
    char tmp[6];
    tmp[0] = side;
    tmp[1] = 0;
    text(tmp, 2, y, 2, true, LEFT, 1);

    box(BAT_X, y, BAT_W, BAT_H, true);
    rect(BAT_X + BAT_W, y + 4, 2, BAT_H - 8, true);
    if (level == PARROT_BATTERY_UNKNOWN) {
        text("--", percent ? 86 : 62, y, 2, true, RIGHT, 1);
        return;
    }
    int bat = level > 100 ? 100 : level;
    int cells = (bat + 19) / 20;
    for (int i = 0; i < cells; i++) {
        rect(BAT_X + 2 + i * 4, y + 2, 3, BAT_H - 4, true);
    }
    if (usb == PARROT_USB_POWER) {
        draw_art_at(&bolt_art, BAT_X + 8, y + 1, true);
    } else if (usb == PARROT_USB_PC) {
        draw_art_at(&pc_art, BAT_X + 7, y + 2, true);
    }

    if (!percent) {
        return; /* icon only: the five cells say it */
    }
    int n = 0;
    if (bat >= 100) {
        tmp[n++] = '1';
        tmp[n++] = '0';
    } else if (bat >= 10) {
        tmp[n++] = '0' + bat / 10;
    }
    tmp[n++] = '0' + bat % 10;
    tmp[n++] = '%';
    tmp[n] = 0;
    text(tmp, 86, y, 2, true, RIGHT, 1);
}

/* where the keys are going: a black pill with white words while typing goes somewhere, an
 * outline when it can not (Bluetooth device away, dashed; pairing, a solid double line;
 * or this half lost the dongle) */
#define MODE_Y 37
#define MODE_H 20

static void mode_row(const struct parrot_state *s) {
    char tmp[8];
    const char *label;
    bool live = true;
    if (!s->link) {
        label = "LOST";
        live = false;
    } else if (s->mode == PARROT_MODE_DONGLE) {
        label = "DONGLE";
    } else if (s->mode == PARROT_MODE_CABLE) {
        label = "CABLE";
    } else if (s->mode == PARROT_MODE_PAIRING) {
        tmp[0] = 'P';
        tmp[1] = 'A';
        tmp[2] = 'I';
        tmp[3] = 'R';
        tmp[4] = ' ';
        tmp[5] = '1' + (s->profile < 9 ? s->profile : 8);
        tmp[6] = 0;
        label = tmp;
        live = false;
    } else {
        tmp[0] = 'B';
        tmp[1] = 'T';
        tmp[2] = ' ';
        tmp[3] = '1' + (s->profile < 9 ? s->profile : 8);
        tmp[4] = 0;
        label = tmp;
        live = s->mode == PARROT_MODE_BT;
    }
    if (live) {
        rect(2, MODE_Y + 1, 84, MODE_H - 2, true);
        rect(3, MODE_Y, 82, MODE_H, true); /* 1 px rounded corners */
    } else {
        rect(3, MODE_Y, 82, 1, true);
        rect(3, MODE_Y + MODE_H - 1, 82, 1, true);
        rect(2, MODE_Y + 1, 1, MODE_H - 2, true);
        rect(85, MODE_Y + 1, 1, MODE_H - 2, true);
        if (s->link && s->mode == PARROT_MODE_PAIRING) {
            /* solid double outline: the profile is open and advertising, waiting to pair */
            rect(5, MODE_Y + 2, 78, 1, true);
            rect(5, MODE_Y + MODE_H - 3, 78, 1, true);
            rect(4, MODE_Y + 3, 1, MODE_H - 6, true);
            rect(83, MODE_Y + 3, 1, MODE_H - 6, true);
        } else if (s->link) {
            /* dashed inner line: profile selected, waiting for its device */
            for (int x = 6; x < 82; x += 4) {
                rect(x, MODE_Y + 2, 2, 1, true);
                rect(x, MODE_Y + MODE_H - 3, 2, 1, true);
            }
        }
    }
    text(label, 44, MODE_Y + 3, 2, !live, CENTER, 1);
}

const struct parrot_opts parrot_default_opts = {
    .right_battery = true,
    .mode = true,
    .percent = true,
    .invert = false,
    .layer_art = {0, 3, 2, 3}, /* LOWER shows the pair too */
};

void parrot_render_opts(uint8_t *buf, int stride, const struct parrot_state *s,
                        const struct parrot_opts *o) {
    g_buf = buf;
    g_stride = stride;

    rect(0, 0, PARROT_PW, PARROT_PH, false);

    battery_row(2, 'L', s->battery, s->usb, o->percent);
    if (o->right_battery) {
        battery_row(19, 'R', s->link ? s->battery_right : PARROT_BATTERY_UNKNOWN, PARROT_USB_NONE,
                    o->percent);
    }
    if (o->mode) {
        mode_row(s);
    }

    /* black panel: big white layer number on the left, the layer's conure on the right */
    rect(0, 62, PARROT_PW, PARROT_PH - 62, true);
    uint8_t layer = s->layer;
    char num = layer < 9 ? '1' + layer : '9';
    glyph2xy(num, 2 * 4, 70, 8, 12, false); /* 40x84 at x 4..43, y 70..153 */
    text(layer < 4 ? layer_names[layer] : "", 24, 161, 1, false, CENTER, 2);
    rect(4, 171, 40, 1, false);
    uint8_t art = layer < 4 ? o->layer_art[layer] : 0;
    draw_art(&conure_art[art < 4 ? art : 0], false);

    if (o->invert) {
        for (int x = 0; x < PARROT_PW; x++) {
            uint8_t *row = &buf[x * stride];
            for (int y = 0; y < PARROT_PH; y++) {
                row[y] ^= 0xFF;
            }
        }
    }
}

void parrot_render(uint8_t *buf, int stride, const struct parrot_state *s) {
    parrot_render_opts(buf, stride, s, &parrot_default_opts);
}
