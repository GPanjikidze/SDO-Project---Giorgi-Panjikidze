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

# check_status "<name>" "<path>" "<expected HTTP status code>"
check_status() {
  name=$1
  path=$2
  expected=$3
  code=$(curl -s -o /dev/null -w "%{http_code}" "$BASE$path")
  if [ "$code" = "$expected" ]; then
    echo "PASS: $name (HTTP $code)"
    pass=$((pass + 1))
  else
    echo "FAIL: $name (expected HTTP $expected, got $code)"
    fail=$((fail + 1))
  fi
}

echo "== Page =="
check "home page loads" "/" "Password Cracking Time Calculator"
check "home page has the form" "/" 'id="charset"'
check_status "home page status" "/" 200

echo "== Good calculations =="
check "36 ^ 8 result" "/calculate?charset=36&length=8&rate=10000000000" "36 ^ 8 = 2821109907456"
check "worst case time" "/calculate?charset=36&length=8&rate=10000000000" "Worst case: 4.7 minutes"
check "average time" "/calculate?charset=36&length=8&rate=10000000000" "Average: 2.4 minutes"
check "probability shown" "/calculate?charset=10&length=4&rate=100" "Chance in 1 hour: 100%"
check "rating very weak" "/calculate?charset=10&length=4&rate=100" "Rating: VERY WEAK"
check "rating very strong" "/calculate?charset=62&length=8&rate=1000" "Rating: VERY STRONG"
check "huge number uses scientific notation" "/calculate?charset=94&length=12&rate=1000000" "94 ^ 12 = 4.759e+23"
check "rate in scientific notation" "/calculate?charset=36&length=8&rate=2e9" "Worst case: 23.5 minutes"
check_status "good calculation status" "/calculate?charset=36&length=8&rate=100" 200

echo "== Bad input =="
check "bad charset message" "/calculate?charset=abc&length=8&rate=100" "Error: charset size must be a whole number"
check "bad length message" "/calculate?charset=36&length=0&rate=100" "Error: length must be a whole number"
check "length too long" "/calculate?charset=36&length=65&rate=100" "Error: length must be a whole number between 1 and 64"
check "bad rate message" "/calculate?charset=36&length=8&rate=-5" "Error: guesses per second must be a number greater than 0"
check "missing parameters" "/calculate" "Error:"
check "shell characters are not executed" "/calculate?charset=36;ls&length=8&rate=100" "Error: charset size must be a whole number"
check_status "bad input status" "/calculate?charset=abc&length=8&rate=100" 400
check_status "missing parameters status" "/calculate" 400

echo "== Other =="
check "unknown page" "/nope" "Not found"
check_status "unknown page status" "/nope" 404

echo ""
echo "Passed: $pass  Failed: $fail"
[ "$fail" -eq 0 ]
