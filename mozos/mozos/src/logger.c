#include "../include/logger.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

sem_t *log_sem = NULL;

void logger_write(const char *fmt, ...) {
    if (log_sem != NULL) {
        sem_wait(log_sem);
    }

    FILE *fp = fopen(LOG_FILE, "a");
    if (fp != NULL) {
        time_t now = time(NULL);
        struct tm tm_now;
        localtime_r(&now, &tm_now);

        char msg[512];
        va_list args;
        va_start(args, fmt);
        vsnprintf(msg, sizeof(msg), fmt, args);
        va_end(args);

        fprintf(fp, "[%02d:%02d:%02d] %s\n", tm_now.tm_hour, tm_now.tm_min, tm_now.tm_sec, msg);
        fclose(fp);
    }

    if (log_sem != NULL) {
        sem_post(log_sem);
    }
}

void logger_dump(void) {
    FILE *fp = fopen(LOG_FILE, "r");
    if (fp == NULL) {
        puts("log file not found");
        return;
    }

    char lines[256][512];
    int count = 0;
    while (fgets(lines[count % 256], sizeof(lines[0]), fp) != NULL) {
        count++;
    }
    fclose(fp);

    int start = count > 20 ? count - 20 : 0;
    for (int i = start; i < count; ++i) {
        fputs(lines[i % 256], stdout);
    }
}
