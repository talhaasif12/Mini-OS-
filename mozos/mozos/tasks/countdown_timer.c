#include "../include/ipc.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define RAM_REQUIRED_MB 25

int main(int argc, char **argv) {
    if (!ipc_request_ram(RAM_REQUIRED_MB)) return 1;
    int sec = argc > 1 ? atoi(argv[1]) : 5;
    for (int i = sec; i >= 0; --i) {
        printf("%d\n", i);
        sleep(1);
    }
    puts("TIMER DONE!");
    ipc_release_ram();
    return 0;
}
