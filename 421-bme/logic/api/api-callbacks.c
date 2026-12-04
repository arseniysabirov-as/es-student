#include "api/api-commands.h"
#include "bme280-driver.h"
#include "platform/platform.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- Разбор hex ---
static int hex_digit(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static bool read_byte(const char *text, uint8_t *byte)
{
    if (strlen(text) != 4 || text[0] != '0' || (text[1] != 'x' && text[1] != 'X')) {
        return false;
    }
    int high = hex_digit(text[2]);
    int low = hex_digit(text[3]);
    if (high < 0 || low < 0) return false;
    *byte = (uint8_t)(high * 16 + low);
    return true;
}

// --- Разбор десятичного числа ---
static bool read_decimal(const char *text, uint32_t max, uint32_t *value)
{
    if (*text == '+' || *text == '-') return false;
    char *end;
    errno = 0;
    unsigned long result = strtoul(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE || result > max) return false;
    *value = (uint32_t)result;
    return true;
}

// --- Имя статуса ---
static const char *status_name(bme280_status_t status)
{
    static const char *const names[] = {
        [BME280_OK] = "BME280_OK",
        [BME280_BAD_ARGUMENT] = "BME280_BAD_ARGUMENT",
        [BME280_IO_ERROR] = "BME280_IO_ERROR",
        [BME280_WRONG_DEVICE] = "BME280_WRONG_DEVICE",
        [BME280_TIMEOUT] = "BME280_TIMEOUT",
        [BME280_UNIMPLEMENTED] = "BME280_UNIMPLEMENTED",
        [BME280_NOT_INITIALIZED] = "BME280_NOT_INITIALIZED",
    };
    return names[status];
}

// --- Экземпляр датчика ---
static platform_bme_bus_t bus = {.address = 0x76};
static bme280_t sensor = {
    .interface = &bus,
    .read = platform_bme_read,
    .log = platform_bme_log,
    // write и time_us пока не нужны для этого задания, но можно задать заглушки
};

// --- Обработчики команд ---
static void bme_init(const command_t *command)
{
    if (command->argc > 1) {
        printf("%s\n", status_name(BME280_BAD_ARGUMENT));
        return;
    }
    if (command->argc == 1) {
        uint8_t addr;
        if (!read_byte(command->argv[0], &addr) || (addr != 0x76 && addr != 0x77)) {
            printf("%s\n", status_name(BME280_BAD_ARGUMENT));
            return;
        }
        bus.address = addr;
    }
    bme280_status_t status = bme280_init(&sensor);
    printf("%s\n", status_name(status));
}

static void bme_id(const command_t *command)
{
    if (command->argc != 0) {
        printf("%s\n", status_name(BME280_BAD_ARGUMENT));
        return;
    }
    bme280_status_t status = bme280_check_id(&sensor);
    printf("%s\n", status_name(status));
}

static void read_regs(const command_t *command)
{
    if (command->argc != 2) {
        printf("%s\n", status_name(BME280_BAD_ARGUMENT));
        return;
    }
    uint8_t reg;
    uint32_t length;
    if (!read_byte(command->argv[0], &reg) || !read_decimal(command->argv[1], 256 - reg, &length) || length == 0) {
        printf("%s\n", status_name(BME280_BAD_ARGUMENT));
        return;
    }

    uint8_t buffer[256];
    bme280_status_t status = bme280_read_reg(&sensor, reg, buffer, length);
    printf("%s", status_name(status));
    if (status == BME280_OK) {
        for (uint32_t i = 0; i < length; i++) {
            printf(" 0x%02X", buffer[i]);
        }
    }
    puts("");
}

extern const api_command_t api_commands[];
extern const uint32_t api_command_count;

// --- Таблица команд ---
const api_command_t api_commands[] = {
    {"bme_init", "[address]", bme_init},
    {"bme_id", "check chip ID", bme_id},
    {"read_regs", "<register> <count>", read_regs},
};

const uint32_t api_command_count = sizeof(api_commands) / sizeof(api_commands[0]);