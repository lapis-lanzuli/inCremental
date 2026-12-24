
#include <term.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <sys/types.h>

#include "signals.h"

void stophandler(int sig) {
    (void)sig;
    terminated = 1;
}

void enable_stophandler(void) {
    struct sigaction sa = {0};

    sa.sa_handler = stophandler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
}

void disable_stophandler(void) {
    struct sigaction sa = {0};

    sa.sa_handler = SIG_DFL;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
}
