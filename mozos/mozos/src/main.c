#include "../include/ipc.h"
#include "../include/logger.h"
#include "../include/memory.h"
#include "../include/process.h"
#include "../include/scheduler.h"

#include <errno.h>
#include <fcntl.h>
#include <semaphore.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <unistd.h>

void kernel_mode_enter(void);

static volatile sig_atomic_t sigchld_flag = 0;

static void on_sigchld(int sig) {
    (void)sig;
    sigchld_flag = 1;
}

static void on_sigalrm(int sig) {
    (void)sig;
    scheduler_flag = 1;
}

static void install_signals(void) {
    struct sigaction sa_chld;
    memset(&sa_chld, 0, sizeof(sa_chld));
    sa_chld.sa_handler = on_sigchld;
    sa_chld.sa_flags = SA_RESTART | SA_NOCLDSTOP;
    sigaction(SIGCHLD, &sa_chld, NULL);

    struct sigaction sa_alrm;
    memset(&sa_alrm, 0, sizeof(sa_alrm));
    sa_alrm.sa_handler = on_sigalrm;
    sa_alrm.sa_flags = SA_RESTART;
    sigaction(SIGALRM, &sa_alrm, NULL);
}

static void setup_tick_timer(void) {
    struct itimerval t;
    memset(&t, 0, sizeof(t));
    t.it_interval.tv_sec = RR_QUANTUM_SEC;
    t.it_value.tv_sec = RR_QUANTUM_SEC;
    setitimer(ITIMER_REAL, &t, NULL);
}

static void print_menu(void) {
    puts("\n===== mozOS Menu =====");
    for (int i = 0; i < MAX_TASKS; ++i) {
        printf("[%2d] %s\n", i + 1, task_table[i].name);
    }
    puts("[s] Suspend PID");
    puts("[r] Resume PID");
    puts("[k] Kill PID");
    puts("[p] Print process table");
    puts("[q] Print ready queue");
    puts("[K] Kernel Mode");
    puts("[x] Shutdown");
}

static void print_status_line(void) {
    int free_ram = ram_total_mb - ram_used_mb;
    if (free_ram < 0) {
        free_ram = 0;
    }
    printf("STATUS | RAM %d/%d MB | HDD %ld/%ld MB | CPU running %d/%d\n",
        ram_used_mb, ram_total_mb, hdd_used_mb, hdd_total_mb, running_count, cpu_cores);
}

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr, "Usage: %s <ram_mb> <hdd_gb> <cpu_cores>\n", argv[0]);
        return 1;
    }

    int ram_mb = atoi(argv[1]);
    long hdd_gb = atol(argv[2]);
    int cores = atoi(argv[3]);

    if (ram_mb <= 0 || hdd_gb <= 0 || cores <= 0 || cores > MAX_PROCESSES) {
        fprintf(stderr, "Invalid hardware arguments\n");
        return 1;
    }

    sem_unlink(SEM_RAM_NAME);
    sem_unlink(SEM_HDD_NAME);
    sem_unlink(SEM_LOG_NAME);

    sem_t *ram_sem = sem_open(SEM_RAM_NAME, O_CREAT, 0666, 1);
    sem_t *hdd_sem = sem_open(SEM_HDD_NAME, O_CREAT, 0666, 1);
    log_sem = sem_open(SEM_LOG_NAME, O_CREAT, 0666, 1);

    if (ram_sem == SEM_FAILED || hdd_sem == SEM_FAILED || log_sem == SEM_FAILED) {
        perror("sem_open");
        return 1;
    }

    memory_init(ram_mb, hdd_gb * 1024);
    scheduler_init(cores);
    ipc_init();
    install_signals();
    setup_tick_timer();

    create_process(0);
    create_process(1);
    create_process(10);
    scheduler_tick();

    char input[32];
    for (;;) {
        if (sigchld_flag) {
            sigchld_flag = 0;
            reap_finished();
        }
        if (scheduler_flag) {
            scheduler_flag = 0;
            scheduler_tick();
        }
        ipc_receive_loop();

        print_menu();
        print_status_line();
        printf("> ");
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;
        }

        if (input[0] >= '1' && input[0] <= '9') {
            int choice = atoi(input);
            if (choice >= 1 && choice <= MAX_TASKS) {
                create_process(choice - 1);
            }
        } else if (input[0] == '1' && input[1] >= '0' && input[1] <= '5') {
            int choice = atoi(input);
            if (choice >= 1 && choice <= MAX_TASKS) {
                create_process(choice - 1);
            }
        } else if (input[0] == 's') {
            int pid;
            printf("PID to suspend: ");
            scanf("%d", &pid);
            int c; while ((c = getchar()) != '\n' && c != EOF) {}
            PCB *pcb = process_find_by_pid(pid);
            if (pcb) suspend_process(pcb);
        } else if (input[0] == 'r') {
            int pid;
            printf("PID to resume: ");
            scanf("%d", &pid);
            int c; while ((c = getchar()) != '\n' && c != EOF) {}
            PCB *pcb = process_find_by_pid(pid);
            if (pcb) resume_process(pcb);
        } else if (input[0] == 'k') {
            int pid;
            printf("PID to kill: ");
            scanf("%d", &pid);
            int c; while ((c = getchar()) != '\n' && c != EOF) {}
            PCB *pcb = process_find_by_pid(pid);
            if (pcb) terminate_process(pcb);
        } else if (input[0] == 'p') {
            process_print_table();
        } else if (input[0] == 'q') {
            print_ready_queue();
        } else if (input[0] == 'K') {
            kernel_mode_enter();
        } else if (input[0] == 'x') {
            create_process(14);
            break;
        }
    }

    ipc_destroy();
    sem_close(ram_sem);
    sem_close(hdd_sem);
    sem_close(log_sem);
    sem_unlink(SEM_RAM_NAME);
    sem_unlink(SEM_HDD_NAME);
    sem_unlink(SEM_LOG_NAME);

    return 0;
}
