#include "../include/daemon.h"
#include "../include/utils.h"
#include <unistd.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <fcntl.h>

int daemonize(void) {
    pid_t pid = fork();
    if (pid < 0) {
        log_error("First fork failed");
        return -1;
    }
    if (pid > 0) {
        exit(0);
    }

    if (setsid() < 0) {
        log_error("setsid failed");
        return -1;
    }

    pid = fork();
    if (pid < 0) {
        log_error("Second fork failed");
        return -1;
    }
    if (pid > 0) {
        exit(0);
    }

    umask(0);

    if (chdir("/") < 0) {
        log_error("chdir to / failed");
        return -1;
    }

    int fd = open("/dev/null", O_RDWR);
    if (fd < 0) {
        log_error("Cannot open /dev/null");
        return -1;
    }
    dup2(fd, STDIN_FILENO);
    dup2(fd, STDOUT_FILENO);
    dup2(fd, STDERR_FILENO);
    if (fd > 2) close(fd);

    return 0;
}

