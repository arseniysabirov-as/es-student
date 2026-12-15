#include "api/api.h"
#include "api-callbacks.h"
#include "platform/platform.h"
#include "middleware/middleware.h"
#include "ui/ui.h"

#include <stdio.h>

int main(void)
{
    pif_t *pif = platform_init();
    middleware_t *middleware = middleware_init(pif);

    ui_bands(&middleware->display);
    ui_es(&middleware->display);

    api_init(middleware);
    stdio_text_protocol_init();

    while (1)
    {
        bool invalid_quotes;
        const command_t *command = stdio_text_protocol_handle_quoted(&invalid_quotes);
        if (command != NULL)
        {
            api_handle(command);
        }
        else if (invalid_quotes)
        {
            puts("ERR_ARGS");
        }
    }
}