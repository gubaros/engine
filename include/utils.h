#ifndef UTILS_H
#define UTILS_H

#include <stdarg.h>

typedef enum {
    LOG_DEBUG,
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR
} LogLevel;

void log_set_level(LogLevel level);
void log_msg(LogLevel level, const char *fmt, ...);
void log_error(const char *fmt, ...);
void log_info(const char *fmt, ...);
void log_warn(const char *fmt, ...);
void log_debug(const char *fmt, ...);

#endif

