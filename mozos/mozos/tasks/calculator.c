#include "../include/ipc.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RAM_REQUIRED_MB 60

static int apply(int a, int b, char op) {
    if (op == '+') return a + b;
    if (op == '-') return a - b;
    if (op == '*') return a * b;
    if (op == '/' && b != 0) return a / b;
    return 0;
}

int main(void) {
    if (!ipc_request_ram(RAM_REQUIRED_MB)) return 1;
    char line[128];
    puts("calculator: use format a op b, or exit");
    while (fgets(line, sizeof(line), stdin)) {
        if (strncmp(line, "exit", 4) == 0) break;
        int a, b; char op;
        if (sscanf(line, "%d %c %d", &a, &op, &b) == 3) {
            printf("= %d\n", apply(a, b, op));
        } else {
            puts("invalid expression");
        }
    }
    ipc_release_ram();
    return 0;
}
