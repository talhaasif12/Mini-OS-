# mozOS

mozOS is a multi-process operating system simulator built in C for **CL-2006 Operating Systems Lab (Spring 2026)**. It uses real POSIX APIs (`fork`, `execv`, `waitpid`, POSIX message queues, semaphores, signals) to model process creation, scheduling, and resource management.

## Build

- `make` - build kernel and all task binaries
- `make clean` - remove binaries and temporary files
- `make run` - build and run default hardware profile

### Windows Note

On Windows, run this project from **MSYS2** (or WSL) so POSIX APIs used by the simulator are available.
From an MSYS2 shell:

```bash
cd /c/Users/Lenovo/OneDrive/Documents/MOZOS/mozos
make
```

## Run

```bash
./mozos <ram_mb> <hdd_gb> <cpu_cores>
```

Example:

```bash
./mozos 2048 100 4
```

## Implemented Modules

### 1) Process Creation (fork/exec)

- Uses `fork()` to create child processes and `execv()` to launch task binaries.
- Uses `waitpid()` for zombie reaping and explicit termination handling.
- PCB table tracks PID, task metadata, process state, RAM grant, queue level.

### 2) Basic Multitasking (MLQ)

- Multi-Level Queue scheduler:
  - Level 1 system queue: FCFS
  - Level 2 user queue: Round Robin (`RR_QUANTUM_SEC`)
- `SIGALRM` + `setitimer()` drives scheduler ticks via deferred flag.
- `SIGSTOP`/`SIGCONT` used for RR preemption and resume.
- Ready-queue snapshots logged each cycle.

### 3) Resource Management

- RAM allocator in fixed-size blocks with allocation table.
- HDD usage tracker with capacity checks for simulated writes.
- Shared structures protected via POSIX semaphores:
  - `SEM_RAM_NAME`
  - `SEM_HDD_NAME`
  - `SEM_LOG_NAME`
- IPC protocol over POSIX message queues (`mq_open`, `mq_send`, `mq_receive`).

## Known Limitations

- No true virtual memory or paging (block allocator only).
- HDD is simulated as usage counters, not a block device.
- Some task applications are simplified terminal versions for portability.

## Team

- 24F-3104
- 24F-3085
