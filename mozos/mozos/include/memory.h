#ifndef MOZOS_MEMORY_H
#define MOZOS_MEMORY_H

#include "process.h"
#include <sys/types.h>

#define RAM_BLOCK_SIZE_MB  10
#define MAX_RAM_BLOCKS     512

extern int  ram_total_mb;
extern int  ram_used_mb;
extern int  ram_allocation_table[MAX_RAM_BLOCKS];
extern long hdd_total_mb;
extern long hdd_used_mb;

void memory_init(int total_ram_mb, long total_hdd_mb);
int  memory_request(pid_t pid, int mb_needed);
void memory_free(int block_index);
void memory_print_status(void);
void memory_print_allocation_table(void);

int  hdd_write(long size_mb);
void hdd_free(long size_mb);
void hdd_print_status(void);

#endif
