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
#include "fs.h"
#include "signals.h"

volatile sig_atomic_t terminated = 0;

void print_help() {
    fprintf(
        stdout,
        "%shello, and welcome to the beautiful world of %sinCremental%s!%s\n"
        "this is a very basic %s(and boring)%s incremental game that i made in C.\n"
        "for in-depth explanations & a guide, please refer to %sTRICKS.md%s.\n"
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

		,

        S_BOLD, F_CYAN, F_RESET, RESET,
        S_DIM, RESET, S_BOLD, RESET
        // S_BOLD, RESET,
        // S_BOLD, RESET,
        // S_BOLD, RESET
    );

    fprintf(
        stdout,
        "select from one of the following options:\n"
        "  [%s1%s]-%sidle mode%s\n"
        "  [%s2%s]-%sactive mode%s\n"
        "  [%su%s]-%supgrades%s\n"
        "  [%sp%s]-%sprestige & save%s\n"
        "  [%sq%s]-%squit%s\n",

		F_MAGENTA, RESET, S_BOLD, RESET,
		F_MAGENTA, RESET, S_BOLD, RESET,
		F_MAGENTA, RESET, S_BOLD, RESET,
		F_MAGENTA, RESET, S_BOLD, RESET,
		F_MAGENTA, RESET, S_BOLD, RESET // the humble cube of styles
    );
}

int bool_upgrade(bool *flag, long double *currency, long double cost) {
	if (*flag) {
		fprintf(stdout, "%syou already have this upgrade!%s\n", F_YELLOW, F_RESET);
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

long double calculate_ak(long double keystrokes) {
	return 1.0L + 0.1L * powl(keystrokes, 0.4L);
}

long double calculate_mk(long double keystrokes) {
	return 1.0L + 0.05L * powl(keystrokes, 0.4L);
}

int showprestigegains(long double keystrokes, long double a_pending, long double m_pending, char message[]) {
	if (keystrokes != 0) {
		fprintf(
			stdout,

			"%s"
			"a%s%Lg%s "
			"%s(%Lg%sx%Lg%s)%s, "
			"m%s%Lg%s "
			"%s(%Lg%sx%Lg%s)%s\n"

			,

			message,

			F_RED, a_pending * calculate_ak(keystrokes), F_RESET,
			S_DIM, a_pending, F_MAGENTA, calculate_ak(keystrokes), F_RESET, RESET,
			F_BLUE, m_pending * calculate_mk(keystrokes), F_RESET,
			S_DIM, m_pending, F_MAGENTA, calculate_mk(keystrokes), F_RESET, RESET
		);
	} else {
		fprintf(
			stdout,

			"%s"
			"a%s%Lg%s, m%s%Lg%s\n"

			,

			message,
			F_RED, a_pending, F_RESET,
			F_BLUE, m_pending, F_RESET
		);
	}

	return 0;
}

int main() {
	ter__clearscreen();

    long double points = 0;
	long double pps = 0;
	long double p_log10 = 0;

    long double a = 0.1;
	long double a_log10 = 0;
    long double a_pending = 0;

    long double m = 1;
    long double m_pending = 0;

    long double bonus = 0;
	long double keystrokes = 0;

	bool cr_first = false;
	bool cr_second = false;

    bool u_bonus = false;
	bool u_bonusaffectgain = false;
	bool u_strongbonus = false;
	bool u_instantprestige = false;

	bool u_persistentpoints = false;

	bool u_strongkeys = false;

    const struct timespec idleloop_treq = {
        .tv_sec = 0,
        .tv_nsec = 100000000
    };

    int res;

    res = inC__load(&a, &m);
    if (res != 0) {
        return EXIT_FAILURE;
    }

	ter__clearscreen();
	print_help();

    int buf;
    int c;

    while (1) {
		if (points < 0 || a < 0 || m < 0 || bonus < 0) {
			fprintf(stdout, "negative value");
			return EXIT_FAILURE;
		}

        fprintf(stdout, "\n----------\n");
        fprintf(stdout, "choose an option\n: ");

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

					ter__clearscreen();

					if (points >= 3.408e38L) {
						cr_first = true;
					} else {
						cr_first = false;
					}

					if (points >= 1e100L) {
						cr_second = true;
					} else {
						cr_second = false;
					}

					if (cr_first) {
						fprintf(stdout, "%s[first strike] your points have exceeded 3.4e38; your gains are being reduced by ^0.9.%s\n", S_DIM, RESET);
					}

					if (cr_second) {
						fprintf(stdout, "%s[second strike] your points have exceeded 1e100; your p/s is being reduced by ^0.95.%s\n", S_DIM, RESET);
					}

					p_log10 = log10l(points + 1);
					a_log10 = log10l(a + 1);

					if (u_bonus) {
						if (u_strongbonus) {
							bonus = p_log10 * 10L + powl(a_log10, 0.1L) + m / 3;
						} else {
							bonus = p_log10 * 2L + powl(a_log10, 0.1L);
						}
						pps = a * (m + bonus);
					} else {
						bonus = 0;
						pps = a * m;
					}

					a_base = powl(points, 0.5L) / 2 + (p_log10 + 1) / 10;
					m_base = powl(a, 0.15L) + (p_log10 + 1) / 10;

					a_base *= m;
					m_base /= 10;

					if (u_bonusaffectgain) {
						a_base *= bonus / 10 + 1;
						m_base *= bonus / 2 + 1;
					}

					if (cr_first) {
						a_base = powl(a_base, 0.9L);
						m_base = powl(m_base, 0.9L);
					}

					if (cr_second) {
						pps = powl(pps, 0.95L);
					}

					a_pending = a_base;
					m_pending = m_base;
					points += pps * dt;

					// this is fine.
					if (u_bonus) {
						fprintf(
							stdout,

							"\ryou have %s%Lg%s points (%Lg/s),\n"
							"which is calculated by a%s%Lg%s * (m%s%Lg%s + b%s%Lg%s).\n",

							F_GREEN, points, F_RESET, pps,
							F_RED, a, F_RESET,
							F_BLUE, m, F_RESET,
							F_YELLOW, bonus, F_RESET
						);
					} else {
						fprintf(
							stdout,

							"\ryou have %s%Lg%s points (%Lg/s),\n"
							"which is calculated by a%s%Lg%s * m%s%Lg%s.\n",

							F_GREEN, points, F_RESET, pps,
							F_RED, a, F_RESET,
							F_BLUE, m, F_RESET
						);
					}

					fprintf(stdout, "\n");

					showprestigegains(keystrokes, a_pending, m_pending, "prestige gains: ");

					if (u_bonusaffectgain) {
						fprintf(
							stdout,

							"%sb2 is boosting your prestige gains even further.%s\n",

							F_YELLOW, F_RESET
						);
					};

                    fflush(stdout);
                    nanosleep(&idleloop_treq, NULL);
                }

                fprintf(stdout, "\nexiting idle...\n");
                disable_stophandler();

				ter__clearscreen();
				print_help();

                break;
            }
			case '2': {
				if (points <= 1000) {
					fprintf(
						stdout,
						"%syou need at least 1000 points to use active mode!%s\n",
						F_RED, F_RESET
					);
					break;
				}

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
					keystrokes_pending += u_strongkeys ? 3 : 1;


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
							"[b1]-[cost: 5e4, purchased: %s]::gain a bonus to m depending on points\n"
							"[b2]-[cost: 1e10, purchased: %s]::gain a bonus to prestige gains depending on points\n"
							"[b3]-[cost: 1e20, purchased: %s]::strengthen b1\n"
							"[p1]-[cost: 2e7, purchased: %s]::retain 50%% of your points upon prestige annihilation\n"
							"[p2]-[cost: 1e30, purchased: %s]::remove the prestige interval\n"
							"[k1]-[cost: 5e13, purchased: %s]::you gain 3x more keystrokes\n"

							,

							u_bonus ? TRUE : FALSE,
							u_bonusaffectgain ? TRUE : FALSE,
							u_strongbonus ? TRUE : FALSE,
							u_persistentpoints ? TRUE : FALSE,
							u_instantprestige ? TRUE : FALSE,
							u_strongkeys ? TRUE : FALSE
						);
					} else if (strcmp(buf, "b1") == 0) {
						bool_upgrade(&u_bonus, &points, 5e4L);
					} else if (strcmp(buf, "b2") == 0) {
						bool_upgrade(&u_bonusaffectgain, &points, 1e10L);
					} else if (strcmp(buf, "b3") == 0) {
						bool_upgrade(&u_strongbonus, &points, 1e20L);
					} else if (strcmp(buf, "p1") == 0) {
						bool_upgrade(&u_persistentpoints, &points, 2e7L);
					} else if (strcmp(buf, "p2") == 0) {
						bool_upgrade(&u_instantprestige, &points, 1e30L);
					} else if (strcmp(buf, "k1") == 0) {
						bool_upgrade(&u_strongkeys, &points, 5e13L);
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
					long double prestige_interval = fmaxl(1.0L, 10.0L - 0.45L * log10l(points + 1.0L));

					struct timespec prestige_treq = {
						.tv_sec = (time_t)prestige_interval,
						.tv_nsec = (long)((prestige_interval - (time_t)prestige_interval) * 1000000000.0L)
					};

					fprintf(stdout, "\n");

					fprintf(
						stdout,

						"%sprestige in progress...%s\n"
						"you will gain your prestige gains after %s%.2Lf seconds%s. %s(calculated with your points)%s\n"
						"do not interrupt; you will lose unsaved progress.\n",

						S_BOLD, RESET,
						F_MAGENTA, prestige_interval, F_RESET,
						S_DIM, RESET
					);


					showprestigegains(keystrokes, a_pending, m_pending, "you will gain: ");

					fflush(stdout);

                    nanosleep(&prestige_treq, NULL);
				}

                fprintf(stdout, "\n");

                fprintf(
					stdout,
					"%sprestige complete!%s\n",
					S_BOLD, RESET
				);


				showprestigegains(keystrokes, a_pending, m_pending, "you gained: ");

				if (!u_persistentpoints) {
					points = 0;

					fprintf(
						stdout,
						"in return, points have been %sannihilated%s to 0.\n",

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

				long double ak = calculate_ak(keystrokes);
				long double mk = calculate_mk(keystrokes);

				a_pending *= ak;
				m_pending *= mk;

                a += a_pending;
                m += m_pending;

				keystrokes = 0;

                a_pending = 0;
                m_pending = 0;

                res = inC__save(&a, &m);
                if (res != 0) {
                    return EXIT_FAILURE;
                }

                break;
            }
            case 'q': {
                res = inC__save(&a, &m);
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
                    "%sinvalid option%s\n",
                    F_RED, F_RESET
                );
            }
        }
    }
}
