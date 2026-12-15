#include "api-parser/api-parser.h"

#include <string.h>

static bool color(const char *text, display_mif_color_t *value)
{
    while (*text == ' ')
        ++text;
    size_t length = strlen(text);
    while (length > 0 && text[length - 1] == ' ')
        --length;
    if (length != 8 || text[0] != '0' || text[1] != 'x')
        return false;

    uint32_t rgb = 0;
    for (size_t i = 2; i < 8; ++i)
    {
        unsigned char c = (unsigned char)text[i];
        if (c >= '0' && c <= '9')
            c -= '0';
        else if (c >= 'A' && c <= 'F')
            c = (unsigned char)(10 + c - 'A');
        else if (c >= 'a' && c <= 'f')
            c = (unsigned char)(10 + c - 'a');
        else
            return false;
        rgb = (rgb << 4) | c;
    }
    *value = rgb;
    return true;
}

bool api_parse_backlight(const command_t *command, bool *enabled)
{
    if (command->argc != 1)
        return false;

    const char *arg = command->argv[0];
    if (strcmp(arg, "0") != 0 && strcmp(arg, "1") != 0)
        return false;

    *enabled = arg[0] == '1';
    return true;
}

bool api_parse_screen(const command_t *command, display_mif_color_t *rgb)
{
    return command->argc == 1 && color(command->argv[0], rgb);
}