CC      = gcc
CFLAGS  = -Wall -Wextra -g -I./include
LDFLAGS = -lpthread -lrt -lncurses

KERNEL_SRCS = src/main.c src/process_manager.c src/scheduler.c \
              src/memory_manager.c src/ipc_hub.c src/kernel_mode.c \
              src/deadlock.c src/logger.c

TASK_BINS = tasks/boot_screen tasks/clock_calendar tasks/system_monitor \
            tasks/notepad tasks/calculator tasks/file_manager \
            tasks/file_inspector tasks/music_player tasks/file_copy \
            tasks/minesweeper tasks/snake_game tasks/text_search \
            tasks/disk_analyzer tasks/countdown_timer tasks/shutdown_manager

all: mozos $(TASK_BINS)

mozos: $(KERNEL_SRCS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

tasks/%: tasks/%.c src/ipc_hub.c src/logger.c
	$(CC) $(CFLAGS) -DTASK_BUILD -o $@ $^ $(LDFLAGS)

clean:
	rm -f mozos $(TASK_BINS) /tmp/mozos_*.txt /tmp/mozos_fs/*
	rm -f /dev/mqueue/mozos_ipc 2>/dev/null || true

run: all
	./mozos 2048 100 4

.PHONY: all clean run
