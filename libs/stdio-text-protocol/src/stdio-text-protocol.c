#include "stdio-text-protocol/stdio-text-protocol.h"

#include <stdio.h>
#include <string.h>

static command_t command;
static char work_buffer[STDIO_TEXT_PROTOCOL_MAX_LINE + 1];

void stdio_text_protocol_init(void)
{
    memset(&command, 0, sizeof command);
    memset(work_buffer, 0, sizeof work_buffer);
}

static const command_t *parse_line(char *line)
{
    memset(&command, 0, sizeof command);

    char *p = line;
    while (*p == ' ') p++;

    if (*p == '\0') {
        return NULL;
    }

    /* Имя команды */
    command.name = p;
    while (*p != '\0' && *p != ' ') p++;
    if (*p == ' ') { *p++ = '\0'; while (*p == ' ') p++; }

    /* До 4 аргументов */
    while (*p != '\0' && command.argc < STDIO_TEXT_PROTOCOL_MAX_ARGS) {
        command.argv[command.argc++] = p;
        while (*p != '\0' && *p != ' ') p++;
        if (*p == ' ') { *p++ = '\0'; while (*p == ' ') p++; }
    }

    /* Остаток строки после 4-го аргумента — в tail */
    if (*p != '\0') {
        command.tail = p;
    }

    return &command;
}

const command_t *stdio_text_protocol_handle_with_tail(void)
{
    size_t len = 0;
    bool overflow = false;
    int ch;

    while (1) {
        ch = getchar();
        if (ch == EOF) {
            return NULL;
        }
        if (ch == '\n' || ch == '\r') {
            if (len == 0 && !overflow) {
                continue;
            }
            break;
        }
        if (len < STDIO_TEXT_PROTOCOL_MAX_LINE) {
            work_buffer[len++] = (char)ch;
        } else {
            overflow = true;
        }
    }
    work_buffer[len] = '\0';

    const command_t *result = parse_line(work_buffer);
    if (result == NULL) {
        return NULL;
    }

    command.truncated = overflow;
    return result;
}

const command_t *stdio_text_protocol_handle(void)
{
    return stdio_text_protocol_handle_with_tail();
}