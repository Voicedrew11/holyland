/* The screen shaders' grid (port/platform/screen_shader.c) and names (port/include/port/screen_shader.h).

     screen_shader_test */
#include <stdio.h>
#include <string.h>

#include "port/screen_shader.h"

static int failed, checked;

static void check(const char *what, int ok) {
    checked++;
    if (!ok) {
        failed++;
        printf("FAIL %s\n", what);
    } else {
        printf("ok   %s\n", what);
    }
}

static int grid_is(PortScreenGrid g, float columns, float lines, float rows_per_beam) {
    return g.columns == columns && g.lines == lines && g.rows_per_beam == rows_per_beam;
}

int main(void) {
    /* 448 lines need 1344 window pixels to be beams of their own */
    check("1x in 1080p: 224 beams of 2 lines", grid_is(port_screen_grid(640, 448, 1, 1, 1080), 640, 224, 2));
    check("2x in 1080p: the same grid", grid_is(port_screen_grid(1280, 896, 2, 2, 1080), 640, 224, 2));
    check("1343 pixels: still 224", grid_is(port_screen_grid(640, 448, 1, 1, 1343), 640, 224, 2));
    check("1344 pixels: 448 beams", grid_is(port_screen_grid(640, 448, 1, 1, 1344), 640, 448, 1));
    check("2160p at 3x: 448 beams", grid_is(port_screen_grid(1920, 1344, 3, 3, 2160), 640, 448, 1));
    /* native widescreen: wider across at its own scale */
    check("16:9 native widescreen at 2x", grid_is(port_screen_grid(2304, 896, 3, 2, 1080), 768, 224, 2));
    /* an odd count of lines keeps its last one in a beam */
    check("odd lines rounded up", grid_is(port_screen_grid(640, 225, 1, 1, 400), 640, 113, 2));
    check("no picture: no grid", grid_is(port_screen_grid(0, 0, 1, 1, 1080), 0, 0, 1));
    check("scale 0 taken as 1", grid_is(port_screen_grid(640, 448, 0, 0, 1344), 640, 448, 1));

    check("names round trip", port_screen_shader_from_name("crt_hyllian") == PORT_SCREEN_CRT_HYLLIAN &&
                                  port_screen_shader_from_name("off") == PORT_SCREEN_OFF);
    check("unknown name", port_screen_shader_from_name("lcd") == -1 && port_screen_shader_from_name(NULL) == -1);
    check("every shader named", port_screen_shader(PORT_SCREEN_COUNT - 1) != NULL &&
                                    port_screen_shader(PORT_SCREEN_COUNT) == NULL);

    printf("%d of %d checks passed\n", checked - failed, checked);
    return failed != 0;
}
