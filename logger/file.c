#include <assert.h>
#include <stdio.h>
#include <stdarg.h>

#include "logger/file.h"

static const char *LOG_PATH = "dbus.log";
static FILE *log_file = NULL;

void logger_file_handler(enum dbus_log_level level, char *fmt, va_list ap) {
    if (log_file == NULL) {
        log_file = fopen(LOG_PATH, "a");
        assert(log_file != NULL);
    }

    va_list args;
    va_copy(args, ap);
    vfprintf(log_file, fmt, args);
    fflush(log_file);
    va_end(args);
}
