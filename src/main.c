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

void print_help(bool active, bool mp) {
    fprintf(
        stdout,
        "%shello, and welcome to the beautiful world of %sinCremental%s!%s\n"
        "this is a very basic %s(and boring)%s incremental game that i made in C.\n"
        "for in-depth explanations & a guide, please refer to %sTRICKS.md%s.\n"

		,

        S_BOLD, F_CYAN, F_RESET, RESET,
        S_DIM, RESET, S_BOLD, RESET
    );

	if (!mp) {
		fprintf(
			stdout,
			"select from one of the following options:\n"
			"  [%s1%s]-%sidle mode%s\n"
			"  [%s2%s]-%sactive mode%s\n"
			"  [%su%s]-%supgrades%s\n"
			"  [%sp%s]-%sprestige%s\n"
			"  [%sq%s]-%squit%s\n",

			F_MAGENTA, RESET, S_BOLD, RESET,
			active ? F_MAGENTA : S_DIM, RESET, S_BOLD, RESET,
			F_MAGENTA, RESET, S_BOLD, RESET,
			F_MAGENTA, RESET, S_BOLD, RESET,
			F_MAGENTA, RESET, S_BOLD, RESET
		);
	} else {
		fprintf(
			stdout,
			"select from one of the following options:\n"
			"  [%s1%s]-%sidle mode%s\n"
			"  [%s2%s]-%sactive mode%s\n"
			"  [%su%s]-%supgrades%s\n"
			"  [%sp%s]-%sprestige%s\n"
			"  [%sz%s]-%sprestige shop%s\n"
			"  [%sm%s]-%smega prestige%s\n"
			"  [%sq%s]-%squit%s\n",

			F_MAGENTA, RESET, S_BOLD, RESET,
			active ? F_MAGENTA : S_DIM, RESET, S_BOLD, RESET,
			F_MAGENTA, RESET, S_BOLD, RESET,
			F_MAGENTA, RESET, S_BOLD, RESET,
			F_CYAN, RESET, S_BOLD, RESET,
			F_CYAN, RESET, S_BOLD, RESET,
			F_MAGENTA, RESET, S_BOLD, RESET
		);
	}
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
	return fminl(5.0L, 1.0L + 0.1L * powl(keystrokes, 0.4L));
}

long double calculate_mk(long double keystrokes) {
	return fminl(5.0L, 1.0L + 0.05L * powl(keystrokes, 0.4L));
}

long double calculate_pi(long double points) {
	return fmaxl(1.0L, 10.0L - 0.45L * log10l(points + 1.0L));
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

	long double i = 0;
	long double i_cost = 10;
	long double i_mult = 1;

    bool u_bonus = false;
	bool u_bonusaffectgain = false;
	bool u_strongbonus = false;
	bool u_instantprestige = false;

	bool u_persistentpoints = false;

	bool u_strongkeys = false;
	bool u_strongimult = false;

	bool CR1 = false;
	bool CR2 = false;

	long double CR1_THRESHOLD = 3.40e38;
	long double CR2_THRESHOLD = 1e80;

    const struct timespec idleloop_treq = {
        .tv_sec = 0,
        .tv_nsec = 100000000
    };

    int res;

    res = inC__load(&a, &m);
    if (res != 0) {
        return EXIT_FAILURE;
    }

    int buf;
    int c;

	struct termios oldt, newt;

    while (1) {
		ter__clearscreen();
		print_help(points >= 1e6, points >= CR1_THRESHOLD);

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
				ter__enableinstant(&oldt, &newt);

                terminated = 0;

				int reql = 6;

                for (int i = 1; i <= reql; i++) {
                    fprintf(stdout, "\n");
                }

				long double a_base = 0;
				long double m_base = 0;
				char c;

                while (!terminated) {
					i_cost = powl(10, 2 * i + 1);

					if (u_strongimult) {
						i_mult = powl(3, i);
					} else {
						i_mult = powl(2, i);
					}

					if (read(STDIN_FILENO, &c, 1) > 0) {
						if (c == '\n' || c == '\r') {
							if (points >= i_cost) {
								points -= i_cost;
								++i;
							}
						}
					}

					clock_gettime(CLOCK_MONOTONIC, &now);

					dt =
						(now.tv_sec - last.tv_sec) +
						(now.tv_nsec - last.tv_nsec) / 1000000000.0L;

					last = now;

					ter__clearscreen();

					CR1 = points >= CR1_THRESHOLD;
					CR2 = points >= CR2_THRESHOLD;

					p_log10 = log10l(points + 1);
					a_log10 = log10l(a + 1);

					if (u_bonus) {
						if (u_strongbonus) {
							bonus = p_log10 * 5L + powl(m, 0.3L);
						} else {
							bonus = p_log10 + powl(m, 0.25L);
						}
						pps = a * (m + bonus);
					} else {
						bonus = 0;
						pps = a * m;
					}

					pps *= i_mult;

					// a_base = powl(points, 0.5L) / 2 + (p_log10 + 1) / 10;
					// m_base = powl(a, 0.15L) + (p_log10 + 1) / 10;

					a_base = powl(a + 1, 0.7L) - 1 + powl(points, 0.25L) * (p_log10 + 1) / 100;
					m_base = powl(m + 1, 0.5L) - 1 + powl(a, 0.1L) * (p_log10 + 1) / 100;

					a_base *= m;
					m_base /= 10;

					if (u_bonusaffectgain) {
						a_base *= powl(bonus, 0.25L) + 1;
						m_base *= powl(bonus, 0.25L) + 1;
					}

					if (CR1) {
						pps = powl(pps, 0.95L);
					}

					if (CR2) {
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
							"which is calculated by a%s%Lg%s * (m%s%Lg%s + b%s%Lg%s) * i%s%Lg%s.\n",

							F_GREEN, points, F_RESET, pps,
							F_RED, a, F_RESET,
							F_BLUE, m, F_RESET,
							F_YELLOW, bonus, F_RESET,
							F_MAGENTA, i_mult, F_RESET
						);
					} else {
						fprintf(
							stdout,

							"\ryou have %s%Lg%s points (%Lg/s),\n"
							"which is calculated by a%s%Lg%s * m%s%Lg%s * i%s%Lg%s.\n",

							F_GREEN, points, F_RESET, pps,
							F_RED, a, F_RESET,
							F_BLUE, m, F_RESET,
							F_MAGENTA, i_mult, F_RESET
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

					fprintf(stdout, "\n");
					fprintf(stdout, "press ENTER to purchase i upgrade [%s%Lg%s, cost: %s%Lg%s points]\n", F_MAGENTA, i, F_RESET, F_GREEN, i_cost, F_RESET);
					fprintf(stdout, "press ^C to exit idle mode\n");

					if (CR1 || CR2) {
						fprintf(stdout, "\n");

						fprintf(
							stdout,
							"%s[!] you have cosmic radiation strikes that affect production.%s\n",

							S_DIM, RESET
						);

						if (CR1) {
							fprintf(stdout, "%s[CR1, %s3.4e38%s points] your p/s is being reduced by ^0.95.%s\n", S_DIM, F_GREEN, F_RESET, RESET);
						}
					}
                    fflush(stdout);
                    nanosleep(&idleloop_treq, NULL);
                }

                fprintf(stdout, "\nexiting idle...\n");
                disable_stophandler();
				ter__disableinstant(&oldt);

                break;
            }
			case '2': {
				if (points < 1e6) {
					fprintf(
						stdout,
						"%syou need at least a million points to use active mode!%s\n",
						F_RED, F_RESET
					);
					break;
				}

                enable_stophandler();
				ter__enableinstant(&oldt, &newt);

				char c;
				long double keystrokes_pending = 0;

				fprintf(stdout, "\n");
				fprintf(stdout, "MASH YOUR KEYBOARD!!! (^C to exit)\n");

                terminated = 0;

                while (!terminated) {
					if (read(STDIN_FILENO, &c, 1) > 0) {
						keystrokes_pending += u_strongkeys ? 3 : 1;
						ter__clearline();
						fprintf(stdout, "\r[%s+%.0Lf%s] ", F_MAGENTA, keystrokes_pending, F_RESET);
						fflush(stdout);
					}
                }

                fprintf(stdout, "\nexiting active...\n");
                disable_stophandler();
				ter__disableinstant(&oldt);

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
							"[i1]-[cost: 1e45, purchased: %s]::increase base i upgrade multiplier from 2x -> 3x\n"

							,

							u_bonus ? TRUE : FALSE,
							u_bonusaffectgain ? TRUE : FALSE,
							u_strongbonus ? TRUE : FALSE,
							u_persistentpoints ? TRUE : FALSE,
							u_instantprestige ? TRUE : FALSE,
							u_strongkeys ? TRUE : FALSE,
							u_strongimult ? TRUE : FALSE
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
					} else if (strcmp(buf, "i1") == 0) {
						bool_upgrade(&u_strongimult, &points, 1e40L);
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
					long double prestige_interval = calculate_pi(points);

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
