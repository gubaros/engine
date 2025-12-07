#include "../include/config.h"
#include "../include/json_proto.h"
#include <sys/socket.h>
#include <sys/un.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

static int send_request(const char *socket_path, const char *json_request) {
    int sock = socket(AF_UNIX, SOCK_STREAM, 0);
    if (sock < 0) {
        fprintf(stderr, "socket() failed: %s\n", strerror(errno));
        return -1;
    }

    struct sockaddr_un addr;
    memset(&addr, 0, sizeof(addr));
    addr.sun_family = AF_UNIX;
    strncpy(addr.sun_path, socket_path, sizeof(addr.sun_path) - 1);

    if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        fprintf(stderr, "connect() failed: %s\n", strerror(errno));
        close(sock);
        return -1;
    }

    write(sock, json_request, strlen(json_request));
    write(sock, "\n", 1);

    char buf[4096];
    ssize_t n = read(sock, buf, sizeof(buf) - 1);
    if (n > 0) {
        buf[n] = '\0';
        printf("%s\n", buf);
    }

    close(sock);
    return 0;
}

int main(int argc, char *argv[]) {
    const char *socket_path = "/tmp/lift_daemon.sock";

    if (argc < 2) {
        fprintf(stderr, "Usage: %s <command> [socket_path]\n", argv[0]);
        fprintf(stderr, "Commands: ping, status, simulate-c152, simulate-b738\n");
        return 1;
    }

    if (argc >= 3) {
        socket_path = argv[2];
    }

    const char *cmd = argv[1];

    if (strcmp(cmd, "ping") == 0) {
        send_request(socket_path, "{\"type\":\"control\",\"command\":\"PING\"}");
    } else if (strcmp(cmd, "status") == 0) {
        send_request(socket_path, "{\"type\":\"control\",\"command\":\"STATUS\"}");
    } else if (strcmp(cmd, "simulate-c152") == 0) {
        send_request(socket_path,
                     "{\"type\":\"simulate\",\"aircraft_icao\":\"C152\",\"rho\":1.225,"
                     "\"thrust_N\":2000.0,\"alpha_deg\":5.0,\"dt\":0.01,\"total_time\":5.0,"
                     "\"initial_state\":{\"x\":0.0,\"z\":0.0,\"vx\":60.0,\"vz\":0.0}}");
    } else if (strcmp(cmd, "simulate-b738") == 0) {
        send_request(socket_path,
                     "{\"type\":\"simulate\",\"aircraft_icao\":\"B738\",\"rho\":1.225,"
                     "\"thrust_N\":100000.0,\"alpha_deg\":3.0,\"dt\":0.01,\"total_time\":10.0,"
                     "\"initial_state\":{\"x\":0.0,\"z\":0.0,\"vx\":200.0,\"vz\":0.0}}");
    } else {
        fprintf(stderr, "Unknown command: %s\n", cmd);
        return 1;
    }

    return 0;
}

