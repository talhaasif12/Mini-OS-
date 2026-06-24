#include "../include/ipc.h"
#include "../include/logger.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#ifndef TASK_BUILD
#include "../include/memory.h"
mqd_t kernel_mq = (mqd_t)-1;
#else
mqd_t kernel_mq = (mqd_t)-1;
#endif

static void msg_name_for_pid(pid_t pid, char *out, size_t out_sz) {
    snprintf(out, out_sz, "/mozos_reply_%d", (int)pid);
}

#ifndef TASK_BUILD
void ipc_init(void) {
    struct mq_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.mq_maxmsg = 32;
    attr.mq_msgsize = sizeof(IPCMessage);

    mq_unlink(MQ_NAME);
    kernel_mq = mq_open(MQ_NAME, O_CREAT | O_RDWR | O_NONBLOCK, 0666, &attr);
    if (kernel_mq == (mqd_t)-1) {
        perror("mq_open kernel");
    }
}

void ipc_destroy(void) {
    if (kernel_mq != (mqd_t)-1) {
        mq_close(kernel_mq);
        kernel_mq = (mqd_t)-1;
    }
    mq_unlink(MQ_NAME);
}

void ipc_send_reply(pid_t dest_pid, long mtype, int value) {
    char qname[64];
    msg_name_for_pid(dest_pid, qname, sizeof(qname));

    mqd_t reply = mq_open(qname, O_WRONLY);
    if (reply == (mqd_t)-1) {
        return;
    }

    IPCMessage msg;
    memset(&msg, 0, sizeof(msg));
    msg.mtype = mtype;
    msg.sender_pid = getpid();
    msg.value_int = value;
    mq_send(reply, (const char *)&msg, sizeof(msg), 0);
    mq_close(reply);
}

void ipc_receive_loop(void) {
    if (kernel_mq == (mqd_t)-1) {
        return;
    }

    IPCMessage msg;
    unsigned int prio = 0;
    while (mq_receive(kernel_mq, (char *)&msg, sizeof(msg), &prio) >= 0) {
        switch (msg.mtype) {
            case MSG_RAM_REQUEST: {
                int idx = memory_request(msg.sender_pid, msg.value_int);
                if (idx >= 0) {
                    ipc_send_reply(msg.sender_pid, MSG_RAM_GRANTED, idx);
                } else {
                    ipc_send_reply(msg.sender_pid, MSG_RAM_DENIED, -1);
                }
                break;
            }
            case MSG_HDD_WRITE:
                if (hdd_write(msg.value_int) == 0) {
                    ipc_send_reply(msg.sender_pid, MSG_HDD_OK, 0);
                } else {
                    ipc_send_reply(msg.sender_pid, MSG_HDD_FULL, -1);
                }
                break;
            case MSG_HDD_FREE:
                hdd_free(msg.value_int);
                break;
            case MSG_PIPE_PROGRESS:
                logger_write("PIPE_PROGRESS pid=%d pct=%d", msg.sender_pid, msg.value_int);
                break;
            case MSG_PROC_DONE:
                logger_write("PROC_DONE pid=%d", msg.sender_pid);
                break;
            default:
                break;
        }
    }

    if (errno != EAGAIN) {
        errno = 0;
    }
}
#else
void ipc_init(void) {}
void ipc_destroy(void) {}
void ipc_receive_loop(void) {}
void ipc_send_reply(pid_t dest_pid, long mtype, int value) {
    (void)dest_pid;
    (void)mtype;
    (void)value;
}
#endif

static int ipc_task_send_wait(IPCMessage *req, long success_type) {
    mqd_t mq = mq_open(MQ_NAME, O_WRONLY);
    if (mq == (mqd_t)-1) {
        return 0;
    }

    char qname[64];
    msg_name_for_pid(getpid(), qname, sizeof(qname));

    struct mq_attr attr;
    memset(&attr, 0, sizeof(attr));
    attr.mq_maxmsg = 8;
    attr.mq_msgsize = sizeof(IPCMessage);

    mq_unlink(qname);
    mqd_t reply = mq_open(qname, O_CREAT | O_RDONLY, 0666, &attr);
    if (reply == (mqd_t)-1) {
        mq_close(mq);
        return 0;
    }

    req->sender_pid = getpid();
    mq_send(mq, (const char *)req, sizeof(*req), 0);

    IPCMessage resp;
    int ok = 0;
    if (mq_receive(reply, (char *)&resp, sizeof(resp), NULL) >= 0) {
        ok = (resp.mtype == success_type);
    }

    mq_close(reply);
    mq_unlink(qname);
    mq_close(mq);
    return ok;
}

int ipc_request_ram(int mb_needed) {
    IPCMessage req;
    memset(&req, 0, sizeof(req));
    req.mtype = MSG_RAM_REQUEST;
    req.value_int = mb_needed;
    return ipc_task_send_wait(&req, MSG_RAM_GRANTED);
}

void ipc_release_ram(void) {
    mqd_t mq = mq_open(MQ_NAME, O_WRONLY);
    if (mq == (mqd_t)-1) {
        return;
    }
    IPCMessage req;
    memset(&req, 0, sizeof(req));
    req.mtype = MSG_PROC_DONE;
    req.sender_pid = getpid();
    mq_send(mq, (const char *)&req, sizeof(req), 0);
    mq_close(mq);
}

int ipc_write_hdd(long size_mb) {
    IPCMessage req;
    memset(&req, 0, sizeof(req));
    req.mtype = MSG_HDD_WRITE;
    req.value_int = (int)size_mb;
    return ipc_task_send_wait(&req, MSG_HDD_OK);
}

void ipc_send_progress(int pct) {
    mqd_t mq = mq_open(MQ_NAME, O_WRONLY);
    if (mq == (mqd_t)-1) {
        return;
    }
    IPCMessage req;
    memset(&req, 0, sizeof(req));
    req.mtype = MSG_PIPE_PROGRESS;
    req.sender_pid = getpid();
    req.value_int = pct;
    mq_send(mq, (const char *)&req, sizeof(req), 0);
    mq_close(mq);
}
