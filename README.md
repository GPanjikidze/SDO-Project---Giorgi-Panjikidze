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
| `Job.yaml`, `Job-bad.yaml`, `CronJob.yaml` | Kubernetes: good Job, failing Job, scheduled Job |
| `.github/workflows/ci.yml` | Pipeline: `lint`, `build-and-test`, `kubernetes-test`, `publish` |
| `.github/workflows/ci-website.yml` | Pipeline that tests the website |
| `server.py`, `index.html` | Website; the server runs the Docker image and returns its output |
| `test.sh`, `test-web.sh` | Tests for the program and for the website |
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
2. `build-and-test` - builds the image, runs `test.sh`, uploads `test-results.txt` as the `build-output` artifact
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
