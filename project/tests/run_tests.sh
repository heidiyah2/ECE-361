#!/bin/sh
# Runs each test program named on the command line and shows its output.
# Every line starting with PASS or FAIL counts as one test. A program that
# exits non-zero without printing a FAIL (a crash, or a sanitizer error)
# counts as one failure.
# Then replays every scenarios/NAME.txt and compares the trace (stdout only)
# with scenarios/NAME.expected; it passes only if they match and the exit
# status is 0. Errors on stderr still show on the terminal.
# Ends with the one summary line the handout asks for, and exits non-zero if
# anything failed so make reports the failure too.
passed=0
failed=0
for t in "$@"; do
    out=$(./"$t" 2>&1)
    status=$?
    printf '%s\n' "$out"
    p=$(printf '%s\n' "$out" | grep -c '^PASS')
    f=$(printf '%s\n' "$out" | grep -c '^FAIL')
    if [ "$status" -ne 0 ] && [ "$f" -eq 0 ]; then
        echo "FAIL: $t exited with status $status"
        f=1
    fi
    passed=$((passed + p))
    failed=$((failed + f))
done

for input in scenarios/*.txt; do
    [ -e "$input" ] || continue     # no scenario files yet
    name=$(basename "$input" .txt)
    expected="scenarios/$name.expected"
    if [ ! -e "$expected" ]; then
        echo "FAIL: scenario $name has no $expected"
        failed=$((failed + 1))
        continue
    fi
    out=$(./dishwasher "$input")
    status=$?
    if [ "$status" -eq 0 ] && printf '%s\n' "$out" | diff -q - "$expected" > /dev/null; then
        echo "PASS: scenario $name"
        passed=$((passed + 1))
    else
        echo "FAIL: scenario $name (exit status $status)"
        printf '%s\n' "$out" | diff - "$expected" | head -6
        failed=$((failed + 1))
    fi
done

echo "make test: $passed passed, $failed failed"
[ "$failed" -eq 0 ]
