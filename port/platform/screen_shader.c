/* The screen shaders' grid (port/include/port/screen_shader.h) */
#include "port/screen_shader.h"

/* The least window pixels a beam for its gap to show: under it the gaps only beat against the window's pixels */
#define LEAST_PIXELS_A_BEAM 3

PortScreenGrid port_screen_grid(int picture_w, int picture_h, int scale_x, int scale_y, int letterbox_h) {
    PortScreenGrid grid = {0, 0, 1};
    if (picture_w <= 0 || picture_h <= 0) {
        return grid;
    }
    scale_x = scale_x < 1 ? 1 : scale_x;
    scale_y = scale_y < 1 ? 1 : scale_y;
    const int columns = picture_w / scale_x > 0 ? picture_w / scale_x : 1;
    const int lines = picture_h / scale_y > 0 ? picture_h / scale_y : 1;
    grid.columns = (float)columns;
    if (letterbox_h >= LEAST_PIXELS_A_BEAM * lines || lines < 2) {
        grid.lines = (float)lines;
        grid.rows_per_beam = 1;
    } else {
        grid.lines = (float)((lines + 1) / 2);
        grid.rows_per_beam = 2;
    }
    return grid;
}
