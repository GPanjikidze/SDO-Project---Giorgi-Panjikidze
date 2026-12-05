# Password Cracking Time Calculator

A C program that estimates how long it takes to brute-force a password.

The key idea is exponential growth:

```
combinations = charset_size ^ length
```

## Build and run

```
gcc -o crack crack.c -lm
./crack 36 8 10000000000
```

Arguments: `<charset_size> <length> <guesses_per_second>`

```
36 ^ 8 = 2821109907456
Worst case: 282.1 seconds
```
