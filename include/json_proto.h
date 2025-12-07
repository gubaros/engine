#ifndef JSON_PROTO_H
#define JSON_PROTO_H

#include "physics.h"

#define MAX_JSON_SIZE 4096
#define MAX_COMMAND 32

typedef enum {
    MSG_UNKNOWN,
    MSG_CONTROL,
    MSG_SIMULATE
} MessageType;

typedef enum {
    CMD_UNKNOWN,
    CMD_PING,
    CMD_RELOAD_CONFIG,
    CMD_SHUTDOWN,
    CMD_STATUS
} ControlCommand;

typedef struct {
    MessageType type;
    union {
        struct {
            ControlCommand command;
        } control;
        SimulationInput simulate;
    } data;
} Message;

typedef struct {
    int status;
    char error_msg[256];
    union {
        struct {
            double uptime;
            int connections;
        } status_info;
        SimulationResult sim_result;
    } data;
} Response;

int json_parse_message(const char *json_str, Message *msg);
int json_build_response(const Response *resp, char *json_str, size_t max_size);
int json_build_simulate_response(const SimulationResult *result, char *json_str, size_t max_size);

#endif

