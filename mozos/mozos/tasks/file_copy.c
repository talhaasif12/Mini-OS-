#include "../include/ipc.h"
#include <stdio.h>

#define RAM_REQUIRED_MB 60

int main(void) {
    if (!ipc_request_ram(RAM_REQUIRED_MB)) return 1;
    int pcts[] = {0, 25, 50, 75, 100};
    for (int i = 0; i < 5; ++i) {
        ipc_send_progress(pcts[i]);
        printf("copy progress %d%%\n", pcts[i]);
    }
    ipc_release_ram();
    return 0;
}
