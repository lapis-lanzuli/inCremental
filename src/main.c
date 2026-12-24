
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <term.h>
#include <unistd.h>
#include <time.h>
#include <signal.h>
#include <sys/types.h>
#include <termios.h>
#include <math.h>
#include <stdbool.h>

#include "terminals.h"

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
        "this is a very basic %s(and boring)%s incremental game that i made in C.\n",
        // "the currencies are:\n"
        // "    %spoints%s (volatile)\n"
        // "    %saddition factors%s (saved), which increase points generation\n"
        // "    %smultiplification factors%s (saved), which multiply the power of addition factors\n"
        // "all of these currencies are passively generated when you run the script.\n"
        // "\n"
        // "press ^C to prestige, which allows you to gain non-volatile currency.\n"
        // "prestige takes 10 seconds, but the duration decreases with more points.\n"
        // "(don't quit during prestige; you won't actually get the benefits!)\n"
        // "\n"
        // "...oh yeah, your multiplification factor also gains a volatile bonus depending on your points.\n"
        // "anyways that's it, have fun!\n"
        // "\n",

        S_BOLD, F_CYAN, F_RESET, RESET,
        S_DIM, RESET
        // S_BOLD, RESET,
        // S_BOLD, RESET,
        // S_BOLD, RESET
    );

    fprintf(
        stdout,
        "you may choose from one of the following options:\n"
        "  [%s1%s]-%sidle mode%s\n"
        "  [%s2%s]-%sactive mode%s\n"
        "  [%su%s]-%supgrades%s\n"
        "  [%sp%s]-%sprestige & save%s\n"
        "  [%sq%s]-%squit%s\n",

		F_CYAN, RESET, S_BOLD, RESET,
		F_CYAN, RESET, S_BOLD, RESET,
		F_CYAN, RESET, S_BOLD, RESET,
		F_CYAN, RESET, S_BOLD, RESET,
		F_CYAN, RESET, S_BOLD, RESET // the humble cube of styles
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

int bool_upgrade(bool *flag, long double *currency, long double cost) {
	if (*flag) {
		fprintf(stdout, "%syou already have this upgrade!%s\n", F_RED, F_RESET);
		return 1;
	}

	if (*currency < cost) {
		fprintf(stdout, "%syou cannot afford this upgrade yet.%s\n", F_RED, F_RESET);
		return 1;
	}

	*currency -= cost;
	*flag = 1;

	fprintf(stdout, "%ssuccessfully bought upgrade!%s\n", F_GREEN, F_RESET);
	return 0;
}



int main() {
	ter__clearscreen();

    long double points = 0;
	long double p_gain = 0;
	long double p_log10 = 0;

    long double a = 0.1;
	long double a_log10 = 0;
    long double a_pending = 0;

    long double m = 1;
    long double m_pending = 0;

    long double bonus = 0;
	long double keystrokes = 0;

    bool u_bonus = false;
	bool u_bonusaffectgain = false;
	bool u_strongbonus = false;
	bool u_instantprestige = false;

	bool u_persistentpoints = false;

    const struct timespec idleloop_treq = {
        .tv_sec = 0,
        .tv_nsec = 100000000
    };

    int res;

    res = load(&a, &m);
    if (res != 0) {
        return EXIT_FAILURE;
    }

    print_help();

    int buf;
    int c;

    while (1) {
		if (points < 0 || a < 0 || m < 0 || bonus < 0) {
			fprintf(stdout, "negative value");
			return EXIT_FAILURE;
		}

		ter__clearscreen();
		print_help();

        fprintf(stdout, "\n----------\n");
        fprintf(stdout, "choose an option (h for help)\n: ");

        buf = getchar();

		if (buf != '\n') {
			while ((c = getchar()) != '\n' && c != EOF);
		}

        switch (buf) {

            case '1': {
                enable_stophandler();

				struct timespec last;
				struct timespec now;
				long double dt;

				clock_gettime(CLOCK_MONOTONIC, &last);

                terminated = 0;

				int reql = 6;

                for (int i = 1; i <= reql; i++) {
                    fprintf(stdout, "\n");
                }

				long double a_base = 0;
				long double m_base = 0;

                while (!terminated) {
					clock_gettime(CLOCK_MONOTONIC, &now);

					dt =
						(now.tv_sec - last.tv_sec) +
						(now.tv_nsec - last.tv_nsec) / 1000000000.0L;

					last = now;

					p_log10 = log10l(points + 1);
					a_log10 = log10l(a + 1);

					if (u_bonus) {
						if (u_strongbonus) {
							bonus = p_log10 * 3 + a_log10 * 10 + m / 10;
						} else {
							bonus = p_log10 * 0.75L;
						}
						p_gain = a * (m + bonus);
					} else {
						bonus = 0;
						p_gain = a * m;
					}

					a_base = powl(points, 0.5L) / 2 + (p_log10 + 1) / 10;
					m_base = powl(a, 0.1L) + (p_log10 + 1) / 10;
					a_base *= m;
					m_base /= 10;

					if (u_bonusaffectgain) {
						a_base *= bonus;
						m_base *= bonus;
					}

					a_pending = a_base;
					m_pending = m_base;
					points += p_gain * dt;

					ter__clearscreen();

					// this is fine.
					if (u_bonus) {
						fprintf(
							stdout,

							"\rp=%s%Lg%s (%Lg/s)\n"
							"= a%s%Lg%s * (m%s%Lg%s + b%s%Lg%s)\n",

							F_GREEN, points, F_RESET, p_gain,
							F_RED, a, F_RESET,
							F_BLUE, m, F_RESET,
							F_YELLOW, bonus, F_RESET
						);
					} else {
						fprintf(
							stdout,

							"\rp=%s%Lg%s (%Lg/s)\n"
							"= a%s%Lg%s * m%s%Lg%s\n",

							F_GREEN, points, F_RESET, p_gain,
							F_RED, a, F_RESET,
							F_BLUE, m, F_RESET
						);
					}

					if (u_bonusaffectgain) {
						fprintf(
							stdout,

							"pending currencies: a%s%Lg%s, m%s%Lg%s %s(bonuses active)%s\n",

							F_RED, a_pending, F_RESET,
							F_BLUE, m_pending, F_RESET,
							F_YELLOW, F_RESET
						);
					} else {
						fprintf(
							stdout,

							"pending currencies: a%s%Lg%s, m%s%Lg%s\n",

							F_RED, a_pending, F_RESET,
							F_BLUE, m_pending, F_RESET
						);
					}

                    fflush(stdout);
                    nanosleep(&idleloop_treq, NULL);
                }

                fprintf(stdout, "\nexiting idle...\n");
                disable_stophandler();

                break;
            }
			case '2': {
                enable_stophandler();

				struct termios oldt, newt;
				tcgetattr(STDIN_FILENO, &oldt);
				newt = oldt;
				newt.c_lflag &= ~(ICANON);
				newt.c_cc[VMIN] = 1;
				newt.c_cc[VTIME] = 0;
				tcsetattr(STDIN_FILENO, TCSANOW, &newt);

				char c;
				long double keystrokes_pending = 0;

				fprintf(stdout, "\n");
				fprintf(stdout, "MASH YOUR KEYBOARD!!! (^C to exit)\n");

                terminated = 0;

                while (!terminated) {
					read(STDIN_FILENO, &c, 1);
					keystrokes_pending++;


					ter__clearline();
					fprintf(stdout, "\r[%s+%.0Lf%s] ", F_MAGENTA, keystrokes_pending, F_RESET);
					fflush(stdout);
                }

                fprintf(stdout, "\nexiting active...\n");
                disable_stophandler();
				tcsetattr(STDIN_FILENO, TCSANOW, &oldt);

				keystrokes += keystrokes_pending;

				fprintf(
					stdout,

					"you gained %s%.0Lf%s keystrokes!\n you now have %s%.0Lf%s keystrokes.\n",

					F_MAGENTA, keystrokes_pending, F_RESET,
					F_MAGENTA, keystrokes, F_RESET
				);

				ter__pressenter();
                break;
			}
			case 'u': {
                enable_stophandler();

				terminated = 0;

				fprintf(
					stdout,
					"welcome to the upgrade shop!\n"
					"press l to view the list of all available upgrades.\n"
					"press q or ^C to exit upgrade shop.\n"
					"\n"
				);

				char buf[1000];

				while (!terminated) {
					fprintf(stdout, " :: ");

					if (fgets(buf, sizeof(buf), stdin) == NULL) {
						break;
					}

					buf[strcspn(buf, "\n")] = '\0';

					if (strcmp(buf, "q") == 0) {
						break;
					} else if (strcmp(buf, "l") == 0) {
						fprintf(
							stdout,
							"b1 - gain a bonus to m depending on points [cost: 1e4, purchased: %s]\n"
							"b2 - gain a bonus to ag and mg depending on points [cost: 1e10, purchased: %s]\n"
							"b3 - gain an even stronger bonus to m depending on points and a [cost: 1e15, purchased: %s]\n"
							"p1 - half of your points remain on prestige annihilation [cost: 1e6, purchased: %s]\n"
							"p2 - remove the prestige interval entirely [cost: 1e12, purchased: %s]\n"

							,

							u_bonus ? "yes" : "no",
							u_bonusaffectgain ? "yes" : "no",
							u_strongbonus ? "yes" : "no",
							u_persistentpoints ? "yes" : "no",
							u_instantprestige ? "yes" : "no"
						);
					} else if (strcmp(buf, "b1") == 0) {
						bool_upgrade(&u_bonus, &points, 1e4L);
					} else if (strcmp(buf, "b2") == 0) {
						bool_upgrade(&u_bonusaffectgain, &points, 1e10L);
					} else if (strcmp(buf, "b3") == 0) {
						bool_upgrade(&u_strongbonus, &points, 1e15L);
					} else if (strcmp(buf, "p1") == 0) {
						bool_upgrade(&u_persistentpoints, &points, 1e6L);
					} else if (strcmp(buf, "p2") == 0) {
						bool_upgrade(&u_instantprestige, &points, 1e12L);
					} else {
						fprintf(stdout, "%sinvalid option: '%s'%s\n", F_RED, buf, F_RESET);
					}
				}

                fprintf(stdout, "\nexiting upgrades...\n");
                disable_stophandler();
				break;
			}
            case 'p': {
                if (a_pending == 0 && m_pending == 0) {
                    fprintf(stdout, "%syou cannot prestige without pending currencies.%s\n", F_RED, F_RESET);
                    break;
                }

				if (!u_instantprestige) {
					// linear decrease, capped at 1 second (1e10 points)
					long double prestige_interval = fmaxl(1.0L, 10.0L - log10l(points + 1.0L));

					struct timespec prestige_treq = {
						.tv_sec = (time_t)prestige_interval,
						.tv_nsec = (long)((prestige_interval - (time_t)prestige_interval) * 1000000000.0L)
					};

					fprintf(stdout, "\n");

					fprintf(
						stdout,

						"%sprestige in progress...%s\n"
						"you will gain your pending currency after %s%.2Lf seconds%s.\n"
						"%s(the interval is calculated with your points)%s\n"
						"do not interrupt; you will lose unsaved progress.\n",

						S_BOLD, RESET,
						F_MAGENTA, prestige_interval, F_RESET,
						S_DIM, RESET
					);

					fflush(stdout);

                    nanosleep(&prestige_treq, NULL);
				}

				// diminishing returns
				long double a_keystrokemult = 1.0L + 0.1L * sqrtl(keystrokes);
				long double m_keystrokemult = 1.0L + 0.05L * sqrtl(keystrokes);

				a_pending *= a_keystrokemult;
				m_pending *= m_keystrokemult;

                a += a_pending;
                m += m_pending;

                fprintf(stdout, "\n");

                fprintf(
					stdout,
					"%sprestige complete!%s\n"
					"you gain %sx%Lg%s a and %sx%Lg%s m thanks to your %s%.0Lg%s keystrokes.\n"
					"you gained a%s%Lg%s, m%s%Lg%s! you now have a%s%Lg%s, m%s%Lg%s.\n",

					S_BOLD, RESET,
					F_MAGENTA, a_keystrokemult, F_RESET,
					F_MAGENTA, m_keystrokemult, F_RESET,
					F_MAGENTA, keystrokes, F_RESET,
					F_RED, a_pending, F_RESET,
					F_BLUE, m_pending, F_RESET,
					F_RED, a, F_RESET,
					F_BLUE, m, F_RESET
				);

				if (!u_persistentpoints) {
					points = 0;

					fprintf(
						stdout,
						"in return, your points have been %sannihilated%s to 0.\n",

						F_RED, F_RESET
					);
				} else {
					points = points / 2;

					fprintf(
						stdout,
						"your points have been %sannihilated%s to %s%Lg%s.\n",

						F_RED, F_RESET,
						F_GREEN, points, F_RESET
					);
				}

                fprintf(stdout, "\n");

				keystrokes = 0;

                a_pending = 0;
                m_pending = 0;

                res = save(&a, &m);
                if (res != 0) {
                    return EXIT_FAILURE;
                }

				ter__pressenter();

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
