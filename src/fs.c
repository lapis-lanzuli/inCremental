#include <stdio.h>

#include "terminals.h"
#include "fs.h"

int inC__load(long double *a, long double *m) {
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

int inC__save(long double *a, long double *m) {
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
