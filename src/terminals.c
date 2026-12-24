#include <stdio.h>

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
