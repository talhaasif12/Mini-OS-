#include "../include/ipc.h"
#include <stdio.h>
#include <unistd.h>

#define RAM_REQUIRED_MB 50

int main(void) {
    if (!ipc_request_ram(RAM_REQUIRED_MB)) return 1;
    puts("Now playing...");
    for (int i = 0; i < 3; ++i) {
        printf("\a");
        fflush(stdout);
        usleep(500000);
    }
    ipc_release_ram();
    return 0;
}
