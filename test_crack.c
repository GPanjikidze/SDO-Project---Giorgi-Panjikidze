/*
 * test_crack.c - unit tests for the functions in crack.c
 *
 * crack.c is included directly (with UNIT_TEST defined, which switches off its
 * main) so we can call its internal functions.
 *
 *   gcc -Wall -Wextra -Werror -o test_crack test_crack.c -lm
 *   ./test_crack
 */

#define UNIT_TEST
#include "crack.c"

#include <string.h>

static int total = 0;
static int failures = 0;

#define CHECK(cond)                                              \
    do {                                                         \
        total++;                                                 \
        if (cond) {                                              \
            printf("PASS: %s\n", #cond);                         \
        } else {                                                 \
            failures++;                                          \
            printf("FAIL: %s (line %d)\n", #cond, __LINE__);     \
        }                                                        \
    } while (0)

/* true if a and b differ by less than a relative tolerance */
static int close_to(long double a, long double b, long double tolerance) {
    return fabsl(a - b) <= tolerance * fabsl(b);
}

/* format_time() into a static buffer so it can be used inside CHECK() */
static const char *ft(long double seconds) {
    static char buffer[64];
    format_time(seconds, buffer, sizeof(buffer));
    return buffer;
}

static void test_parse_whole(void) {
    long long v = 0;
    CHECK(parse_whole("36", 2, 256, &v) == 1 && v == 36);
    CHECK(parse_whole("2", 2, 256, &v) == 1 && v == 2);     /* lower bound */
    CHECK(parse_whole("256", 2, 256, &v) == 1 && v == 256); /* upper bound */
    CHECK(parse_whole("1", 2, 256, &v) == 0);               /* below range */
    CHECK(parse_whole("257", 2, 256, &v) == 0);             /* above range */
    CHECK(parse_whole("-5", 2, 256, &v) == 0);
    CHECK(parse_whole("abc", 2, 256, &v) == 0);
    CHECK(parse_whole("12x", 2, 256, &v) == 0);             /* trailing junk */
    CHECK(parse_whole("3.5", 2, 256, &v) == 0);             /* not whole */
    CHECK(parse_whole("", 2, 256, &v) == 0);
    CHECK(parse_whole("99999999999999999999", 2, 256, &v) == 0); /* overflow */
}

static void test_parse_rate(void) {
    long double rate = 0.0L;
    CHECK(parse_rate("100", &rate) == 1 && close_to(rate, 100.0L, 1e-12L));
    CHECK(parse_rate("2e9", &rate) == 1 && close_to(rate, 2e9L, 1e-12L));
    CHECK(parse_rate("1.5", &rate) == 1 && close_to(rate, 1.5L, 1e-12L));
    CHECK(parse_rate("0", &rate) == 0);
    CHECK(parse_rate("-1", &rate) == 0);
    CHECK(parse_rate("abc", &rate) == 0);
    CHECK(parse_rate("", &rate) == 0);
    CHECK(parse_rate("inf", &rate) == 0);
    CHECK(parse_rate("nan", &rate) == 0);
    CHECK(parse_rate("10x", &rate) == 0);
}

static void test_keyspace(void) {
    int exact = 0;
    unsigned long long value = 0;
    long double result;

    result = keyspace(36, 8, &exact, &value);
    CHECK(exact == 1 && value == 2821109907456ULL);
    CHECK(close_to(result, 2821109907456.0L, 1e-15L));

    keyspace(2, 1, &exact, &value);
    CHECK(exact == 1 && value == 2ULL);

    keyspace(10, 4, &exact, &value);
    CHECK(exact == 1 && value == 10000ULL);

    /* the edge of 64-bit integers: 2^63 still fits, 2^64 does not */
    keyspace(2, 63, &exact, &value);
    CHECK(exact == 1 && value == 9223372036854775808ULL);

    result = keyspace(2, 64, &exact, &value);
    CHECK(exact == 0);
    CHECK(close_to(result, 18446744073709551616.0L, 1e-12L));

    keyspace(256, 8, &exact, &value); /* 256^8 == 2^64 */
    CHECK(exact == 0);

    result = keyspace(94, 12, &exact, &value);
    CHECK(exact == 0);
    CHECK(close_to(result, 4.75920314814253376e23L, 1e-9L));

    /* exponential growth: one more character multiplies the work by charset */
    long double a = keyspace(62, 8, &exact, &value);
    long double b = keyspace(62, 9, &exact, &value);
    CHECK(close_to(b / a, 62.0L, 1e-12L));
}

static void test_format_time(void) {
    CHECK(strcmp(ft(0.0L), "less than 1 second") == 0);
    CHECK(strcmp(ft(0.5L), "less than 1 second") == 0);
    CHECK(strcmp(ft(1.0L), "1.0 seconds") == 0);
    CHECK(strcmp(ft(50.0L), "50.0 seconds") == 0);
    CHECK(strcmp(ft(60.0L), "1.0 minutes") == 0);
    CHECK(strcmp(ft(150.0L), "2.5 minutes") == 0);
    CHECK(strcmp(ft(3600.0L), "1.0 hours") == 0);
    CHECK(strcmp(ft(86400.0L), "1.0 days") == 0);
    CHECK(strcmp(ft(SECONDS_PER_YEAR), "1.0 years") == 0);
    CHECK(strcmp(ft(100.0L * SECONDS_PER_YEAR), "1.0 centuries") == 0);
    CHECK(strstr(ft(1e30L), "e+") != NULL);        /* huge: scientific */
    CHECK(strstr(ft(1e30L), "centuries") != NULL);
}

static void test_rating(void) {
    CHECK(strcmp(rating(0.0L), "VERY WEAK") == 0);
    CHECK(strcmp(rating(59.9L), "VERY WEAK") == 0);
    CHECK(strcmp(rating(60.0L), "WEAK") == 0);
    CHECK(strcmp(rating(86399.0L), "WEAK") == 0);
    CHECK(strcmp(rating(86400.0L), "MODERATE") == 0);
    CHECK(strcmp(rating(SECONDS_PER_YEAR - 1.0L), "MODERATE") == 0);
    CHECK(strcmp(rating(SECONDS_PER_YEAR), "STRONG") == 0);
    CHECK(strcmp(rating(1000.0L * SECONDS_PER_YEAR - 1.0L), "STRONG") == 0);
    CHECK(strcmp(rating(1000.0L * SECONDS_PER_YEAR), "VERY STRONG") == 0);
    CHECK(strcmp(rating(1e30L), "VERY STRONG") == 0);
}

int main(void) {
    test_parse_whole();
    test_parse_rate();
    test_keyspace();
    test_format_time();
    test_rating();

    printf("\nPassed: %d  Failed: %d\n", total - failures, failures);
    return failures == 0 ? 0 : 1;
}
