#pragma once
#include <stdint.h>
struct pbm { int16_t x, y, w, h; const uint8_t *bits; };
extern const struct pbm arcs_link_img;
extern const struct pbm arcs_lost_img;

/* Hand-drawn pixel art, one string per row: '#' = ink (white on the black panel), anything
 * else = no ink. x, y = top-left corner on the portrait screen. */
struct art {
    int16_t x, y, w, h;
    const char *const *rows;
};
/* One conure per layer: [0] sitting, [1] hanging upside down, [2] wings up, [3] two snuggled. */
extern const struct art conure_art[4];
/* Lightning bolt shown on the battery while USB power is present. */
extern const struct art bolt_art;
/* Tiny monitor with "PC" on it, shown while a computer has set this half up over USB (data). */
extern const struct art pc_art;
