#include <stdio.h>
#include <stdarg.h>
#include <assert.h>

#include "logger/file.h"

static const char *LOG_PATH = "dbus.log";
static FILE *log_file = NULL;

void logger_file_handler(enum dbus_log_level level, char *fmt, va_list ap) {
    if (log_file == NULL) {
        log_file = fopen(LOG_PATH, "a");
        assert(log_file != NULL);
    }

    const char *prefix = NULL;
    switch (level) {
        case DBUS_LOG_INFO: prefix = "[INFO]"; break;
        case DBUS_LOG_WARNING: prefix = "[WARNING]"; break;
        case DBUS_LOG_ERROR: prefix = "[ERROR]"; break;
        default: return;
    }

    size_t mark = dbus_temp_save();
    char *str = dbus_temp_vsnprintf(fmt, ap);

    va_list args;
    va_copy(args, ap);
    fprintf(log_file, "%s: %s\n", prefix, str);
    fflush(log_file);
    va_end(args);

    dbus_temp_rewind(mark);
}
