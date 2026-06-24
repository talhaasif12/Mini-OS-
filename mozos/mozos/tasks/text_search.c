#include "../include/ipc.h"
#include <dirent.h>
#include <stdio.h>
#include <string.h>

#define RAM_REQUIRED_MB 50

int main(int argc, char **argv) {
    if (!ipc_request_ram(RAM_REQUIRED_MB)) return 1;
    const char *pattern = argc > 1 ? argv[1] : "mozos";
    const char *dir = argc > 2 ? argv[2] : ".";
    DIR *d = opendir(dir);
    struct dirent *e;
    while (d && (e = readdir(d))) {
        if (strstr(e->d_name, pattern)) {
            printf("match: %s\n", e->d_name);
        }
    }
    if (d) closedir(d);
    ipc_release_ram();
    return 0;
}
