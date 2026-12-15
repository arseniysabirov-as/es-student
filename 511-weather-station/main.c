#include "api/api.h"
#include "api-callbacks.h"
#include "platform/platform.h"
#include "middleware/middleware.h"
#include "ui/ui.h"
#include "clock/clock.h"

#include <stdio.h>

#define GITHUB_USERNAME "arseniysabirov-as"

int main(void)
{
    pif_t *pif = platform_init();
    middleware_t *middleware = middleware_init(pif);

    ui_t ui;
    ui_init(&ui, &middleware->display, GITHUB_USERNAME);

    weather_sample_t sample;
    if (weather_get(&middleware->weather, &sample))
        ui_draw_measurements(&ui, &sample);

    api_init(middleware);
    stdio_text_protocol_init();

    const time_pif_t *time = &pif->time;
    uint64_t last_poll = time->now_ms(time->context);
    uint64_t last_clock = last_poll;

    while (1) {
        bool invalid_quotes;
        const command_t *command = stdio_text_protocol_handle_quoted(&invalid_quotes);
        if (command != NULL)
            api_handle(command);
        else if (invalid_quotes)
            puts("ERR_ARGS");

        uint64_t now = time->now_ms(time->context);

        if (now - last_poll >= 1000) {
            last_poll = now;
            if (weather_poll(&middleware->weather) &&
                weather_get(&middleware->weather, &sample))
                ui_draw_measurements(&ui, &sample);
            else
                ui_draw_measurements(&ui, NULL);
        }

        if (now - last_clock >= 500) {
            last_clock = now;
            clock_datetime_t dt;
            if (clock_get(&dt)) {
                char date[32], time_str[32];
                clock_format(&dt, date, sizeof date, time_str, sizeof time_str);
                ui_draw_clock(&ui, date, time_str);
            } else {
                ui_draw_clock(&ui, NULL, NULL);
            }
        }
    }
}