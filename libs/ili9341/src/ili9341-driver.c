#include "ili9341/ili9341-driver.h"

// ===========================================================================
// НАЧАЛО ИЗ ES-BOOK, БЛОК 1: «Сброс контроллера и чтение ID».
// Если у тебя уже есть — оставь своё, удали этот блок.
// ===========================================================================

static void ili9341_reset(const ili9341_driver_t *driver)
{
    driver->reset->set(driver->reset->context, false);
    driver->time->delay_ms(driver->time->context, 10);
    driver->reset->set(driver->reset->context, true);
    driver->time->delay_ms(driver->time->context, 120);
}

void ili9341_init(ili9341_driver_t *driver, display_mif_t *display,
                  spi_pif_t *spi, gpio_pif_t *cs, gpio_pif_t *dc,
                  gpio_pif_t *reset, gpio_pif_t *backlight, time_pif_t *time)
{
    driver->bus.spi = spi;
    driver->bus.cs = cs;
    driver->bus.dc = dc;
    driver->reset = reset;
    driver->backlight = backlight;
    driver->time = time;

    (void)display;  // интерфейс дисплея понадобится в 4.3.2
}

bool ili9341_start(const ili9341_driver_t *driver)
{
    ili9341_reset(driver);
    return true;
}

// ===========================================================================
// НАЧАЛО ИЗ ES-BOOK, БЛОК 2: «Запись и чтение команд».
// Если у тебя уже есть — оставь своё, удали этот блок.
// ===========================================================================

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

// ===========================================================================
// КОНЕЦ ES-BOOK БЛОКОВ. Дальше — самостоятельная часть п4.3.1.
// ===========================================================================

bool ili9341_bus_test(const ili9341_driver_t *driver)
{
    static const uint8_t patterns[] = {0x48, 0xA8};
    uint8_t original = 0;
    uint8_t tmp[2] = {0, 0};
    uint8_t got = 0;
    bool ok = true;

    /* 1. Запомнить исходное значение MADCTL.
     * В 4-wire SPI при чтении 0x0B первый байт фиктивный — берём второй. */
    if (!ili9341_read_command(driver, 0x0B, tmp, sizeof tmp)) {
        return false;
    }
    original = tmp[1];

    /* 2. Прогнать два шаблона: 0x36 (запись) / 0x0B (чтение) */
    for (size_t i = 0; i < sizeof patterns; i++) {
        if (!ili9341_write_command(driver, 0x36, &patterns[i], 1)) {
            ok = false;
            continue;
        }
        tmp[0] = tmp[1] = 0;
        if (!ili9341_read_command(driver, 0x0B, tmp, sizeof tmp)) {
            ok = false;
            continue;
        }
        got = tmp[1];
        if (got != patterns[i]) {
            ok = false;
        }
    }

    /* 3. Восстановить исходное — даже если шаблон не совпал */
    if (!ili9341_write_command(driver, 0x36, &original, 1)) {
        ok = false;
    }

    /* 4. Проверить восстановление чтением */
    tmp[0] = tmp[1] = 0;
    if (!ili9341_read_command(driver, 0x0B, tmp, sizeof tmp)) {
        ok = false;
    } else if (tmp[1] != original) {
        ok = false;
    }

    return ok;
}

bool ili9341_read_id(const ili9341_driver_t *driver, uint16_t *id)
{
    /* RDID4 (0xD3): [dummy, version, model_hi, model_lo].
     * Модель ILI9341 = 0x9341 лежит в [2..3]. */
    uint8_t buf[4] = {0, 0, 0, 0};

    if (!ili9341_read_command(driver, 0xD3, buf, sizeof buf)) {
        return false;
    }

    uint16_t model = ((uint16_t)buf[2] << 8) | buf[3];
    if (model == 0x0000 || model == 0xFFFF) {
        return false;
    }
    if (id != NULL) {
        *id = model;
    }
    return true;
}

void ili9341_set_backlight(const ili9341_driver_t *driver, bool enabled)
{
    if (driver == NULL || driver->backlight == NULL ||
        driver->backlight->set == NULL) {
        return;
    }
    driver->backlight->set(driver->backlight->context, enabled);
}