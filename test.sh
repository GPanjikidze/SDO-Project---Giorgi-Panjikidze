#!/usr/bin/env bash
# Black-box tests for the crack program (run inside the Docker image by default).
#   bash test.sh                         -> uses: docker run --rm crack:1.0
#   CRACK_CMD=./crack bash test.sh       -> uses a locally compiled binary
# (The C functions themselves are tested separately in test_crack.c.)
CRACK_CMD=${CRACK_CMD:-"docker run --rm crack:1.0"}
RESULTS=test-results.txt
: > "$RESULTS"
pass=0
fail=0

# check "<args>" "<text the output must contain>"
check() {
  local args=$1 expected=$2 output
  # shellcheck disable=SC2086
  output=$($CRACK_CMD $args 2>&1)
  if printf '%s' "$output" | grep -qF -- "$expected"; then
    echo "PASS: crack $args -> $expected" | tee -a "$RESULTS"
    pass=$((pass + 1))
  else
    echo "FAIL: crack $args -> expected '$expected', got '$output'" | tee -a "$RESULTS"
    fail=$((fail + 1))
  fi
}

# check_fails "<args>": the program must exit with an error
check_fails() {
  local args=$1
  # shellcheck disable=SC2086
  if $CRACK_CMD $args > /dev/null 2>&1; then
    echo "FAIL: crack $args should have failed" | tee -a "$RESULTS"
    fail=$((fail + 1))
  else
    echo "PASS: crack $args fails as expected" | tee -a "$RESULTS"
    pass=$((pass + 1))
  fi
}

# check_succeeds "<args>": the program must exit with code 0
check_succeeds() {
  local args=$1
  # shellcheck disable=SC2086
  if $CRACK_CMD $args > /dev/null 2>&1; then
    echo "PASS: crack $args succeeds" | tee -a "$RESULTS"
    pass=$((pass + 1))
  else
    echo "FAIL: crack $args should have succeeded" | tee -a "$RESULTS"
    fail=$((fail + 1))
  fi
}

echo "== Exponential part: charset ^ length ==" | tee -a "$RESULTS"
check "36 8 10000000000" "36 ^ 8 = 2821109907456"
check "10 4 100" "10 ^ 4 = 10000"
check "2 10 1" "2 ^ 10 = 1024"
check "94 12 1000000" "94 ^ 12 = 4.759e+23"
check "94 16 1e12" "94 ^ 16 = 3.716e+31"

echo "== Edge of 64-bit integers ==" | tee -a "$RESULTS"
check "2 63 1" "2 ^ 63 = 9223372036854775808"
check "2 64 1" "2 ^ 64 = 1.845e+19"
check "256 8 1" "256 ^ 8 = 1.845e+19"

echo "== Time formatting ==" | tee -a "$RESULTS"
check "36 8 10000000000" "Worst case: 4.7 minutes"
check "10 4 100" "Average: 50.0 seconds"
check "36 8 2e9" "Worst case: 23.5 minutes"
check "26 6 100" "Worst case: 35.8 days"
check "62 8 10000000000" "Worst case: 6.1 hours"
check "36 8 1.5" "Worst case: 596.4 centuries"

echo "== Rating: one case for every level ==" | tee -a "$RESULTS"
check "10 4 100" "Rating: VERY WEAK"
check "36 8 10000000000" "Rating: WEAK"
check "26 6 100" "Rating: MODERATE"
check "10 10 1" "Rating: STRONG"
check "62 8 1000" "Rating: VERY STRONG"

echo "== Probability part ==" | tee -a "$RESULTS"
check "10 4 100" "Chance in 1 hour: 100%"
check "26 6 100" "Chance in 1 hour: 0.117%"
check "10 9 1000" "Chance in 1 hour: 0.36%"
check "62 8 1000" "Chance in 1 hour: 1.65e-06%"

echo "== Valid input is accepted ==" | tee -a "$RESULTS"
check_succeeds "2 1 1"
check_succeeds "256 64 1"
check_succeeds "36 8 2e9"
check_succeeds "36 8 0.5"

echo "== Error messages ==" | tee -a "$RESULTS"
check "abc 8 100" "Error: charset size must be a whole number"
check "36 0 100" "Error: length must be a whole number"
check "36 8 0" "Error: guesses per second must be a number greater than 0"
check "36" "Usage:"
check "" "Usage:"
check "36 8 100 extra" "Usage:"

echo "== Invalid input must exit with an error ==" | tee -a "$RESULTS"
check_fails "abc 8 100"
check_fails "1 8 100"
check_fails "257 8 100"
check_fails "36 0 100"
check_fails "36 65 100"
check_fails "36 8 0"
check_fails "36 8 -5"
check_fails "36 8 abc"
check_fails "36 8 inf"
check_fails "36 8 nan"
check_fails "3.5 8 100"
check_fails "36"
check_fails "36 8 100 extra"

echo ""
echo "Passed: $pass  Failed: $fail" | tee -a "$RESULTS"
[ "$fail" -eq 0 ]
