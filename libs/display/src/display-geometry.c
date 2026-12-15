#include "display/display-geometry.h"
#include "display/display.h"

#include <stdlib.h>

bool display_frect(const display_mif_t *display, uint16_t x, uint16_t y,
                   uint16_t width, uint16_t height, display_mif_color_t color)
{
    if (!display_contains(display, x, y, width, height))
        return false;

    return display->fill(display->context, x, y, width, height, color);
}

bool display_pixel(const display_mif_t *display, uint16_t x, uint16_t y,
                   display_mif_color_t color)
{
    return display_frect(display, x, y, 1, 1, color);
}

bool display_line(const display_mif_t *display, uint16_t x0, uint16_t y0,
                  uint16_t x1, uint16_t y1, display_mif_color_t color)
{
    if (!display_contains(display, x0, y0, 1, 1) || !display_contains(display, x1, y1, 1, 1))
        return false;

    int32_t x = x0, y = y0;
    int32_t dx = labs((int32_t)x1 - x0), dy = -labs((int32_t)y1 - y0);
    int32_t step_x = x0 < x1 ? 1 : -1;
    int32_t step_y = y0 < y1 ? 1 : -1;
    int32_t error = dx + dy;

    while (1)
    {
        if (!display_pixel(display, (uint16_t)x, (uint16_t)y, color))
            return false;
        if (x == x1 && y == y1)
            return true;
        int32_t twice = 2 * error;
        if (twice >= dy)
        {
            error += dy;
            x += step_x;
        }
        if (twice <= dx)
        {
            error += dx;
            y += step_y;
        }
    }
}

bool display_rect(const display_mif_t *display, uint16_t x, uint16_t y,
                  uint16_t width, uint16_t height, display_mif_color_t color)
{
    if (!display_contains(display, x, y, width, height))
        return false;

    if (width == 1 || height == 1)
        return display_frect(display, x, y, width, height, color);

    uint16_t right = x + width - 1;
    uint16_t bottom = y + height - 1;

    if (!display_frect(display, x, y, width, 1, color))
        return false;
    if (!display_frect(display, x, bottom, width, 1, color))
        return false;

    if (height == 2)
        return true;

    uint16_t side_y = y + 1;
    uint16_t side_height = height - 2;

    if (!display_frect(display, x, side_y, 1, side_height, color))
        return false;

    return display_frect(display, right, side_y, 1, side_height, color);
}