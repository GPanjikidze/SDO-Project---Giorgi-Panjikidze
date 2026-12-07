# Password Cracking Time Calculator

A small DevOps project: a **C program** that calculates how long it takes to brute-force a password, packaged with **Docker**, run on **Kubernetes**, tested and automated with **GitHub Actions**, and exposed through a simple **website**.

## Quick start

```
docker build -t crack:1.0 .
docker run --rm crack:1.0 36 8 10000000000
python3 server.py            # then open http://localhost:8000
```

Expected output of the `docker run` command (a lowercase + digits password of 8 characters, attacked by a GPU rig):

```
36 ^ 8 = 2821109907456
Worst case: 4.7 minutes
Average: 2.4 minutes
Chance in 1 hour: 100%
Rating: WEAK
```

Arguments: `<charset_size> <length> <guesses_per_second>`. Invalid input prints an error and exits with code 1 (that is what makes `Job-bad.yaml` fail on purpose).

## The idea

A password with `N` possible characters per position and `L` positions has

```
combinations = N ^ L
```

possible values. This is **exponential growth**: every extra character multiplies the attacker's work by `N`. With 62 characters (letters + digits) and an attacker making 10 billion guesses per second:

| Length | Combinations | Worst-case time |
| --- | --- | --- |
| 6 | 56,800,235,584 | 5.7 seconds |
| 7 | 3,521,614,606,208 | 5.9 minutes |
| 8 | 218,340,105,584,896 | 6.1 hours |
| 9 | 13,537,086,546,263,552 | 15.7 days |
| 10 | 839,299,365,868,340,224 | 2.7 years |

Four extra characters turn seconds into years. The program reports:

- **Combinations** (`N ^ L`), exact up to 64-bit integers and in scientific notation beyond that
- **Worst case**: the attacker tries every combination
- **Average**: half of the worst case (on average the password is found halfway through)
- **Chance in 1 hour**: a probability, `guesses in one hour / combinations`, capped at 100% (the same kind of odds calculation as the blackjack exercise)
- **Rating**, based on the average time:

| Average time | Rating |
| --- | --- |
| under 1 minute | VERY WEAK |
| under 1 day | WEAK |
| under 1 year | MODERATE |
| under 1000 years | STRONG |
| 1000 years or more | VERY STRONG |

Attacker speed is a parameter. Typical values used by the website: 100/sec (online login with rate limiting), 10,000/sec (offline attack on a slow hash such as bcrypt) and 10,000,000,000/sec (offline attack on a fast hash with GPUs).

**Limits of the model:** it assumes a truly random password. Real attackers try common words and patterns first, so a predictable password is weaker than this calculator says.

## Files

| File | Purpose |
| --- | --- |
| `crack.c` | The calculation (C) |
| `test_crack.c` | Unit tests for the functions inside `crack.c` |
| `Dockerfile` | Multi-stage build: compile in `gcc`, run in a tiny `scratch` image as a non-root user |
| `Job.yaml`, `Job-bad.yaml`, `CronJob.yaml` | Kubernetes: good Job, failing Job, scheduled Job |
| `.github/workflows/ci.yml` | Pipeline: `lint`, `build-and-test`, `kubernetes-test`, `publish` |
| `.github/workflows/ci-website.yml` | Pipeline that tests the website |
| `server.py`, `index.html` | Website; the server runs the Docker image and returns its output |
| `test.sh` | Command-line tests of the program (runs the Docker image) |
| `test-web.sh` | Tests of the website |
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

## Level 2 - Kubernetes (minikube, Docker Desktop or kind)

```
minikube start --driver=docker
minikube image load crack:1.0         # kind: kind load docker-image crack:1.0
kubectl apply -f Job.yaml
kubectl logs job/crack-job
kubectl apply -f Job-bad.yaml
kubectl get jobs                      # crack-bad-job shows Failed
kubectl logs job/crack-bad-job
kubectl apply -f CronJob.yaml
kubectl create job crack-manual --from=cronjob/crack-cron
kubectl logs job/crack-manual
kubectl delete -f Job.yaml -f Job-bad.yaml -f CronJob.yaml
kubectl delete job crack-manual
```

A Job cannot be edited after it is created: to change its `args`, delete it and apply it again.

## Level 3 - GitHub Actions

The workflows are already in `.github/workflows/`. Push to `main` and open the **Actions** tab:

1. `lint` - compiles with `-Wall -Wextra -Werror`, checks scripts and Python syntax
2. `build-and-test` - runs the C unit tests, builds the image, runs `test.sh` against it, uploads `unit-results.txt` and `test-results.txt` as the `build-output` artifact
3. `kubernetes-test` - starts a kind cluster, the good Job must succeed and the bad Job must fail
4. `publish` - on `main` only, pushes the image to the GitHub **Packages** section (`ghcr.io`)

## Level 4 - Website

```
docker build -t crack:1.0 .
python3 server.py                     # open http://localhost:8000
sh test-web.sh                        # in a second terminal
```

No Docker? Compile locally and point the server at the binary:

```
gcc -O2 -o crack crack.c -lm
CRACK_CMD=./crack python3 server.py
```

The error text for bad input (for example `abc`) comes from `crack.c`.

## Testing

There are three layers of tests, **122 checks** in total, and the CI pipelines run all of them on every push.

| Layer | File | Checks | What it covers |
| --- | --- | --- | --- |
| Unit tests | `test_crack.c` | 54 | Parsing and validation, `N ^ L` including the 64-bit boundary (`2^63` exact, `2^64` scientific), time formatting for every unit, rating thresholds on both sides of each limit |
| Command-line tests | `test.sh` | 46 | The real Docker image: results, time formatting, every rating level, the probability line, valid and invalid input, error messages and exit codes |
| Website tests | `test-web.sh` | 22 | The page, good calculations, bad input, HTTP status codes (200 / 400 / 404), and that shell characters in the input are not executed |

Run them:

```
gcc -Wall -Wextra -Werror -o test_crack test_crack.c -lm && ./test_crack    # unit tests
bash test.sh                                                                 # needs the Docker image
python3 server.py &  sh test-web.sh                                          # website tests
```

Each run prints `PASS` / `FAIL` lines and a summary. In GitHub Actions the results are saved as the `build-output` artifact (`unit-results.txt` and `test-results.txt`).

The boundary tests exist because exponentials are where this kind of program breaks: a 64-bit integer overflows silently at `2^64`, so the program switches to scientific notation exactly there, and the tests check both sides of that edge.

## Design decisions

- **One source of truth:** `server.py` calculates nothing. It runs the C program and returns its output, so the website, Docker and Kubernetes always agree.
- **Exact numbers when possible:** results that fit in 64 bits are computed with integer multiplication (no rounding). Larger ones use `powl` and scientific notation.
- **Small, safe image:** a static binary on `scratch`, running as a non-root user (`65534`).
- **No shell injection:** the server passes user input to the program as a list of arguments, not as a shell string. A test sends `;ls` and checks that it is rejected.
- **Validation in one place:** all input checking lives in `crack.c`, so every interface shows the same error messages.

## Common problems

- **"Cannot connect to the Docker daemon":** Docker Desktop is not running.
- **Website shows "could not start the calculator":** the image is missing. Run `docker build -t crack:1.0 .` or start the server with `CRACK_CMD=./crack` after compiling locally.
- **`ErrImagePull` / `ImagePullBackOff` in Kubernetes:** load the image into the cluster (`minikube image load crack:1.0` or `kind load docker-image crack:1.0`).
- **`kubectl` talks to the wrong cluster:** check `kubectl config current-context`.
