#ifndef MOZOS_LOGGER_H
#define MOZOS_LOGGER_H

#include <semaphore.h>

#define LOG_FILE "/tmp/mozos_log.txt"

extern sem_t *log_sem;

void logger_write(const char *fmt, ...);
void logger_dump(void);

#endif
