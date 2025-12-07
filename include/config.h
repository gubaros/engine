#ifndef CONFIG_H
#define CONFIG_H

#define MAX_SOCKET_PATH 256
#define MAX_LOG_LEVEL 16
#define MAX_AIRCRAFT_TYPES 32
#define MAX_CL_POINTS 32

typedef struct {
    char socket_path[MAX_SOCKET_PATH];
    double time_step;
    double default_simulation_time;
    char log_level[MAX_LOG_LEVEL];
} Config;

int config_load(const char *path, Config *cfg);
void config_print(const Config *cfg);

#endif

