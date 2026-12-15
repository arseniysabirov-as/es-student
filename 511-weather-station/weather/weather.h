#pragma once

#include <stdbool.h>
#include <stdint.h>

typedef struct
{
    int32_t temperature_deci_c;
    uint32_t pressure_mm_hg;
    uint32_t humidity_deci_pct;
} weather_sample_t;

typedef struct
{
    void *driver;
    weather_sample_t sample;
    bool available;
} weather_t;

void weather_init(weather_t *weather, void *driver);
bool weather_poll(weather_t *weather);
bool weather_get(const weather_t *weather, weather_sample_t *sample);