#include "../include/ipc.h"
#include <signal.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#define RAM_REQUIRED_MB 30
static volatile sig_atomic_t run = 1;
static void stop_handler(int sig){(void)sig; run = 0;}

int main(void) {
    if (!ipc_request_ram(RAM_REQUIRED_MB)) return 1;
    signal(SIGTERM, stop_handler);
    while (run) {
        time_t now = time(NULL);
        char buf[64];
        strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", localtime(&now));
        printf("[clock] %s\n", buf);
        fflush(stdout);
        sleep(1);
    }
    ipc_release_ram();
    return 0;
}
