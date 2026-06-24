#ifndef MOZOS_PROCESS_H
#define MOZOS_PROCESS_H

#include <sys/types.h>
#include <time.h>

#define MAX_PROCESSES     32
#define MAX_TASKS         15
#define TASK_NAME_LEN     32
#define RR_QUANTUM_SEC    2
#define AGING_INTERVAL    1
#define AGING_THRESHOLD   3
#define MQ_NAME           "/mozos_ipc"
#define SEM_RAM_NAME      "/mozos_ram_sem"
#define SEM_HDD_NAME      "/mozos_hdd_sem"
#define SEM_LOG_NAME      "/mozos_log_sem"

typedef enum {
    STATE_NEW        = 0,
    STATE_READY      = 1,
    STATE_RUNNING    = 2,
    STATE_WAITING    = 3,
    STATE_SUSPENDED  = 4,
    STATE_TERMINATED = 5
} ProcessState;

typedef struct {
    int          pid;
    int          task_id;
    char         name[TASK_NAME_LEN];
    ProcessState state;
    int          priority;
    int          ram_mb;
    int          ram_block_index;
    time_t       created_at;
    time_t       started_at;
    int          wait_cycles;
    int          is_system;
    struct timespec last_scheduled;
    int          active;
} PCB;

typedef struct {
    char name[TASK_NAME_LEN];
    int  priority;
    int  ram_required_mb;
    char exec_path[128];
    int  is_system;
} TaskDescriptor;

extern PCB process_table[MAX_PROCESSES];
extern int process_count;
extern TaskDescriptor task_table[MAX_TASKS];

int create_process(int task_id);
void terminate_process(PCB *pcb);
void suspend_process(PCB *pcb);
void resume_process(PCB *pcb);
void reap_finished(void);
PCB *process_find_by_pid(pid_t pid);
void process_print_table(void);

#endif
