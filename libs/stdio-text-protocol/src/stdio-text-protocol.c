#include "stdio-text-protocol/stdio-text-protocol.h"

#include <stdio.h>
#include "pico/stdlib.h"

static char line[STDIO_TEXT_PROTOCOL_QUOTED_LINE_SIZE];
static uint32_t line_length;
static bool line_overflow;
static command_t command;

void stdio_text_protocol_init(void)
{
    line_length = 0;
    line_overflow = false;
}

static const char *read_line(size_t capacity, bool *truncated)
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
        if (line_overflow && capacity == STDIO_TEXT_PROTOCOL_QUOTED_LINE_SIZE)
        {
            return NULL;
        }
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

    if (line_length < capacity - 1)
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

const char *stdio_text_protocol_handle_line(bool *truncated)
{
    return read_line(STDIO_TEXT_PROTOCOL_LINE_SIZE, truncated);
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

static bool read_quoted_word(char **read, char **write)
{
    ++*read;
    while (**read != '"' && **read != '\0')
    {
        if (**read == '\\')
        {
            ++*read;
            if (**read != '\\' && **read != '"')
            {
                return false;
            }
        }
        *(*write)++ = *(*read)++;
    }

    if (**read != '"')
    {
        return false;
    }
    ++*read;
    return **read == ' ' || **read == '\0';
}

const command_t *stdio_text_protocol_handle_quoted(bool *invalid_quotes)
{
    bool overflow;
    *invalid_quotes = false;
    if (read_line(sizeof line, &overflow) == NULL)
    {
        return NULL;
    }

    command = (command_t){.truncated = overflow};
    if (overflow)
    {
        return &command;
    }

    char *read = line;
    char *write = line;
    while (*read == ' ')
    {
        ++read;
    }

    while (*read != '\0')
    {
        const char *word = write;
        if (command.name == NULL)
        {
            command.name = word;
        }
        else if (command.argc < STDIO_TEXT_PROTOCOL_QUOTED_MAX_ARGS)
        {
            command.argv[command.argc++] = word;
        }
        else
        {
            command.truncated = true;
            break;
        }

        if (*read == '"')
        {
            if (!read_quoted_word(&read, &write))
            {
                *invalid_quotes = true;
                return NULL;
            }
        }
        else
        {
            while (*read != ' ' && *read != '\0')
            {
                if (*read == '"')
                {
                    *invalid_quotes = true;
                    return NULL;
                }
                *write++ = *read++;
            }
        }

        while (*read == ' ')
        {
            ++read;
        }
        *write++ = '\0';
    }
    return command.name == NULL ? NULL : &command;
}