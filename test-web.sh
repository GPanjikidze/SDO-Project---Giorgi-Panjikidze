#!/bin/sh
# Website tests. Start the server first:  python3 server.py
# Then run:                               sh test-web.sh
BASE=${BASE:-http://localhost:8000}
pass=0
fail=0

# check "<name>" "<path>" "<text the response must contain>"
check() {
  name=$1
  path=$2
  expected=$3
  body=$(curl -s "$BASE$path")
  if printf '%s' "$body" | grep -qF -- "$expected"; then
    echo "PASS: $name"
    pass=$((pass + 1))
  else
    echo "FAIL: $name (expected '$expected', got '$body')"
    fail=$((fail + 1))
  fi
}

check "home page loads" "/" "Password Cracking Time Calculator"
check "36 ^ 8 result" "/calculate?charset=36&length=8&rate=10000000000" "36 ^ 8 = 2821109907456"
check "worst case time" "/calculate?charset=36&length=8&rate=10000000000" "Worst case: 4.7 minutes"
check "rating shown" "/calculate?charset=10&length=4&rate=100" "Rating: VERY WEAK"
check "bad charset message" "/calculate?charset=abc&length=8&rate=100" "Error: charset size must be a whole number"
check "bad length message" "/calculate?charset=36&length=0&rate=100" "Error: length must be a whole number"
check "missing parameters" "/calculate" "Error:"
check "unknown page" "/nope" "Not found"

echo ""
echo "Passed: $pass  Failed: $fail"
[ "$fail" -eq 0 ]
