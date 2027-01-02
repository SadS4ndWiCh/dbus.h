#ifndef __DBUS_LOGGER_FILE_H
#define __DBUS_LOGGER_FILE_H

#include <stdarg.h>

#include "dbus.h"

void logger_file_handler(enum dbus_log_level level, char *fmt, va_list args);

#endif
