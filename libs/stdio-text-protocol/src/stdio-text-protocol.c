#include "stdio-text-protocol/stdio-text-protocol.h"

#include <stdio.h>
#include "pico/stdlib.h"

static char line[STDIO_TEXT_PROTOCOL_LINE_SIZE];
static uint32_t line_length;
static bool line_overflow;
static command_t command;

void stdio_text_protocol_init(void)
{
    line_length = 0;
    line_overflow = false;
}

const char *stdio_text_protocol_handle_line(bool *truncated)
{
    int symbol = getchar_timeout_us(0);

    if (symbol == PICO_ERROR_TIMEOUT)
    {
        return NULL;
    }

    if (symbol == '\r' || symbol == '\n')
    {
        if (line_length == 0 && !line_overflow)
        {
            return NULL;
        }

        printf("\n");
        line[line_length] = '\0';
        *truncated = line_overflow;
        line_length = 0;
        line_overflow = false;
        return line;
    }

    if (symbol == 0x08 || symbol == 0x7f)
    {
        if (line_length > 0)
        {
            line_length--;
            line_overflow = false;
            printf("\b \b");
        }
        return NULL;
    }

    if (symbol < 0x20 || symbol > 0x7e)
    {
        return NULL;
    }

    if (line_length < STDIO_TEXT_PROTOCOL_LINE_SIZE - 1)
    {
        line[line_length] = (char)symbol;
        line_length++;
        putchar(symbol);
    }
    else
    {
        line_overflow = true;
    }

    return NULL;
}

static const command_t *read_command(bool keep_tail)
{
    bool overflow;
    if (stdio_text_protocol_handle_line(&overflow) == NULL)
        return NULL;

    command = (command_t){.truncated = overflow};
    char *word = line;
    while (*word != '\0')
    {
        if (*word == ' ')
        {
            ++word;
            continue;
        }
        if (command.name == NULL)
            command.name = word;
        else if (command.argc < STDIO_TEXT_PROTOCOL_MAX_ARGS)
            command.argv[command.argc++] = word;
        else
        {
            command.truncated = true;
            break;
        }

        while (*word != '\0' && *word != ' ')
            ++word;
        if (*word == ' ')
        {
            *word++ = '\0';
            if (keep_tail && command.argc == STDIO_TEXT_PROTOCOL_MAX_ARGS)
            {
                command.tail = word;
                break;
            }
        }
    }
    return command.name == NULL ? NULL : &command;
}

const command_t *stdio_text_protocol_handle(void)
{
    return read_command(false);
}

const command_t *stdio_text_protocol_handle_with_tail(void)
{
    return read_command(true);
}