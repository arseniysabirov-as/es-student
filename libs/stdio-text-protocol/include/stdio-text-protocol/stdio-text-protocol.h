#pragma once

#include <stdbool.h>
#include <stdint.h>

#define STDIO_TEXT_PROTOCOL_LINE_SIZE 64
#define STDIO_TEXT_PROTOCOL_MAX_ARGS 4
#define STDIO_TEXT_PROTOCOL_QUOTED_LINE_SIZE 128
#define STDIO_TEXT_PROTOCOL_QUOTED_MAX_ARGS 8

typedef struct
{
    const char *name;
    uint32_t argc;
    const char *argv[STDIO_TEXT_PROTOCOL_QUOTED_MAX_ARGS];

    bool truncated;

    const char *tail;
} command_t;

void stdio_text_protocol_init(void);

const command_t *stdio_text_protocol_handle(void);

const command_t *stdio_text_protocol_handle_with_tail(void);

const command_t *stdio_text_protocol_handle_quoted(bool *invalid_quotes);

const char *stdio_text_protocol_handle_line(bool *truncated);