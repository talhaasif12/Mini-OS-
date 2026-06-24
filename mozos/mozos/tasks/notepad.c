#include "../include/ipc.h"
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#define RAM_REQUIRED_MB 80
static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static int running = 1;
static FILE *gfile;

static void *autosave(void *arg) {
    (void)arg;
    while (running) {
        sleep(30);
        pthread_mutex_lock(&mu);
        if (gfile) fflush(gfile);
        pthread_mutex_unlock(&mu);
    }
    return NULL;
}

int main(void) {
    if (!ipc_request_ram(RAM_REQUIRED_MB)) return 1;
    gfile = fopen("/tmp/mozos_notepad.txt", "a+");
    if (!gfile) return 1;
    pthread_t t; pthread_create(&t, NULL, autosave, NULL);

    char buf[256];
    puts("notepad: type lines, Ctrl-D to exit");
    while (fgets(buf, sizeof(buf), stdin)) {
        pthread_mutex_lock(&mu);
        fputs(buf, gfile);
        pthread_mutex_unlock(&mu);
    }
    running = 0;
    pthread_join(t, NULL);
    fclose(gfile);
    ipc_release_ram();
    return 0;
}
