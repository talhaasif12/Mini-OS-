#include "../include/logger.h"
#include "../include/memory.h"
#include "../include/process.h"
#include "../include/scheduler.h"

#include <stdio.h>

int deadlock_detect(void);

void kernel_mode_enter(void) {
    for (;;) {
        puts("\n=== Kernel Mode ===");
        puts("[1] List all processes");
        puts("[2] Force-kill PID");
        puts("[3] View RAM allocation");
        puts("[4] View HDD usage");
        puts("[5] View last 20 logs");
        puts("[6] Deadlock scan");
        puts("[0] Return");
        printf("> ");

        int opt = -1;
        if (scanf("%d", &opt) != 1) {
            int c;
            while ((c = getchar()) != '\n' && c != EOF) {}
            continue;
        }

        if (opt == 0) {
            return;
        }
        if (opt == 1) {
            process_print_table();
        } else if (opt == 2) {
            int pid;
            printf("PID: ");
            if (scanf("%d", &pid) == 1) {
                PCB *pcb = process_find_by_pid(pid);
                if (pcb != NULL) {
                    terminate_process(pcb);
                    logger_write("KERNEL FORCE-CLOSE pid=%d", pid);
                }
            }
        } else if (opt == 3) {
            memory_print_allocation_table();
        } else if (opt == 4) {
            hdd_print_status();
        } else if (opt == 5) {
            logger_dump();
        } else if (opt == 6) {
            deadlock_detect();
        }
    }
}
