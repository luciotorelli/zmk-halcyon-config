#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parrot_draw.h"
/* renders states, writes portrait PGM-ish text "0/1" rows for comparison */
int main(int argc, char **argv) {
    static uint8_t buf[PARROT_PW * PARROT_PH];
    struct parrot_state st[] = {{82, true, 0}, {82, true, 1}, {41, true, 2}, {12, false, 3}, {100, true, 0}, {0, false, 0}, {7,true,1}};
    int n = sizeof(st) / sizeof(st[0]);
    for (int i = 0; i < n; i++) {
        parrot_render(buf, PARROT_PH, &st[i]);
        for (int y = 0; y < PARROT_PH; y++) {
            for (int x = 0; x < PARROT_PW; x++)
                putchar(buf[(PARROT_PW - 1 - x) * PARROT_PH + y] == 0 ? '1' : '0');
            putchar('\n');
        }
        putchar('\n');
    }
    /* also dump landscape raw for state 0 */
    parrot_render(buf, PARROT_PH, &st[0]);
    FILE *f = fopen("landscape0.raw", "wb"); fwrite(buf, 1, sizeof(buf), f); fclose(f);
    return 0;
}
