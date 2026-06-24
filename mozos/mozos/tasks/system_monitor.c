#include "../include/ipc.h"
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define RAM_REQUIRED_MB 40
static volatile sig_atomic_t run = 1;
static void stop_handler(int sig){(void)sig; run = 0;}

int main(void) {
    if (!ipc_request_ram(RAM_REQUIRED_MB)) return 1;
    signal(SIGTERM, stop_handler);
    while (run) {
        FILE *fp = fopen("/proc/self/status", "r");
        char line[256];
        puts("[system_monitor] process stats:");
        if (fp) {
            while (fgets(line, sizeof(line), fp)) {
                if (strncmp(line, "VmRSS", 5) == 0 || strncmp(line, "Threads", 7) == 0) {
                    fputs(line, stdout);
                }
            }
            fclose(fp);
        }
        sleep(2);
    }
    ipc_release_ram();
    return 0;
}
