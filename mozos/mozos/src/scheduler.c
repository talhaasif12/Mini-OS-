#include "../include/scheduler.h"
#include "../include/logger.h"

#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

ReadyQueue level1_queue;
ReadyQueue level2_queue;
int running_count = 0;
int cpu_cores = 1;
volatile sig_atomic_t scheduler_flag = 0;
volatile sig_atomic_t enqueue_pending_flag = 0;

static PCB *pending_enqueue[MAX_PROCESSES];
static int pending_count = 0;

static void queue_push(ReadyQueue *q, PCB *pcb) {
    if (q->count >= MAX_PROCESSES) {
        return;
    }
    q->entries[q->tail] = pcb;
    q->tail = (q->tail + 1) % MAX_PROCESSES;
    q->count++;
}

static PCB *queue_pop(ReadyQueue *q) {
    if (q->count == 0) {
        return NULL;
    }
    PCB *pcb = q->entries[q->head];
    q->head = (q->head + 1) % MAX_PROCESSES;
    q->count--;
    return pcb;
}

void scheduler_init(int cores) {
    memset(&level1_queue, 0, sizeof(level1_queue));
    memset(&level2_queue, 0, sizeof(level2_queue));
    cpu_cores = cores > 0 ? cores : 1;
    running_count = 0;
    pending_count = 0;
}

void scheduler_enqueue(PCB *pcb) {
    if (pcb == NULL || pending_count >= MAX_PROCESSES) {
        return;
    }
    pending_enqueue[pending_count++] = pcb;
    enqueue_pending_flag = 1;
}

static void flush_pending_enqueue(void) {
    if (!enqueue_pending_flag) {
        return;
    }
    for (int i = 0; i < pending_count; ++i) {
        PCB *pcb = pending_enqueue[i];
        if (pcb == NULL || !pcb->active || pcb->state != STATE_READY) {
            continue;
        }
        if (pcb->is_system) {
            queue_push(&level1_queue, pcb);
        } else {
            queue_push(&level2_queue, pcb);
        }
    }
    pending_count = 0;
    enqueue_pending_flag = 0;
}

void scheduler_remove(PCB *pcb) {
    ReadyQueue *qs[2] = { &level1_queue, &level2_queue };
    for (int q = 0; q < 2; ++q) {
        ReadyQueue tmp = {0};
        while (qs[q]->count > 0) {
            PCB *cur = queue_pop(qs[q]);
            if (cur != pcb) {
                queue_push(&tmp, cur);
            }
        }
        *qs[q] = tmp;
    }
}

void scheduler_tick(void) {
    flush_pending_enqueue();

    struct timespec now;
    clock_gettime(CLOCK_MONOTONIC, &now);

    for (int i = 0; i < MAX_PROCESSES; ++i) {
        PCB *pcb = &process_table[i];
        if (!pcb->active || pcb->state != STATE_RUNNING || pcb->is_system) {
            continue;
        }

        time_t elapsed = now.tv_sec - pcb->last_scheduled.tv_sec;
        if (elapsed >= RR_QUANTUM_SEC) {
            kill(pcb->pid, SIGSTOP);
            pcb->state = STATE_READY;
            if (running_count > 0) {
                running_count--;
            }
            scheduler_enqueue(pcb);
            logger_write("RR PREEMPT pid=%d", pcb->pid);
        }
    }

    for (int i = 0; i < level2_queue.count; ++i) {
        int idx = (level2_queue.head + i) % MAX_PROCESSES;
        PCB *pcb = level2_queue.entries[idx];
        if (pcb != NULL) {
            pcb->wait_cycles += AGING_INTERVAL;
            if (pcb->wait_cycles >= AGING_THRESHOLD) {
                if (pcb->priority < 5) {
                    pcb->priority += 1;
                }
                pcb->wait_cycles = 0;
            }
        }
    }

    while (running_count < cpu_cores) {
        PCB *next = NULL;
        if (level1_queue.count > 0) {
            next = queue_pop(&level1_queue);
        } else if (level2_queue.count > 0) {
            next = queue_pop(&level2_queue);
        }

        if (next == NULL) {
            break;
        }

        if (next->state == STATE_SUSPENDED || next->state == STATE_NEW) {
            kill(next->pid, SIGCONT);
        }
        next->state = STATE_RUNNING;
        clock_gettime(CLOCK_MONOTONIC, &next->last_scheduled);
        next->started_at = time(NULL);
        running_count++;
        logger_write("DISPATCH pid=%d name=%s", next->pid, next->name);
    }

    logger_write("SCHED SNAPSHOT running=%d l1=%d l2=%d", running_count, level1_queue.count, level2_queue.count);
}

void print_ready_queue(void) {
    puts("=== READY QUEUE SNAPSHOT ===");
    printf("L1 FCFS count=%d: ", level1_queue.count);
    for (int i = 0; i < level1_queue.count; ++i) {
        int idx = (level1_queue.head + i) % MAX_PROCESSES;
        PCB *pcb = level1_queue.entries[idx];
        if (pcb != NULL) {
            printf("[%d:%s] ", pcb->pid, pcb->name);
        }
    }
    puts("");

    printf("L2 RR count=%d: ", level2_queue.count);
    for (int i = 0; i < level2_queue.count; ++i) {
        int idx = (level2_queue.head + i) % MAX_PROCESSES;
        PCB *pcb = level2_queue.entries[idx];
        if (pcb != NULL) {
            printf("[%d:%s] ", pcb->pid, pcb->name);
        }
    }
    puts("");
}
