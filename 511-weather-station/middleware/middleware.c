#include "middleware.h"

#include "clock/clock.h"

static middleware_t middleware = {0};

typedef struct
{
    i2c_pif_t i2c;
    time_pif_t time;
} bme280_platform_t;

static bme280_platform_t bme280_platform;

static bool bme280_platform_read(void *context, uint8_t reg,
                                 uint8_t *buffer, size_t length)
{
    bme280_platform_t *platform = context;
    return platform->i2c.read(platform->i2c.context, reg, buffer, length);
}

static bool bme280_platform_write(void *context, uint8_t reg,
                                  const uint8_t *data, size_t size)
{
    bme280_platform_t *platform = context;
    return platform->i2c.write(platform->i2c.context, reg, data, size);
}

static uint64_t bme280_platform_time_us(void *context)
{
    bme280_platform_t *platform = context;
    return platform->time.now_ms(platform->time.context) * 1000u;
}

middleware_t *middleware_init(pif_t *pif)
{
    ili9341_init(&middleware.ili9341, &middleware.display, &pif->spi,
                 &pif->cs, &pif->dc, &pif->reset, &pif->backlight, &pif->time);
    ili9341_start(&middleware.ili9341);

    bme280_platform.i2c = pif->i2c;
    bme280_platform.time = pif->time;

    middleware.bme280 = (bme280_t){
        .interface = &bme280_platform,
        .read = bme280_platform_read,
        .write = bme280_platform_write,
        .time_us = bme280_platform_time_us,
        .log = NULL,
    };
    bme280_init(&middleware.bme280);

    weather_init(&middleware.weather, &middleware.bme280);

    clock_init(&pif->time);

    return &middleware;
}