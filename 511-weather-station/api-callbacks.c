#include "api/api-commands.h"
#include "api-callbacks.h"
#include "api-parser/api-parser.h"

#include "middleware/middleware.h"
#include "clock/clock.h"

#include <stdio.h>

static const weather_t *weather = NULL;

bool api_init(void *context)
{
    if (context == NULL)
        return false;

    const middleware_t *middleware = context;
    weather = &middleware->weather;
    return true;
}

static void version_command(const command_t *command)
{
    if (command->argc != 0) {
        puts("ERR_ARGS");
        return;
    }
    puts("OK 511-weather-station");
}

static void measure_command(const command_t *command)
{
    if (command->argc != 0) {
        puts("ERR_ARGS");
        return;
    }

    weather_sample_t sample;
    if (weather == NULL || !weather_get(weather, &sample)) {
        puts("ERR_SENSOR");
        return;
    }

    char temp[16];
    bool neg = sample.temperature_deci_c < 0;
    uint32_t t = (uint32_t)sample.temperature_deci_c;
    uint32_t t_abs = neg ? 0u - t : t;
    snprintf(temp, sizeof temp, "%s%u.%u", neg ? "-" : "", t_abs / 10u, t_abs % 10u);

    char hum[16];
    snprintf(hum, sizeof hum, "%u.%u", sample.humidity_deci_pct / 10u,
             sample.humidity_deci_pct % 10u);

    printf("OK %s C, %u mm Hg, %s %%RH\n", temp, sample.pressure_mm_hg, hum);
}

static void time_set_command(const command_t *command)
{
    clock_datetime_t dt;
    if (!api_parse_datetime(command, &dt) || !clock_set(&dt)) {
        puts("ERR_ARGS");
        return;
    }
    puts("OK");
}

const api_command_t api_commands[] = {
    {"version", "show firmware name", version_command},
    {"measure", "show last temperature, pressure and humidity", measure_command},
    {"time_set", "set date and time YYYY-MM-DD HH:MM:SS", time_set_command},
};

const uint32_t api_command_count = sizeof api_commands / sizeof api_commands[0];