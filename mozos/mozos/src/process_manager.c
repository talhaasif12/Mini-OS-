#include "../include/process.h"
#include "../include/ipc.h"
#include "../include/logger.h"
#include "../include/memory.h"
#include "../include/scheduler.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

PCB process_table[MAX_PROCESSES];
int process_count = 0;

TaskDescriptor task_table[MAX_TASKS] = {
    {"boot_screen",      1,  50, "./tasks/boot_screen",      1},
    {"clock_calendar",   1,  30, "./tasks/clock_calendar",   1},
    {"notepad",          3,  80, "./tasks/notepad",          0},
    {"calculator",       3,  60, "./tasks/calculator",       0},
    {"file_manager",     4,  70, "./tasks/file_manager",     0},
    {"file_inspector",   4,  40, "./tasks/file_inspector",   0},
    {"music_player",     4,  50, "./tasks/music_player",     0},
    {"file_copy",        4,  60, "./tasks/file_copy",        0},
    {"minesweeper",      5, 120, "./tasks/minesweeper",      0},
    {"snake_game",       5, 100, "./tasks/snake_game",       0},
    {"system_monitor",   2,  40, "./tasks/system_monitor",   1},
    {"text_search",      4,  50, "./tasks/text_search",      0},
    {"disk_analyzer",    4,  45, "./tasks/disk_analyzer",    0},
    {"countdown_timer",  3,  25, "./tasks/countdown_timer",  0},
    {"shutdown_manager", 2,  30, "./tasks/shutdown_manager", 1}
};

static int find_free_slot(void) {
    for (int i = 0; i < MAX_PROCESSES; ++i) {
        if (!process_table[i].active) {
            return i;
        }
    }
    return -1;
}

PCB *process_find_by_pid(pid_t pid) {
    for (int i = 0; i < MAX_PROCESSES; ++i) {
        if (process_table[i].active && process_table[i].pid == pid) {
            return &process_table[i];
        }
    }
    return NULL;
}

int create_process(int task_id) {
    if (task_id < 0 || task_id >= MAX_TASKS) {
        return -1;
    }

    int slot = find_free_slot();
    if (slot < 0) {
        logger_write("CREATE FAILED task=%d reason=ptable full", task_id);
        return -1;
    }

    pid_t pid = fork();
    if (pid < 0) {
        logger_write("CREATE FAILED task=%d reason=fork", task_id);
        return -1;
    }

    if (pid == 0) {
        if (kernel_mq != (mqd_t)-1) {
            mq_close(kernel_mq);
        }

        char id_buf[16];
        snprintf(id_buf, sizeof(id_buf), "%d", task_id);
        char *argv[] = { task_table[task_id].name, id_buf, task_table[task_id].name, NULL };

        execv(task_table[task_id].exec_path, argv);
        _exit(1);
    }

    PCB *pcb = &process_table[slot];
    memset(pcb, 0, sizeof(*pcb));
    pcb->pid = (int)pid;
    pcb->task_id = task_id;
    strncpy(pcb->name, task_table[task_id].name, TASK_NAME_LEN - 1);
    pcb->state = STATE_NEW;
    pcb->priority = task_table[task_id].priority;
    pcb->ram_mb = 0;
    pcb->ram_block_index = -1;
    pcb->created_at = time(NULL);
    pcb->is_system = task_table[task_id].is_system;
    pcb->active = 1;

    int block_index = memory_request(pid, task_table[task_id].ram_required_mb);
    if (block_index < 0) {
        kill(pid, SIGTERM);
        waitpid(pid, NULL, 0);
        pcb->state = STATE_TERMINATED;
        pcb->active = 0;
        logger_write("RAM DENIED pid=%d name=%s", (int)pid, pcb->name);
        return -1;
    }

    pcb->ram_mb = task_table[task_id].ram_required_mb;
    pcb->ram_block_index = block_index;
    pcb->state = STATE_READY;
    process_count++;

    scheduler_enqueue(pcb);
    logger_write("CREATED pid=%d name=%s ram=%dMB state=READY", pcb->pid, pcb->name, pcb->ram_mb);
    return pcb->pid;
}

void terminate_process(PCB *pcb) {
    if (pcb == NULL || !pcb->active) {
        return;
    }

    int was_running = (pcb->state == STATE_RUNNING);
    kill(pcb->pid, SIGTERM);
    waitpid(pcb->pid, NULL, 0);

    scheduler_remove(pcb);
    memory_free(pcb->ram_block_index);

    pcb->state = STATE_TERMINATED;
    pcb->active = 0;
    if (process_count > 0) {
        process_count--;
    }

    if (was_running && running_count > 0) {
        running_count--;
    }

    logger_write("TERMINATED pid=%d name=%s", pcb->pid, pcb->name);
    scheduler_tick();
}

void suspend_process(PCB *pcb) {
    if (pcb == NULL || !pcb->active) {
        return;
    }
    kill(pcb->pid, SIGSTOP);
    if (pcb->state == STATE_RUNNING && running_count > 0) {
        running_count--;
    }
    pcb->state = STATE_SUSPENDED;
    scheduler_remove(pcb);
    logger_write("SUSPEND pid=%d", pcb->pid);
}

void resume_process(PCB *pcb) {
    if (pcb == NULL || !pcb->active || pcb->state != STATE_SUSPENDED) {
        return;
    }
    kill(pcb->pid, SIGCONT);
    pcb->state = STATE_READY;
    scheduler_enqueue(pcb);
    logger_write("RESUME pid=%d", pcb->pid);
}

void reap_finished(void) {
    int status = 0;
    pid_t pid;
    while ((pid = waitpid(-1, &status, WNOHANG)) > 0) {
        PCB *pcb = process_find_by_pid(pid);
        if (pcb != NULL && pcb->active) {
            int was_running = (pcb->state == STATE_RUNNING);
            scheduler_remove(pcb);
            memory_free(pcb->ram_block_index);
            pcb->state = STATE_TERMINATED;
            pcb->active = 0;
            if (process_count > 0) {
                process_count--;
            }
            if (was_running && running_count > 0) {
                running_count--;
            }
            logger_write("REAP pid=%d", (int)pid);
        }
    }
}

void process_print_table(void) {
    puts("PID\tTASK\tSTATE\tPRIO\tRAM\tSYSTEM");
    for (int i = 0; i < MAX_PROCESSES; ++i) {
        PCB *pcb = &process_table[i];
        if (!pcb->active) {
            continue;
        }
        printf("%d\t%s\t%d\t%d\t%d\t%d\n", pcb->pid, pcb->name, pcb->state, pcb->priority, pcb->ram_mb, pcb->is_system);
    }
}
