#include "../include/ipc.h"
#include <ncurses.h>

#define RAM_REQUIRED_MB 100

int main(void) {
    if (!ipc_request_ram(RAM_REQUIRED_MB)) return 1;
    initscr(); noecho(); cbreak();
    mvprintw(1, 1, "Snake placeholder (20x40)");
    mvprintw(2, 1, "Use WASD, q to quit");
    refresh();
    int ch;
    while ((ch = getch()) != 'q') {}
    endwin();
    ipc_release_ram();
    return 0;
}
