#include "../include/memory.h"
#include "../include/logger.h"

#include <math.h>
#include <semaphore.h>
#include <stdio.h>
#include <string.h>

int  ram_total_mb = 0;
int  ram_used_mb = 0;
int  ram_allocation_table[MAX_RAM_BLOCKS];
long hdd_total_mb = 0;
long hdd_used_mb = 0;

static sem_t *ram_sem = NULL;
static sem_t *hdd_sem = NULL;

void memory_init(int total_ram_mb, long total_hdd_mb) {
    ram_total_mb = total_ram_mb;
    ram_used_mb = 0;
    hdd_total_mb = total_hdd_mb;
    hdd_used_mb = 0;

    for (int i = 0; i < MAX_RAM_BLOCKS; ++i) {
        ram_allocation_table[i] = -1;
    }

    ram_sem = sem_open(SEM_RAM_NAME, 0);
    hdd_sem = sem_open(SEM_HDD_NAME, 0);
}

int memory_request(pid_t pid, int mb_needed) {
    if (ram_sem == NULL) {
        ram_sem = sem_open(SEM_RAM_NAME, 0);
    }

    sem_wait(ram_sem);
    int blocks_needed = (mb_needed + RAM_BLOCK_SIZE_MB - 1) / RAM_BLOCK_SIZE_MB;
    int first_block = -1;

    int free_count = 0;
    for (int i = 0; i < MAX_RAM_BLOCKS; ++i) {
        if (ram_allocation_table[i] == -1) {
            free_count++;
        }
    }

    if (free_count < blocks_needed || ram_used_mb + mb_needed > ram_total_mb) {
        sem_post(ram_sem);
        logger_write("RAM DENIED pid=%d request=%dMB", (int)pid, mb_needed);
        return -1;
    }

    for (int i = 0; i < MAX_RAM_BLOCKS && blocks_needed > 0; ++i) {
        if (ram_allocation_table[i] == -1) {
            if (first_block < 0) {
                first_block = i;
            }
            ram_allocation_table[i] = (int)pid;
            blocks_needed--;
        }
    }

    ram_used_mb += mb_needed;
    sem_post(ram_sem);

    logger_write("RAM GRANTED pid=%d request=%dMB first_block=%d", (int)pid, mb_needed, first_block);
    return first_block;
}

void memory_free(int block_index) {
    if (block_index < 0 || block_index >= MAX_RAM_BLOCKS) {
        return;
    }

    if (ram_sem == NULL) {
        ram_sem = sem_open(SEM_RAM_NAME, 0);
    }

    sem_wait(ram_sem);
    int owner = ram_allocation_table[block_index];
    if (owner == -1) {
        sem_post(ram_sem);
        return;
    }

    int freed_blocks = 0;
    for (int i = 0; i < MAX_RAM_BLOCKS; ++i) {
        if (ram_allocation_table[i] == owner) {
            ram_allocation_table[i] = -1;
            freed_blocks++;
        }
    }

    ram_used_mb -= freed_blocks * RAM_BLOCK_SIZE_MB;
    if (ram_used_mb < 0) {
        ram_used_mb = 0;
    }
    sem_post(ram_sem);

    logger_write("RAM FREED pid=%d blocks=%d", owner, freed_blocks);
}

void memory_print_status(void) {
    int free_mb = ram_total_mb - ram_used_mb;
    if (free_mb < 0) {
        free_mb = 0;
    }

    int width = 20;
    int filled = (ram_total_mb > 0) ? (ram_used_mb * width / ram_total_mb) : 0;
    if (filled > width) {
        filled = width;
    }

    printf("RAM: [");
    for (int i = 0; i < width; ++i) {
        putchar(i < filled ? '#' : '-');
    }
    printf("]  %d/%d MB used  (%d MB free)\n", ram_used_mb, ram_total_mb, free_mb);
}

void memory_print_allocation_table(void) {
    puts("RAM Allocation Table (block:pid):");
    for (int i = 0; i < MAX_RAM_BLOCKS; ++i) {
        if (ram_allocation_table[i] != -1) {
            printf("%d:%d ", i, ram_allocation_table[i]);
        }
    }
    puts("");
}

int hdd_write(long size_mb) {
    if (hdd_sem == NULL) {
        hdd_sem = sem_open(SEM_HDD_NAME, 0);
    }

    sem_wait(hdd_sem);
    if (hdd_used_mb + size_mb > hdd_total_mb) {
        sem_post(hdd_sem);
        logger_write("HDD FULL request=%ldMB", size_mb);
        return -1;
    }

    hdd_used_mb += size_mb;
    sem_post(hdd_sem);

    logger_write("HDD WRITE size=%ldMB used=%ldMB", size_mb, hdd_used_mb);
    return 0;
}

void hdd_free(long size_mb) {
    if (hdd_sem == NULL) {
        hdd_sem = sem_open(SEM_HDD_NAME, 0);
    }

    sem_wait(hdd_sem);
    hdd_used_mb -= size_mb;
    if (hdd_used_mb < 0) {
        hdd_used_mb = 0;
    }
    sem_post(hdd_sem);

    logger_write("HDD FREE size=%ldMB used=%ldMB", size_mb, hdd_used_mb);
}

void hdd_print_status(void) {
    long free_mb = hdd_total_mb - hdd_used_mb;
    if (free_mb < 0) {
        free_mb = 0;
    }
    printf("HDD: %ld/%ld MB used (%ld MB free)\n", hdd_used_mb, hdd_total_mb, free_mb);
}
