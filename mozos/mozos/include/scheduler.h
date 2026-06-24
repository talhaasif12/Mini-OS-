#ifndef MOZOS_SCHEDULER_H
#define MOZOS_SCHEDULER_H

#include <signal.h>

#include "process.h"

typedef struct {
    PCB *entries[MAX_PROCESSES];
    int  head;
    int  tail;
    int  count;
} ReadyQueue;

extern ReadyQueue level1_queue;
extern ReadyQueue level2_queue;
extern int running_count;
extern int cpu_cores;
extern volatile sig_atomic_t scheduler_flag;
extern volatile sig_atomic_t enqueue_pending_flag;

void scheduler_init(int cores);
void scheduler_enqueue(PCB *pcb);
void scheduler_tick(void);
void scheduler_remove(PCB *pcb);
void print_ready_queue(void);

#endif
