/*
 * crack.c - Password cracking time calculator (first version)
 *
 * Usage: crack <charset_size> <length> <guesses_per_second>
 *
 * combinations = charset_size ^ length
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr,
                "Usage: %s <charset_size> <length> <guesses_per_second>\n",
                argv[0]);
        return 1;
    }

    double charset = atof(argv[1]);
    double length = atof(argv[2]);
    double rate = atof(argv[3]);

    double combos = pow(charset, length);
    double seconds = combos / rate;

    printf("%.0f ^ %.0f = %.0f\n", charset, length, combos);
    printf("Worst case: %.1f seconds\n", seconds);
    return 0;
}
