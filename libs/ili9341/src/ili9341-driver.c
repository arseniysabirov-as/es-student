#include "ili9341/ili9341-driver.h"

#define ILI9341_RDDMADCTL 0x0B
#define ILI9341_MADCTL 0x36
#define ILI9341_RDID4 0xD3
#define ILI9341_READ_INDEX 0xD9
#define ILI9341_ID_FIRST_INDEX 0x12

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

    (void)display_mif;
}

static void ili9341_reset(const ili9341_driver_t *driver)
{
    driver->reset->set(driver->reset->context, false);
    driver->time->delay_ms(driver->time->context, 20);
    driver->reset->set(driver->reset->context, true);
    driver->time->delay_ms(driver->time->context, 150);
}

bool ili9341_start(const ili9341_driver_t *driver)
{
    ili9341_reset(driver);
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

bool ili9341_bus_test(const ili9341_driver_t *driver)
{
    static const uint8_t patterns[] = {0x48, 0xA8};
    uint8_t original = 0;
    uint8_t got = 0;
    bool ok = true;

    /* 1. Запомнить исходное значение MADCTL.
     * На этом стенде модуль отвечает сразу, без фиктивного байта:
     * читаем 1 байт и берём его же. */
    if (!ili9341_read_command(driver, ILI9341_RDDMADCTL, &original, 1))
        return false;

    /* 2. Прогнать два шаблона: запись 0x36 / чтение 0x0B */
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
        {
            ok = false;
        }
    }

    /* 3. Восстановить исходное — даже если шаблон не совпал */
    if (!ili9341_write_command(driver, ILI9341_MADCTL, &original, 1))
        ok = false;

    /* 4. Проверить восстановление чтением */
    got = 0;
    if (!ili9341_read_command(driver, ILI9341_RDDMADCTL, &got, 1) || got != original)
        ok = false;

    return ok;
}