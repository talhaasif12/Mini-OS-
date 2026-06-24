#include "../include/ipc.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define RAM_REQUIRED_MB 50

int main(void) {
    if (!ipc_request_ram(RAM_REQUIRED_MB)) {
        fprintf(stderr, "[boot_screen] RAM DENIED - exiting\n");
        return 1;
    }
    const char *frames[] = {"m", "mo", "moz", "mozO", "mozOS"};
    for (int i = 0; i < 5; ++i) {
        printf("\rBooting %s", frames[i]);
        fflush(stdout);
        usleep(250000);
    }
    printf("\n");
    ipc_release_ram();
    return 0;
}
