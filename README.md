# Password Cracking Time Calculator

A C program that estimates how long it takes to brute-force a password.

The key idea is exponential growth:

```
combinations = charset_size ^ length
```

It also reports the **chance of success within 1 hour** (a probability, like the
odds in the blackjack exercise) and a strength rating.

## Build and run

```
gcc -O2 -o crack crack.c -lm
./crack 36 8 10000000000
```

Arguments: `<charset_size> <length> <guesses_per_second>`

```
36 ^ 8 = 2821109907456
Worst case: 4.7 minutes
Average: 2.4 minutes
Chance in 1 hour: 100%
Rating: WEAK
```

Invalid input (for example `abc`) prints an error message and exits with code 1.
