#pragma once
#include <stdint.h>
struct pbm { int16_t x, y, w, h; const uint8_t *bits; };
extern const struct pbm parrot_img;
extern const struct pbm arcs_link_img;
extern const struct pbm arcs_lost_img;
