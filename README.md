# Password Cracking Time Calculator

A small DevOps project: a C program that calculates how long it takes to brute-force a password, packaged with Docker, run on Kubernetes, tested and automated with GitHub Actions, and exposed through a simple website.

## The idea

A password made of `N` possible characters and `L` positions has

```
combinations = N ^ L
```

possible values. This is **exponential growth**: adding one character multiplies the work by `N`. Given an attacker speed (guesses per second) the program reports:

- the number of combinations (`N ^ L`)
- worst-case time (try everything) and average time (find it halfway)
- the **chance of success within 1 hour** (a probability, like the odds in the blackjack exercise)
- a strength rating from `VERY WEAK` to `VERY STRONG`

```
$ docker run --rm crack:1.0 36 8 10000000000
36 ^ 8 = 2821109907456
Worst case: 4.7 minutes
Average: 2.4 minutes
Chance in 1 hour: 100%
Rating: WEAK
```

Arguments: `<charset_size> <length> <guesses_per_second>`. Invalid input prints an error and exits with code 1 (that is what makes `Job-bad.yaml` fail on purpose).

## Files

| File | Purpose |
| --- | --- |
| `crack.c` | The calculation (C) |
| `Dockerfile` | Multi-stage build: compile in `gcc`, run in a tiny `scratch` image as a non-root user |
| `test.sh` | Tests for the program|
| `.gitignore` | Ignores build output |

## Level 0 - Git

```
git init
git branch -M main
git add .
git commit -m "Initial commit"
git remote add origin <your-repo-url>
git push -u origin main
```

## Level 1 - Docker

```
docker build -t crack:1.0 .
docker run --rm crack:1.0 36 8 10000000000
docker run --rm crack:1.0 abc 8 100          # error message
docker images crack:1.0                       # image size
docker build --build-arg VERSION=1.1 -t crack:1.1 .
docker inspect crack:1.1                      # find the version label
bash test.sh                                  # all tests must pass
```
