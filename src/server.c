#include "../include/server.h"
#include "../include/json_proto.h"
#include "../include/physics.h"
#include "../include/aircraft_db.h"
#include "../include/utils.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <time.h>

static int server_fd = -1;
static int shutdown_flag = 0;
static time_t start_time = 0;
static int connection_count = 0;

static int handle_control(const Message *msg, Response *resp) {
    switch (msg->data.control.command) {
        case CMD_PING:
            resp->status = 0;
            strcpy(resp->error_msg, "");
            return 0;
        case CMD_SHUTDOWN:
            shutdown_flag = 1;
            resp->status = 0;
            strcpy(resp->error_msg, "");
            return 0;
        case CMD_STATUS:
            resp->status = 0;
            resp->data.status_info.uptime = difftime(time(NULL), start_time);
            resp->data.status_info.connections = connection_count;
            return 0;
        case CMD_RELOAD_CONFIG:
            resp->status = 0;
            strcpy(resp->error_msg, "");
            return 0;
        default:
            resp->status = -1;
            strcpy(resp->error_msg, "Unknown command");
            return -1;
    }
}

static int handle_simulate(const Message *msg, Response *resp) {
    AircraftCharacteristics ac;
    if (aircraft_db_get(msg->data.simulate.aircraft_icao, &ac) < 0) {
        resp->status = -1;
        snprintf(resp->error_msg, sizeof(resp->error_msg), "Unknown aircraft: %s",
                 msg->data.simulate.aircraft_icao);
        return -1;
    }

    SimulationResult result;
    if (simulate(&msg->data.simulate, &ac, &result) < 0) {
        resp->status = -1;
        strcpy(resp->error_msg, "Simulation failed");
        return -1;
    }

    resp->status = 0;
    resp->data.sim_result = result;
    return 0;
}

static int process_request(int client_fd) {
    char buf[4096];
    ssize_t n = read(client_fd, buf, sizeof(buf) - 1);
    if (n <= 0) return -1;
    buf[n] = '\0';

    char *line = strtok(buf, "\n");
    if (!line) return -1;

    Message msg;
    if (json_parse_message(line, &msg) < 0) {
        Response resp = {.status = -1};
        strcpy(resp.error_msg, "Parse error");
        char json_resp[4096];
        json_build_response(&resp, json_resp, sizeof(json_resp));
        write(client_fd, json_resp, strlen(json_resp));
        write(client_fd, "\n", 1);
        return -1;
    }

    Response resp = {0};
    int ret = 0;

    if (msg.type == MSG_CONTROL) {
        ret = handle_control(&msg, &resp);
    } else if (msg.type == MSG_SIMULATE) {
        ret = handle_simulate(&msg, &resp);
    } else {
        resp.status = -1;
        strcpy(resp.error_msg, "Unknown message type");
        ret = -1;
    }

    char json_resp[4096];
    if (msg.type == MSG_SIMULATE && resp.status == 0) {
        json_build_simulate_response(&resp.data.sim_result, json_resp, sizeof(json_resp));
    } else if (msg.type == MSG_CONTROL && msg.data.control.command == CMD_STATUS && resp.status == 0) {
        snprintf(json_resp, sizeof(json_resp),
                "{\"status\":\"ok\",\"uptime\":%.1f,\"connections\":%d}",
                resp.data.status_info.uptime, resp.data.status_info.connections);
    } else {
        json_build_response(&resp, json_resp, sizeof(json_resp));
    }
    write(client_fd, json_resp, strlen(json_resp));
    write(client_fd, "\n", 1);

    return ret;
}

int server_run(const Config *cfg) {
    start_time = time(NULL);
    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, cfg->socket_path, sizeof(addr.sun_path) - 1);

    unlink(cfg->socket_path);

    server_fd = socket(AF_UNIX, SOCK_STREAM, 0);
    if (server_fd < 0) {
        log_error("socket() failed: %s", strerror(errno));
        return -1;
    }

    if (bind(server_fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        log_error("bind() failed: %s", strerror(errno));
        close(server_fd);
        return -1;
    }

    if (listen(server_fd, 5) < 0) {
        log_error("listen() failed: %s", strerror(errno));
        close(server_fd);
        return -1;
    }

    log_info("Server listening on %s", cfg->socket_path);

    while (!shutdown_flag) {
        int client_fd = accept(server_fd, NULL, NULL);
        if (client_fd < 0) {
            if (shutdown_flag) break;
            log_error("accept() failed: %s", strerror(errno));
            continue;
        }

        connection_count++;
        process_request(client_fd);
        close(client_fd);
    }

    close(server_fd);
    unlink(cfg->socket_path);
    return 0;
}

void server_shutdown(void) {
    shutdown_flag = 1;
}

