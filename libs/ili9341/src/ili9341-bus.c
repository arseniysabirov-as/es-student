#include "ili9341/ili9341-bus.h"

// ===========================================================================
// НАЧАЛО ИЗ ES-BOOK.
// Если эти 4 функции у тебя уже есть — оставь свои, удали этот блок.
// ===========================================================================

static bool begin_command(const ili9341_bus_t *bus, uint8_t command)
{
    bus->cs->set(bus->cs->context, false);   // CS = 0
    bus->dc->set(bus->dc->context, false);   // DC = 0 — команда
    return bus->spi->write(bus->spi->context, &command, 1) == 1;
}

void ili9341_bus_end(const ili9341_bus_t *bus)
{
    bus->cs->set(bus->cs->context, true);   // CS = 1
}

bool ili9341_bus_begin_write(const ili9341_bus_t *bus, uint8_t command)
{
    if (!begin_command(bus, command)) {
        ili9341_bus_end(bus);
        return false;
    }
    bus->dc->set(bus->dc->context, true);   // DC = 1 — данные
    return true;
}

bool ili9341_bus_write_data(const ili9341_bus_t *bus,
                            const uint8_t *data, size_t size)
{
    if (data == NULL || size == 0) {
        return true;
    }
    return bus->spi->write(bus->spi->context, data, size) == size;
}

// ===========================================================================
// КОНЕЦ ES-BOOK БЛОКА. Дальше — самостоятельная часть.
// ===========================================================================

bool ili9341_bus_write_command(const ili9341_bus_t *bus,
                               uint8_t command,
                               const uint8_t *data,
                               size_t size)
{
    // Запись без параметров: begin_command → end
    if (data == NULL || size == 0) {
        if (!begin_command(bus, command)) {
            ili9341_bus_end(bus);
            return false;
        }
        ili9341_bus_end(bus);
        return true;
    }

    // Запись с данными: begin_write → write_data → end
    if (!ili9341_bus_begin_write(bus, command)) {
        return false;                       // begin_write сам поднял CS
    }
    if (!ili9341_bus_write_data(bus, data, size)) {
        ili9341_bus_end(bus);
        return false;
    }
    ili9341_bus_end(bus);
    return true;
}

bool ili9341_bus_read_command(const ili9341_bus_t *bus,
                              uint8_t command,
                              uint8_t *buffer,
                              size_t length)
{
    if (buffer == NULL || length == 0) {
        return false;
    }

    // CS↓, DC↓, отправили command — CS остаётся низким
    if (!begin_command(bus, command)) {
        ili9341_bus_end(bus);
        return false;
    }

    // DC↑ — следующие байты это данные
    bus->dc->set(bus->dc->context, true);
    size_t got = bus->spi->read(bus->spi->context, buffer, length);
    ili9341_bus_end(bus);

    return got == length;
}