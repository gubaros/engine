#include "../include/json_proto.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

static void skip_whitespace(const char **p) {
    while (**p && isspace(**p)) (*p)++;
}

static int find_key_value(const char *json, const char *key, char *value, size_t max_len) {
    char search[256];
    snprintf(search, sizeof(search), "\"%s\"", key);
    const char *pos = strstr(json, search);
    if (!pos) return 0;
    
    pos += strlen(search);
    skip_whitespace(&pos);
    if (*pos != ':') return 0;
    pos++;
    skip_whitespace(&pos);
    
    if (*pos == '"') {
        pos++;
        size_t i = 0;
        while (*pos && *pos != '"' && i < max_len - 1) {
            if (*pos == '\\' && *(pos + 1) == '"') {
                value[i++] = '"';
                pos += 2;
            } else {
                value[i++] = *pos++;
            }
        }
        value[i] = '\0';
        return 1;
    }
    return 0;
}

static int find_key_double(const char *json, const char *key, double *value) {
    char search[256];
    snprintf(search, sizeof(search), "\"%s\"", key);
    const char *pos = strstr(json, search);
    if (!pos) return 0;
    
    pos += strlen(search);
    skip_whitespace(&pos);
    if (*pos != ':') return 0;
    pos++;
    skip_whitespace(&pos);
    
    char *end;
    *value = strtod(pos, &end);
    if (end == pos) return 0;
    return 1;
}

static int find_nested_double(const char *json, const char *outer_key, const char *inner_key, double *value) {
    char search[256];
    snprintf(search, sizeof(search), "\"%s\"", outer_key);
    const char *pos = strstr(json, search);
    if (!pos) return 0;
    
    pos += strlen(search);
    skip_whitespace(&pos);
    if (*pos != ':') return 0;
    pos++;
    skip_whitespace(&pos);
    if (*pos != '{') return 0;
    pos++;
    
    char inner_search[256];
    snprintf(inner_search, sizeof(inner_search), "\"%s\"", inner_key);
    const char *inner_pos = strstr(pos, inner_search);
    if (!inner_pos) return 0;
    
    inner_pos += strlen(inner_search);
    skip_whitespace(&inner_pos);
    if (*inner_pos != ':') return 0;
    inner_pos++;
    skip_whitespace(&inner_pos);
    
    char *end;
    *value = strtod(inner_pos, &end);
    if (end == inner_pos) return 0;
    return 1;
}

int json_parse_message(const char *json_str, Message *msg) {
    memset(msg, 0, sizeof(Message));
    
    char type_str[32];
    if (!find_key_value(json_str, "type", type_str, sizeof(type_str))) {
        return -1;
    }
    
    if (strcmp(type_str, "control") == 0) {
        msg->type = MSG_CONTROL;
        char cmd_str[32];
        if (!find_key_value(json_str, "command", cmd_str, sizeof(cmd_str))) {
            return -1;
        }
        if (strcmp(cmd_str, "PING") == 0) {
            msg->data.control.command = CMD_PING;
        } else if (strcmp(cmd_str, "SHUTDOWN") == 0) {
            msg->data.control.command = CMD_SHUTDOWN;
        } else if (strcmp(cmd_str, "STATUS") == 0) {
            msg->data.control.command = CMD_STATUS;
        } else if (strcmp(cmd_str, "RELOAD_CONFIG") == 0) {
            msg->data.control.command = CMD_RELOAD_CONFIG;
        } else {
            msg->data.control.command = CMD_UNKNOWN;
        }
    } else if (strcmp(type_str, "simulate") == 0) {
        msg->type = MSG_SIMULATE;
        SimulationInput *sim = &msg->data.simulate;
        memset(sim, 0, sizeof(SimulationInput));
        
        strcpy(sim->aircraft_icao, "");
        sim->rho = 1.225;
        sim->thrust_N = 0.0;
        sim->alpha_deg = 0.0;
        sim->dt = 0.01;
        sim->total_time = 10.0;
        sim->initial_state.x = 0.0;
        sim->initial_state.z = 0.0;
        sim->initial_state.vx = 0.0;
        sim->initial_state.vz = 0.0;
        
        find_key_value(json_str, "aircraft_icao", sim->aircraft_icao, sizeof(sim->aircraft_icao));
        find_key_double(json_str, "rho", &sim->rho);
        find_key_double(json_str, "thrust_N", &sim->thrust_N);
        find_key_double(json_str, "alpha_deg", &sim->alpha_deg);
        find_key_double(json_str, "dt", &sim->dt);
        find_key_double(json_str, "total_time", &sim->total_time);
        
        find_nested_double(json_str, "initial_state", "x", &sim->initial_state.x);
        find_nested_double(json_str, "initial_state", "z", &sim->initial_state.z);
        find_nested_double(json_str, "initial_state", "vx", &sim->initial_state.vx);
        find_nested_double(json_str, "initial_state", "vz", &sim->initial_state.vz);
    } else {
        msg->type = MSG_UNKNOWN;
        return -1;
    }
    
    return 0;
}

int json_build_response(const Response *resp, char *json_str, size_t max_size) {
    if (resp->status == 0) {
        return snprintf(json_str, max_size, "{\"status\":\"ok\"}");
    } else {
        return snprintf(json_str, max_size, "{\"status\":\"error\",\"error\":\"%s\"}",
                        resp->error_msg);
    }
}

int json_build_simulate_response(const SimulationResult *result, char *json_str, size_t max_size) {
    return snprintf(json_str, max_size,
                    "{\"status\":\"ok\",\"final_state\":{\"x\":%.3f,\"z\":%.3f,\"vx\":%.3f,\"vz\":%.3f},"
                    "\"max_lift_N\":%.3f,\"min_speed_mps\":%.3f,\"time_elapsed\":%.3f}",
                    result->final_state.x, result->final_state.z,
                    result->final_state.vx, result->final_state.vz,
                    result->max_lift_N, result->min_speed_mps, result->time_elapsed);
}
