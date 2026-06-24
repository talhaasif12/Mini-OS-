#include "../include/process.h"
#include "../include/logger.h"

#include <stdio.h>
#include <string.h>

#define MAX_NODES 256

static int graph[MAX_NODES][MAX_NODES];

static int pid_node(pid_t pid) { return (int)(pid % 128); }
static int res_node(int rid) { return 128 + (rid % 128); }

void deadlock_update_alloc(pid_t pid, int resource_id) {
    graph[res_node(resource_id)][pid_node(pid)] = 1;
}

void deadlock_update_request(pid_t pid, int resource_id) {
    graph[pid_node(pid)][res_node(resource_id)] = 1;
}

void deadlock_release(pid_t pid, int resource_id) {
    graph[res_node(resource_id)][pid_node(pid)] = 0;
    graph[pid_node(pid)][res_node(resource_id)] = 0;
}

static int dfs_cycle(int u, int *vis, int *stack) {
    vis[u] = 1;
    stack[u] = 1;
    for (int v = 0; v < MAX_NODES; ++v) {
        if (!graph[u][v]) {
            continue;
        }
        if (!vis[v] && dfs_cycle(v, vis, stack)) {
            return 1;
        }
        if (stack[v]) {
            return 1;
        }
    }
    stack[u] = 0;
    return 0;
}

int deadlock_detect(void) {
    int vis[MAX_NODES] = {0};
    int stack[MAX_NODES] = {0};
    for (int i = 0; i < MAX_NODES; ++i) {
        if (!vis[i] && dfs_cycle(i, vis, stack)) {
            puts("DEADLOCK DETECTED — cycle exists in RAG");
            logger_write("DEADLOCK DETECTED");
            return 1;
        }
    }
    puts("No deadlock detected.");
    logger_write("DEADLOCK SCAN CLEAN");
    return 0;
}
