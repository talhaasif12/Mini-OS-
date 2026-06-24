#include "../include/ipc.h"
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define RAM_REQUIRED_MB 70

int main(void) {
    if (!ipc_request_ram(RAM_REQUIRED_MB)) return 1;
    mkdir("/tmp/mozos_fs", 0777);
    char cmd[128];
    puts("file_manager: ls/mkdir/touch/rm/exit");
    while (fgets(cmd, sizeof(cmd), stdin)) {
        if (strncmp(cmd, "exit", 4) == 0) break;
        if (strncmp(cmd, "ls", 2) == 0) {
            DIR *d = opendir("/tmp/mozos_fs");
            struct dirent *e;
            while (d && (e = readdir(d))) puts(e->d_name);
            if (d) closedir(d);
        }
    }
    ipc_release_ram();
    return 0;
}
