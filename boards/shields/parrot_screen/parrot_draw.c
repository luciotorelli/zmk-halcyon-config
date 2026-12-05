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

static void bitmap(const struct pbm *p, bool black) {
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

/* battery body, portrait coordinates */
#define BAT_X 2
#define BAT_Y 9
#define BAT_W 23
#define BAT_H 16

void parrot_render(uint8_t *buf, int stride, const struct parrot_state *s) {
    g_buf = buf;
    g_stride = stride;
    char tmp[8];

    rect(0, 0, PARROT_PW, PARROT_PH, false);

    /* battery: outlined body with five 20% cells and a nub (x 2..26), the percentage
     * right-aligned (x 43..85 for "100%"), and between them the PC mark (x 29..39) */
    int bat = s->battery > 100 ? 100 : s->battery;
    int cells = (bat + 19) / 20;
    box(BAT_X, BAT_Y, BAT_W, BAT_H, true);
    for (int i = 0; i < 5; i++) {
        int x = BAT_X + 2 + i * 4;
        if (i < cells) {
            rect(x, BAT_Y + 2, 3, BAT_H - 4, true);
        }
    }
    rect(BAT_X + BAT_W, BAT_Y + 4, 2, BAT_H - 8, true);
    if (s->usb != PARROT_USB_NONE) {
        draw_art_haloed(&bolt_art); /* any USB power, charger or PC */
    }
    if (s->usb == PARROT_USB_PC) {
        draw_art(&pc_art, true); /* a computer sees this half over USB */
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
    text(tmp, 86, 10, 2, true, RIGHT, 1); /* "100%" = 43 px: x 43..85 */

    /* link: Wi-Fi style arcs, crossed and dashed when the dongle is lost */
    bitmap(s->link ? &arcs_link_img : &arcs_lost_img, true);
    text(s->link ? "LINK" : "LOST", 86, 38, 2, true, RIGHT, 1);

    /* black panel: big white layer number on the left, the layer's conure on the right */
    rect(0, 62, PARROT_PW, PARROT_PH - 62, true);
    uint8_t layer = s->layer;
    char num = layer < 9 ? '1' + layer : '9';
    glyph2xy(num, 2 * 4, 70, 8, 12, false); /* 40x84 at x 4..43, y 70..153 */
    text(layer < 4 ? layer_names[layer] : "", 24, 161, 1, false, CENTER, 2);
    rect(4, 171, 40, 1, false);
    draw_art(&conure_art[layer < 4 ? layer : 0], false);
}
