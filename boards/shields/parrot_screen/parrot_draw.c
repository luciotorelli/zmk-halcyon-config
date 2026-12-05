/*
 * Design F ("parrot badge") for the splitkb Halcyon e-paper.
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
static void glyph2(char ch, int x2, int y, int s, bool black) {
    const uint8_t *rows = glyph_rows(ch);
    if (!rows) {
        return;
    }
    for (int r = 0; r < 7; r++) {
        for (int k = 0; k < 5; k++) {
            if (rows[r] & (0x10 >> k)) {
                rect((x2 + 2 * k * s + 1) >> 1, y + r * s, s, s, black);
            }
        }
    }
}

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

static const char *const layer_names[] = {"BASE", "LOWER", "RAISE", "BOTH"};

void parrot_render(uint8_t *buf, int stride, const struct parrot_state *s) {
    g_buf = buf;
    g_stride = stride;
    char tmp[8];

    rect(0, 0, PARROT_PW, PARROT_PH, false);

    /* battery: five cells, a nub, the percentage on the right */
    int bat = s->battery > 100 ? 100 : s->battery;
    int cells = (bat + 19) / 20;
    for (int i = 0; i < 5; i++) {
        int x = 4 + i * 10;
        if (i < cells) {
            rect(x, 9, 8, 16, true);
        } else {
            box(x, 9, 8, 16, true);
        }
    }
    rect(54, 13, 2, 8, true);
    if (bat >= 100) {
        text("100", 86, 11, 2, true, RIGHT, 0); /* "100%" would hit the nub */
    } else {
        int n = 0;
        if (bat >= 10) {
            tmp[n++] = '0' + bat / 10;
        }
        tmp[n++] = '0' + bat % 10;
        tmp[n++] = '%';
        tmp[n] = 0;
        text(tmp, 86, 11, 2, true, RIGHT, 1);
    }

    /* link: Wi-Fi style arcs, crossed and dashed when the dongle is lost */
    bitmap(s->link ? &arcs_link_img : &arcs_lost_img, true);
    text(s->link ? "LINK" : "LOST", 86, 38, 2, true, RIGHT, 1);

    /* black badge: big white layer number, white parrot facing it, layer name and rule */
    rect(0, 62, PARROT_PW, PARROT_PH - 62, true);
    uint8_t layer = s->layer;
    char num = layer < 9 ? '1' + layer : '9';
    glyph2(num, 2 * 8, 84, 9, false);
    bitmap(&parrot_img, false);
    text(layer < 4 ? layer_names[layer] : "", 26, 158, 1, false, CENTER, 2);
    rect(4, 170, 80, 1, false);
}
