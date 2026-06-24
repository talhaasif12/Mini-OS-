#include "../include/ipc.h"
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define RAM_REQUIRED_MB 30

int main(void) {
    if (!ipc_request_ram(RAM_REQUIRED_MB)) return 1;
    FILE *fp = fopen("/tmp/mozos_ptable", "r");
    int pid;
    while (fp && fscanf(fp, "%d", &pid) == 1) {
        kill(pid, SIGTERM);
    }
    if (fp) fclose(fp);
    sleep(2);
    ipc_destroy();
    ipc_release_ram();
    return 0;
}
