/*
 * crack.c - Password cracking time calculator
 *
 * Usage: crack <charset_size> <length> <guesses_per_second>
 *
 * Core idea (exponential growth):
 *   combinations = charset_size ^ length
 * Every extra character multiplies the work by charset_size.
 *
 * Probability idea (like the blackjack odds from class):
 *   chance of success in one hour = guesses in one hour / combinations
 */

#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MIN_CHARSET 2
#define MAX_CHARSET 256
#define MIN_LENGTH 1
#define MAX_LENGTH 64
#define SECONDS_PER_YEAR (365.0L * 24.0L * 3600.0L)

typedef struct {
    const char *name;
    long double seconds;
} Unit;

/* Largest unit first */
static const Unit UNITS[] = {
    {"centuries", 100.0L * SECONDS_PER_YEAR},
    {"years", SECONDS_PER_YEAR},
    {"days", 86400.0L},
    {"hours", 3600.0L},
    {"minutes", 60.0L},
    {"seconds", 1.0L},
};
#define UNIT_COUNT (sizeof(UNITS) / sizeof(UNITS[0]))

/* Parse a whole number inside [min, max]. Returns 1 on success. */
static int parse_whole(const char *text, long long min, long long max,
                       long long *out) {
    char *end = NULL;
    errno = 0;
    long long value = strtoll(text, &end, 10);
    if (end == text || *end != '\0' || errno == ERANGE) {
        return 0;
    }
    if (value < min || value > max) {
        return 0;
    }
    *out = value;
    return 1;
}

/* Parse a positive, finite number (2e9 is allowed). Returns 1 on success. */
static int parse_rate(const char *text, long double *out) {
    char *end = NULL;
    errno = 0;
    long double value = strtold(text, &end);
    if (end == text || *end != '\0' || errno == ERANGE) {
        return 0;
    }
    if (!isfinite(value) || value <= 0.0L) {
        return 0;
    }
    *out = value;
    return 1;
}

/*
 * charset ^ length. If the result fits in 64 bits we keep the exact integer
 * (*exact = 1, value in *exact_value); otherwise we fall back to powl().
 */
static long double keyspace(long long charset, long long length, int *exact,
                            unsigned long long *exact_value) {
    unsigned long long value = 1;
    *exact = 1;
    for (long long i = 0; i < length; i++) {
        if (value > ULLONG_MAX / (unsigned long long)charset) {
            *exact = 0;
            break;
        }
        value *= (unsigned long long)charset;
    }
    if (*exact) {
        *exact_value = value;
        return (long double)value;
    }
    return powl((long double)charset, (long double)length);
}

static void format_time(long double seconds, char *buffer, size_t size) {
    if (seconds < 1.0L) {
        snprintf(buffer, size, "less than 1 second");
        return;
    }
    for (size_t i = 0; i < UNIT_COUNT; i++) {
        if (seconds >= UNITS[i].seconds) {
            long double value = seconds / UNITS[i].seconds;
            if (value >= 1e6L) {
                snprintf(buffer, size, "%.2Le %s", value, UNITS[i].name);
            } else {
                snprintf(buffer, size, "%.1Lf %s", value, UNITS[i].name);
            }
            return;
        }
    }
    snprintf(buffer, size, "less than 1 second");
}

static const char *rating(long double average_seconds) {
    if (average_seconds < 60.0L) return "VERY WEAK";
    if (average_seconds < 86400.0L) return "WEAK";
    if (average_seconds < SECONDS_PER_YEAR) return "MODERATE";
    if (average_seconds < 1000.0L * SECONDS_PER_YEAR) return "STRONG";
    return "VERY STRONG";
}

#ifndef UNIT_TEST /* test_crack.c defines this to reuse the functions above */
int main(int argc, char *argv[]) {
    if (argc != 4) {
        fprintf(stderr,
                "Usage: %s <charset_size> <length> <guesses_per_second>\n",
                argv[0]);
        return 1;
    }

    long long charset = 0;
    long long length = 0;
    long double rate = 0.0L;

    if (!parse_whole(argv[1], MIN_CHARSET, MAX_CHARSET, &charset)) {
        fprintf(stderr,
                "Error: charset size must be a whole number between %d and %d\n",
                MIN_CHARSET, MAX_CHARSET);
        return 1;
    }
    if (!parse_whole(argv[2], MIN_LENGTH, MAX_LENGTH, &length)) {
        fprintf(stderr,
                "Error: length must be a whole number between %d and %d\n",
                MIN_LENGTH, MAX_LENGTH);
        return 1;
    }
    if (!parse_rate(argv[3], &rate)) {
        fprintf(stderr,
                "Error: guesses per second must be a number greater than 0\n");
        return 1;
    }

    int exact = 0;
    unsigned long long exact_value = 0;
    long double combos = keyspace(charset, length, &exact, &exact_value);

    long double worst = combos / rate;
    long double average = worst / 2.0L; /* on average you find it halfway */
    long double guesses_per_hour = rate * 3600.0L;
    long double chance = (guesses_per_hour >= combos)
                             ? 100.0L
                             : 100.0L * guesses_per_hour / combos;

    char worst_text[64];
    char average_text[64];
    format_time(worst, worst_text, sizeof(worst_text));
    format_time(average, average_text, sizeof(average_text));

    printf("%lld ^ %lld = ", charset, length);
    if (exact) {
        printf("%llu\n", exact_value);
    } else {
        printf("%.3Le\n", combos);
    }
    printf("Worst case: %s\n", worst_text);
    printf("Average: %s\n", average_text);
    printf("Chance in 1 hour: %.3Lg%%\n", chance);
    printf("Rating: %s\n", rating(average));
    return 0;
}
#endif /* UNIT_TEST */
