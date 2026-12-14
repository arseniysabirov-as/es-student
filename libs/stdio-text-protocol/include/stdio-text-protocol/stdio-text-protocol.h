#pragma once

#include <stdbool.h>
#include <stddef.h>

#define STDIO_TEXT_PROTOCOL_MAX_ARGS 4
#define STDIO_TEXT_PROTOCOL_MAX_LINE 63

typedef struct
{
    const char *name;
    int argc;
    char *argv[STDIO_TEXT_PROTOCOL_MAX_ARGS];
    const char *tail;
    bool truncated;
} command_t;

void stdio_text_protocol_init(void);
const command_t *stdio_text_protocol_handle(void);
const command_t *stdio_text_protocol_handle_with_tail(void);