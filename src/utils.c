#include "../include/utils.h"
#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <string.h>

static LogLevel current_level = LOG_INFO;

static const char *level_str(LogLevel level) {
    switch (level) {
        case LOG_DEBUG: return "DEBUG";
        case LOG_INFO:  return "INFO";
        case LOG_WARN:  return "WARN";
        case LOG_ERROR: return "ERROR";
        default: return "UNKNOWN";
    }
}

void log_set_level(LogLevel level) {
    current_level = level;
}

void log_msg(LogLevel level, const char *fmt, ...) {
    if (level < current_level) return;

    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);
    char time_str[64];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", tm_info);

    fprintf(stderr, "[%s] [%s] ", time_str, level_str(level));

    va_list args;
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);

    fprintf(stderr, "\n");
}

void log_error(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    log_msg(LOG_ERROR, fmt, args);
    va_end(args);
}

void log_info(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    log_msg(LOG_INFO, fmt, args);
    va_end(args);
}

void log_warn(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    log_msg(LOG_WARN, fmt, args);
    va_end(args);
}

void log_debug(const char *fmt, ...) {
    va_list args;
    va_start(args, fmt);
    log_msg(LOG_DEBUG, fmt, args);
    va_end(args);
}

