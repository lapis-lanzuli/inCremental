#include <stdio.h>
#include <termios.h>
#include <unistd.h>

#include "terminals.h"


void ter__clearline(void) {
    fprintf(stdout, "\r\033[2K");
    fflush(stdout);
}

void ter__clearscreen(void) {
    fprintf(stdout, "\033[2J\033[H");
    fflush(stdout);
}

void ter__pressenter(void) {
    fprintf(stdout, "press ENTER to continue...");
    getchar();
}

void ter__enableinstant(struct termios *oldt, struct termios *newt) {
    tcgetattr(STDIN_FILENO, oldt);
    *newt = *oldt;
    newt->c_lflag &= ~(ICANON);

    newt->c_cc[VMIN] = 0;

    newt->c_cc[VTIME] = 0;
    tcsetattr(STDIN_FILENO, TCSANOW, newt);
}

void ter__disableinstant(struct termios *oldt) {
    tcsetattr(STDIN_FILENO, TCSANOW, oldt);
}
