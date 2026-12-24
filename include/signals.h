#ifndef SIGNALS_H
#define SIGNALS_H

#include <term.h>
#include <unistd.h>
#include <signal.h>
#include <sys/types.h>

extern volatile sig_atomic_t terminated;

void stophandler(int sig);
void enable_stophandler(void);
void disable_stophandler(void);

#endif
