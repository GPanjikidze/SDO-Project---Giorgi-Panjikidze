#!/usr/bin/env bash
# Tests for the crack program (run inside the Docker image by default).
#   bash test.sh                         -> uses: docker run --rm crack:1.0
#   CRACK_CMD=./crack bash test.sh       -> uses a locally compiled binary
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

# Exponential part: charset ^ length
check "36 8 10000000000" "36 ^ 8 = 2821109907456"
check "10 4 100" "10 ^ 4 = 10000"
check "2 10 1" "2 ^ 10 = 1024"
check "94 12 1000000" "94 ^ 12 = 4.759e+23"

# Time and rating
check "36 8 10000000000" "Worst case: 4.7 minutes"
check "36 8 10000000000" "Rating: WEAK"
check "10 4 100" "Average: 50.0 seconds"
check "10 4 100" "Rating: VERY WEAK"
check "62 8 1000" "Rating: VERY STRONG"

# Probability part
check "10 4 100" "Chance in 1 hour: 100%"
check "62 8 1000" "Chance in 1 hour: 1.65e-06%"

# Error handling
check "abc 8 100" "Error: charset size must be a whole number"
check "36 0 100" "Error: length must be a whole number"
check "36 8 0" "Error: guesses per second must be a number greater than 0"
check "36" "Usage:"
check_fails "abc 8 100"
check_fails "36 65 100"

echo ""
echo "Passed: $pass  Failed: $fail" | tee -a "$RESULTS"
[ "$fail" -eq 0 ]
