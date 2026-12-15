#include "weather/weather.h"

#include "bme280-driver.h"

static weather_sample_t to_weather_sample(const bme280_sample_t *raw)
{
    bool negative = raw->temperature_centi_c < 0;
    uint32_t centi = (uint32_t)raw->temperature_centi_c;
    uint32_t deci = ((negative ? 0u - centi : centi) + 5u) / 10u;

    return (weather_sample_t){
        .temperature_deci_c = negative ? -(int32_t)deci : (int32_t)deci,
        .pressure_mm_hg = (raw->pressure_pa * 1000u + 66661u) / 133322u,
        .humidity_deci_pct = raw->humidity_milli_pct / 100u + (raw->humidity_milli_pct % 100u >= 50u),
    };
}

bool weather_poll(weather_t *weather)
{
    bme280_t *driver = weather->driver;

    if (!weather->available) {
        if (bme280_init(driver) != BME280_OK)
            return false;
    }

    bme280_sample_t raw;
    if (bme280_measure(driver, &raw) != BME280_OK) {
        weather->available = false;
        return false;
    }

    weather->sample = to_weather_sample(&raw);
    weather->available = true;
    return true;
}

void weather_init(weather_t *weather, void *driver)
{
    weather->driver = driver;
    weather->available = false;
    weather_poll(weather);
}

bool weather_get(const weather_t *weather, weather_sample_t *sample)
{
    if (!weather->available)
        return false;
    if (sample != NULL)
        *sample = weather->sample;
    return true;
}