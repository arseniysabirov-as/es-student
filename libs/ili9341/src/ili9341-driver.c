#include "ili9341/ili9341-driver.h"

#define ILI9341_RDDMADCTL 0x0B
#define ILI9341_MADCTL 0x36
#define ILI9341_RDID4 0xD3
#define ILI9341_READ_INDEX 0xD9
#define ILI9341_ID_FIRST_INDEX 0x12

#define ILI9341_SLPOUT 0x11
#define ILI9341_DISPON 0x29
#define ILI9341_CASET 0x2A
#define ILI9341_PASET 0x2B
#define ILI9341_RAMWR 0x2C
#define ILI9341_COLMOD 0x3A
#define ILI9341_PORTRAIT_BGR 0x48
#define ILI9341_RGB565 0x55
#define ILI9341_PIXELS_PER_WRITE 64

void ili9341_init(ili9341_driver_t *driver, display_mif_t *display_mif,
                  spi_pif_t *spi, gpio_pif_t *cs, gpio_pif_t *dc,
                  gpio_pif_t *reset, gpio_pif_t *backlight, time_pif_t *time)
{
    driver->bus.spi = spi;
    driver->bus.cs = cs;
    driver->bus.dc = dc;

    driver->reset = reset;
    driver->backlight = backlight;
    driver->time = time;

    display_mif->context = driver;
    display_mif->width = ILI9341_WIDTH;
    display_mif->height = ILI9341_HEIGHT;
    display_mif->write = ili9341_display_write;
    display_mif->fill = ili9341_display_fill;
}

static void ili9341_reset(const ili9341_driver_t *driver)
{
    driver->reset->set(driver->reset->context, false);
    driver->time->delay_ms(driver->time->context, 20);
    driver->reset->set(driver->reset->context, true);
    driver->time->delay_ms(driver->time->context, 150);
}

void ili9341_set_backlight(const ili9341_driver_t *driver, bool enabled)
{
    driver->backlight->set(driver->backlight->context, enabled);
}

bool ili9341_write_command(const ili9341_driver_t *driver, uint8_t command,
                           const uint8_t *data, size_t size)
{
    return ili9341_bus_write_command(&driver->bus, command, data, size);
}

bool ili9341_read_command(const ili9341_driver_t *driver, uint8_t command,
                          uint8_t *buffer, size_t length)
{
    return ili9341_bus_read_command(&driver->bus, command, buffer, length);
}

bool ili9341_start(const ili9341_driver_t *driver)
{
    const uint8_t format = ILI9341_RGB565, orientation = ILI9341_PORTRAIT_BGR;
    ili9341_set_backlight(driver, false);
    ili9341_reset(driver);
    if (!ili9341_write_command(driver, ILI9341_SLPOUT, NULL, 0))
        return false;
    driver->time->delay_ms(driver->time->context, 120);

    if (!ili9341_write_command(driver, ILI9341_COLMOD, &format, 1) ||
        !ili9341_write_command(driver, ILI9341_MADCTL, &orientation, 1) ||
        !ili9341_write_command(driver, ILI9341_DISPON, NULL, 0))
        return false;

    ili9341_set_backlight(driver, true);
    return true;
}

bool ili9341_read_id(const ili9341_driver_t *driver, uint16_t *id)
{
    uint8_t reply[2];
    for (size_t i = 0; i < sizeof reply; ++i)
    {
        uint8_t index = (uint8_t)(ILI9341_ID_FIRST_INDEX + i);
        if (!ili9341_write_command(driver, ILI9341_READ_INDEX, &index, 1) ||
            !ili9341_read_command(driver, ILI9341_RDID4, &reply[i], 1))
            return false;
    }

    uint16_t value = (uint16_t)((uint16_t)reply[0] << 8) | reply[1];
    if (value == 0 || value == UINT16_MAX)
        return false;

    *id = value;
    return true;
}

bool ili9341_bus_test(const ili9341_driver_t *driver)
{
    static const uint8_t patterns[] = {0x48, 0xA8};
    uint8_t original = 0;
    uint8_t got = 0;
    bool ok = true;

    if (!ili9341_read_command(driver, ILI9341_RDDMADCTL, &original, 1))
        return false;

    for (size_t i = 0; i < sizeof patterns; ++i)
    {
        if (!ili9341_write_command(driver, ILI9341_MADCTL, &patterns[i], 1))
        {
            ok = false;
            continue;
        }
        got = 0;
        if (!ili9341_read_command(driver, ILI9341_RDDMADCTL, &got, 1) ||
            got != patterns[i])
            ok = false;
    }

    if (!ili9341_write_command(driver, ILI9341_MADCTL, &original, 1))
        ok = false;

    got = 0;
    if (!ili9341_read_command(driver, ILI9341_RDDMADCTL, &got, 1) || got != original)
        ok = false;

    return ok;
}

static uint16_t rgb565(uint32_t color)
{
    return (uint16_t)(((color >> 8) & 0xF800u) |
                      ((color >> 5) & 0x07E0u) |
                      ((color >> 3) & 0x001Fu));
}

static void pack_pixel(uint8_t *bytes, uint16_t pixel)
{
    bytes[0] = (uint8_t)(pixel >> 8);
    bytes[1] = (uint8_t)pixel;
}

static bool set_range(const ili9341_driver_t *driver, uint8_t command,
                      uint16_t start, uint16_t stop)
{
    uint8_t bytes[4];
    pack_pixel(bytes, start);
    pack_pixel(bytes + 2, stop);
    return ili9341_write_command(driver, command, bytes, sizeof bytes);
}

static bool write_area(const ili9341_driver_t *driver,
                       uint16_t x, uint16_t y, uint16_t width, uint16_t height,
                       const uint32_t *pixels, uint32_t color)
{
    if (width == 0 || height == 0 ||
        (uint32_t)x + width > ILI9341_WIDTH ||
        (uint32_t)y + height > ILI9341_HEIGHT)
        return false;

    const ili9341_bus_t *bus = &driver->bus;
    if (!set_range(driver, ILI9341_CASET, x, x + width - 1) ||
        !set_range(driver, ILI9341_PASET, y, y + height - 1) ||
        !ili9341_bus_begin_write(bus, ILI9341_RAMWR))
        return false;

    uint8_t bytes[2 * ILI9341_PIXELS_PER_WRITE];
    uint32_t remaining = (uint32_t)width * height;
    uint16_t fill = rgb565(color);
    if (pixels == NULL)
        for (size_t i = 0; i < ILI9341_PIXELS_PER_WRITE; ++i)
            pack_pixel(bytes + 2 * i, fill);

    bool ok = true;
    while (ok && remaining != 0)
    {
        size_t count = remaining < ILI9341_PIXELS_PER_WRITE ? remaining : ILI9341_PIXELS_PER_WRITE;
        if (pixels != NULL)
            for (size_t i = 0; i < count; ++i)
                pack_pixel(bytes + 2 * i, rgb565(*pixels++));
        ok = ili9341_bus_write_data(bus, bytes, 2 * count);
        remaining -= count;
    }
    ili9341_bus_end(bus);
    return ok;
}

bool ili9341_display_write(void *context, uint16_t x, uint16_t y,
                           uint16_t width, uint16_t height, const uint32_t *pixels)
{
    return pixels != NULL && write_area(context, x, y, width, height, pixels, 0);
}

bool ili9341_display_fill(void *context, uint16_t x, uint16_t y,
                          uint16_t width, uint16_t height, uint32_t color)
{
    return write_area(context, x, y, width, height, NULL, color);
}