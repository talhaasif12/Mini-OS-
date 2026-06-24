#ifndef MOZOS_IPC_H
#define MOZOS_IPC_H

#include "process.h"
#include <mqueue.h>
#include <sys/types.h>

#define MSG_RAM_REQUEST   1
#define MSG_RAM_RELEASE   2
#define MSG_HDD_WRITE     3
#define MSG_HDD_FREE      4
#define MSG_PROC_DONE     5
#define MSG_PIPE_PROGRESS 6

#define MSG_RAM_GRANTED   10
#define MSG_RAM_DENIED    11
#define MSG_HDD_OK        12
#define MSG_HDD_FULL      13

typedef struct {
    long mtype;
    pid_t sender_pid;
    int   task_id;
    int   value_int;
    char  value_str[64];
} IPCMessage;

extern mqd_t kernel_mq;

void ipc_init(void);
void ipc_destroy(void);
void ipc_receive_loop(void);
void ipc_send_reply(pid_t dest_pid, long mtype, int value);

int ipc_request_ram(int mb_needed);
void ipc_release_ram(void);
int ipc_write_hdd(long size_mb);
void ipc_send_progress(int pct);

#endif
