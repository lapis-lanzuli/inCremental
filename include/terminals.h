#ifndef STYLES_H
#define STYLES_H

#include <termios.h>

#define RESET "\033[0m"

#define S_DIM "\033[2m"
#define S_BOLD "\033[1m"

#define F_RED "\033[31m"
#define F_GREEN "\033[32m"
#define F_YELLOW "\033[33m"
#define F_BLUE "\033[34m"
#define F_MAGENTA "\033[35m"
#define F_CYAN "\033[36m"
#define F_WHITE "\033[37m"

#define F_RESET "\033[39m"

void ter__clearline(void);
void ter__clearscreen(void);
void ter__pressenter(void);
void ter__enableinstant(struct termios *oldt, struct termios *newt);
void ter__disableinstant(struct termios *oldt);

#define TRUE "\033[32mtrue\033[0m"
#define FALSE  "\033[31mfalse\033[0m"

#endif
