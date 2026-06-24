#include "../include/ipc.h"
#include <dirent.h>
#include <stdio.h>

#define RAM_REQUIRED_MB 45

int main(void) {
    if (!ipc_request_ram(RAM_REQUIRED_MB)) return 1;
    DIR *d = opendir("/tmp/mozos_fs");
    struct dirent *e;
    puts("disk analyzer /tmp/mozos_fs:");
    while (d && (e = readdir(d))) puts(e->d_name);
    if (d) closedir(d);
    ipc_release_ram();
    return 0;
}
