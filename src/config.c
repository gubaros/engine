#include "../include/config.h"
#include "../include/utils.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static void skip_whitespace(const char **p) {
    while (**p && isspace(**p)) (*p)++;
}

static int parse_string(const char **p, char *out, size_t max_len) {
    skip_whitespace(p);
    if (**p != '"') return 0;
    (*p)++;
    size_t i = 0;
    while (**p && **p != '"' && i < max_len - 1) {
        out[i++] = **p;
        (*p)++;
    }
    if (**p != '"') return 0;
    out[i] = '\0';
    (*p)++;
    return 1;
}

static int parse_double(const char **p, double *out) {
    skip_whitespace(p);
    char *end;
    *out = strtod(*p, &end);
    if (end == *p) return 0;
    *p = end;
    return 1;
}

static int find_key(const char **p, const char *key) {
    skip_whitespace(p);
    if (**p != '"') return 0;
    (*p)++;
    size_t key_len = strlen(key);
    if (strncmp(*p, key, key_len) != 0) return 0;
    (*p) += key_len;
    if (**p != '"') return 0;
    (*p)++;
    skip_whitespace(p);
    if (**p != ':') return 0;
    (*p)++;
    return 1;
}

int config_load(const char *path, Config *cfg) {
    FILE *f = fopen(path, "r");
    if (!f) {
        log_error("Cannot open config file: %s", path);
        return -1;
    }

    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *buf = malloc(size + 1);
    if (!buf) {
        fclose(f);
        return -1;
    }
    fread(buf, 1, size, f);
    buf[size] = '\0';
    fclose(f);

    const char *p = buf;
    memset(cfg, 0, sizeof(Config));
    strcpy(cfg->socket_path, "/tmp/lift_daemon.sock");
    cfg->time_step = 0.01;
    cfg->default_simulation_time = 10.0;
    strcpy(cfg->log_level, "info");

    p = buf;
    if (find_key(&p, "socket_path")) {
        parse_string(&p, cfg->socket_path, MAX_SOCKET_PATH);
    }
    p = buf;
    if (find_key(&p, "time_step")) {
        parse_double(&p, &cfg->time_step);
    }
    p = buf;
    if (find_key(&p, "default_simulation_time")) {
        parse_double(&p, &cfg->default_simulation_time);
    }
    p = buf;
    if (find_key(&p, "logging")) {
        skip_whitespace(&p);
        if (*p == '{') {
            p++;
            if (find_key(&p, "level")) {
                parse_string(&p, cfg->log_level, MAX_LOG_LEVEL);
            }
        }
    }

    free(buf);
    return 0;
}

void config_print(const Config *cfg) {
    log_info("Config: socket_path=%s, time_step=%.3f, default_time=%.1f, log_level=%s",
             cfg->socket_path, cfg->time_step, cfg->default_simulation_time, cfg->log_level);
}

