#include "../include/config.h"
#include "../include/daemon.h"
#include "../include/server.h"
#include "../include/aircraft_db.h"
#include "../include/utils.h"
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    const char *config_path = "config/config.json";
    int daemonize_flag = 1;

    int opt;
    while ((opt = getopt(argc, argv, "c:f")) != -1) {
        switch (opt) {
            case 'c':
                config_path = optarg;
                break;
            case 'f':
                daemonize_flag = 0;
                break;
            default:
                fprintf(stderr, "Usage: %s [-c config.json] [-f]\n", argv[0]);
                fprintf(stderr, "  -c: config file path\n");
                fprintf(stderr, "  -f: run in foreground (don't daemonize)\n");
                return 1;
        }
    }

    Config cfg;
    if (config_load(config_path, &cfg) < 0) {
        log_error("Failed to load config");
        return 1;
    }
    config_print(&cfg);

    aircraft_db_init_defaults();
    aircraft_db_load_from_config(config_path);

    if (daemonize_flag) {
        if (daemonize() < 0) {
            log_error("Failed to daemonize");
            return 1;
        }
    }

    log_info("Starting lift daemon");

    if (server_run(&cfg) < 0) {
        log_error("Server failed");
        return 1;
    }

    return 0;
}

