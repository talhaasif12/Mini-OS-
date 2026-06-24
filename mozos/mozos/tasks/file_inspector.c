#include "../include/ipc.h"
#include <stdio.h>
#include <sys/stat.h>

#define RAM_REQUIRED_MB 40

int main(int argc, char **argv) {
    if (!ipc_request_ram(RAM_REQUIRED_MB)) return 1;
    const char *path = argc > 1 ? argv[1] : "/tmp/mozos_notepad.txt";
    struct stat st;
    if (stat(path, &st) == 0) {
        printf("file=%s size=%ld mode=%o\n", path, (long)st.st_size, st.st_mode & 0777);
    } else {
        perror("stat");
    }
    ipc_release_ram();
    return 0;
}
