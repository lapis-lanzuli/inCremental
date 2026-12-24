
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <sys/types.h>

#include "styles.h"

volatile sig_atomic_t terminated = 0;

int load(long double *a, long double *m) {
    fprintf(
        stdout,
        "%sopening savefile...%s\n",
        S_DIM, RESET
    );

    FILE *savefile = fopen("savefile.txt", "a+");

    if (savefile == NULL) {
        fprintf(
            stderr,
            "%s%sfailed to open/create file. exiting...%s\n",
            F_RED, S_DIM, RESET
        );
        return 1;
    }

    int res = fscanf(savefile, "a=%Lg\nm=%Lg\n", a, m);
    if (res < 0) {
        fprintf(
            stderr,
            "%s%ssave is empty or malformed (exit code %d), using default values...%s\n",
            F_YELLOW, S_DIM, res, RESET
        );
    } else if (res != 2) {
        fprintf(
            stderr,
            "%s%sfscanf failed with exit code %d, exiting...%s\n",
            F_RED, S_DIM, res, RESET
        );
        return 1;
    }

    fprintf(stdout, "%sclosing savefile...%s\n", S_DIM, RESET);

    fclose(savefile);

    return 0;
}

int save(long double *a, long double *m) {
    fprintf(
        stdout,
        "%sopening savefile...%s\n",
        S_DIM, RESET
    );

    FILE *savefile = fopen("savefile.txt", "w");

    if (savefile == NULL) {
        fprintf(
            stderr,
            "%s%sfailed to open/create file. exiting...%s\n",
            F_RED, S_DIM, RESET
        );
        return 1;
    }

    fprintf(
        stdout,
        "%swriting to savefile savefile...%s\n",
        S_DIM, RESET
    );

    int res = fprintf(savefile, "a=%Lg\nm=%Lg\n", *a, *m);

    if (res < 0) {
        fprintf(
            stderr,
            "%s%sfailed to write to savefile. exiting...%s\n",
            F_RED, S_DIM, RESET
        );
        return 1;
    }


    fprintf(stdout, "%sclosing savefile...%s\n", S_DIM, RESET);

    fclose(savefile);

    return 0;
}

void print_help() {
    fprintf(
        stdout,
        "%shello, and welcome to the beautiful world of %sinCremental%s!%s\n"
        "this is a very basic %s(and boring)%s incremental game that i made in C.\n"
        "the currencies are:\n"
        "    %spoints%s (volatile)\n"
        "    %saddition factors%s (saved), which increase points generation\n"
        "    %smultiplification factors%s (saved), which multiply the power of addition factors\n"
        "all of these currencies are passively generated when you run the script.\n"
        "\n"
        "press ^C to prestige, which allows you to gain non-volatile currency.\n"
        "prestige takes 10 seconds, but the duration decreases with more points.\n"
        "(don't quit during prestige; you won't actually get the benefits!)\n"
        "\n"
        "...oh yeah, your multiplification factor also gains a volatile bonus depending on your points.\n"
        "anyways that's it, have fun!\n"
        "\n",

        S_BOLD, F_CYAN, F_RESET, RESET,
        S_DIM, RESET,
        S_BOLD, RESET,
        S_BOLD, RESET,
        S_BOLD, RESET
    );

    fprintf(
        stdout,
        "you may choose from one of the following options:\n"
        "  [%s1%s]-%sidle mode%s\n"
        "  [%s2%s]-%sactive mode%s\n"
        "  [%su%s]-%supgrades%s\n"
        "  [%sp%s]-%sprestige & save%s\n"
        "  [%sq%s]-%squit%s\n"
        "  [%sh%s]-%sprint this message again%s\n",

		F_RED, F_RESET, S_BOLD, RESET,
		F_YELLOW, F_RESET, S_BOLD, RESET,
		F_GREEN, F_RESET, S_BOLD, RESET,
		F_CYAN, F_RESET, S_BOLD, RESET,
		F_BLUE, F_RESET, S_BOLD, RESET,
		F_MAGENTA, F_RESET, S_BOLD, RESET // the humble cube of styles
    );
}

void stophandler(int sig) {
    (void)sig;
    terminated = 1;
}

void enable_stophandler() {
    struct sigaction sa = {0};

    sa.sa_handler = stophandler;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
}

void disable_stophandler() {
    struct sigaction sa = {0};

    sa.sa_handler = SIG_DFL;
    sigemptyset(&sa.sa_mask);

    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
}

int main() {
    long double p = 0;
	long double p_gain = 0;
	long double p_log10 = 0;

    long double a = 0.1;
    long double m = 1;
    long double a_gain = 0;
    long double m_gain = 0;
	long double a_base = 0;
	long double m_base = 0;

    long double bonus = 0;

	int u_persistentpoints = 0;
    int u_bonus = 0;
	int u_bonusaffectgain = 0;


    int pe_i = 10;

    const struct timespec refreshrate = {
        .tv_sec = 0,
        .tv_nsec = 100000000
    };

    int reql = 3;
    int res;

    res = load(&a, &m);
    if (res != 0) {
        return EXIT_FAILURE;
    }

    print_help();

    if (p < 0 || a < 0 || m < 0 || bonus < 0) {
        fprintf(stdout, "negative value");
        return EXIT_FAILURE;
    }

    int buf;
    int c;

    while (1) {
        fprintf(stdout, "\n----------\n");
        fprintf(stdout, "choose an option (h for help)\n: ");

        buf = getchar();

        while ((c = getchar()) != '\n' && c != EOF);

        switch (buf) {
            case '1': {
                enable_stophandler();
				struct timespec last;
				clock_gettime(CLOCK_MONOTONIC, &last);

                terminated = 0;

                for (int i = 1; i <= reql; i++) {
                    fprintf(stdout, "\n");
                }

                while (!terminated) {
					struct timespec now;
					clock_gettime(CLOCK_MONOTONIC, &now);

					long double dt =
						(now.tv_sec - last.tv_sec) +
						(now.tv_nsec - last.tv_nsec) / 1000000000.0L;

					last = now;

					p_log10 = p > 0 ? log10l(p) : 0;
					p_log10 = p_log10 > 0 ? p_log10 : 0;

                    if (u_bonus) {
                        bonus = p_log10 * 0.5;
						p_gain = a * (m + bonus);
                    } else {
						bonus = 0;
						p_gain = a * m;
                    }

					a_base = 0.1L * m * (p_log10 * 3 + 1);
					m_base = 0.005L * (p_log10 + 1);

					if (u_bonusaffectgain) {
						a_gain += (a_base + (bonus)) * dt;
						m_gain += (m_base + (bonus / 1000)) * dt;
					} else {
						a_gain += a_base * dt;
						m_gain += m_base * dt;
					}

					p += p_gain * dt;

                    // cursor gymnastics
                    fprintf(stdout, "\033[%dA", reql);
                    fprintf(stdout, "\r\033[2K");
                    fprintf(stdout, "\033[1B");
                    fprintf(stdout, "\r\033[2K");

					// this is fine.
					if (u_bonus) {
						fprintf(
							stdout,
							"\rp=%Lg "
							"a=%Lg %s(%Lg * (%Lg %s+%Lg%s))%s "
							"m=%Lg %s(%Lg + %s%Lg%s)%s\n",

							p,
							(a * (m + bonus)), S_DIM, a, m, F_YELLOW, bonus, F_RESET, RESET,
							(m + bonus), S_DIM, m, F_YELLOW, bonus, F_RESET, RESET
						);
					} else {
						fprintf(
							stdout,

							"\rp=%Lg "
							"a=%Lg %s(%Lg * %Lg)%s "
							"m=%Lg%s\n",

							p,
							(a * (m + bonus)), S_DIM, a, m, RESET,
							(m + bonus), RESET
						);
					}

					if (u_bonusaffectgain) {
						fprintf(
							stdout,

							"prestige to gain %s%Lg%s base a, %s%Lg%s base m\n",

							F_YELLOW, a_gain, F_RESET,
							F_YELLOW, m_gain, F_RESET
						);
					} else {
						fprintf(
							stdout,

							"prestige to gain a+=%Lg m+=%Lg\n",

							a_gain, m_gain
						);
					}

                    fflush(stdout);
                    nanosleep(&refreshrate, NULL);
                }

                fprintf(stdout, "\nexiting idle...\n");
                disable_stophandler();

                break;
            }
            case 'p': {
                if (a_gain == 0 && m_gain == 0) {
                    fprintf(stdout, "%syou cannot prestige without gain.%s\n", F_RED, F_RESET);
                    break;
                }

                if (p > 10) {
                    pe_i = 9;
                }
                if (p > 100) {
                    pe_i = 8;
                }
                if (p > 1000) {
                    pe_i = 7;
                }
                if (p > 10000) {
                    pe_i = 6;
                }
                if (p > 1e5) {
                    pe_i = 5;
                }
                if (p > 1e7) {
                    pe_i = 4;
                }
                if (p > 1e9) {
                    pe_i = 3;
                }
                if (p > 1e15) {
                    pe_i = 2;
                }
                if (p > 1e20) {
                    pe_i = 1;
                }
                if (p > 1e30) {
                    pe_i = 0;
                }

                fprintf(stdout, "\n");
                fprintf(
                    stdout,

                    "%sprestige in progress...%s\n"
                    "please wait %s%d seconds%s "
                    "%s(calculated with your points)%s\n",

                    S_BOLD, RESET,
                    F_YELLOW, pe_i, F_RESET,
                    S_DIM, RESET
                );

                fprintf(stdout, "do not interrupt; you will lose unsaved progress.\n");
                fflush(stdout);

                sleep(pe_i);

                a += a_gain;
                m += m_gain;

                fprintf(stdout, "\n");

                fprintf(
					stdout,
					"%sprestige complete!%s\n"
					"you've gained a+=%Lg, m+=%Lg.\n",

					S_BOLD, RESET,
					a_gain, m_gain
				);

				if (!u_persistentpoints) {
					p = 0;

					fprintf(
						stdout,
						"in return, your points have been %sannihilated%s to 0.\n",

						F_RED, F_RESET
					);
				} else {
					p = p / 100;

					fprintf(
						stdout,
						"your points have been %sannihilated%s to %s%Lg%s.\n",

						F_RED, F_RESET,
						F_YELLOW, p, F_RESET
					);
				}

                fprintf(stdout, "\n");

                a_gain = 0;
                m_gain = 0;

                res = save(&a, &m);
                if (res != 0) {
                    return EXIT_FAILURE;
                }
                break;
            }
            case 'q': {
                res = save(&a, &m);
                if (res != 0) {
                    return EXIT_FAILURE;
                }

				fprintf(
					stdout,
					"your points, which are unfortunately volatile, have been %sannihilated%s to 0.\n",

					F_RED, F_RESET
				);

                fprintf(stdout, "goodbye!\n");
                return EXIT_SUCCESS;
                break;
            }
            case 'h': {
                print_help();
                break;
            }

            default: {
                fprintf(
                    stdout,
                    "%sinvalid option: '%c'%s\n",
                    F_RED, buf, F_RESET
                );
            }
        }
    }
}
