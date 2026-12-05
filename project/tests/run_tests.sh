#!/bin/sh
# Runs each test program named on the command line and shows its output.
# Every line starting with PASS or FAIL counts as one test. A program that
# exits non-zero without printing a FAIL (a crash, or a sanitizer error)
# counts as one failure.
# Then, for every scenarios/NAME.txt:
#   NAME.expected         -> replay and compare the trace
#   NAME.report.expected  -> replay with --report and compare the report
# Each comparison is one test (stdout only); it passes only if the output
# matches and the exit status is 0. A NAME.txt with neither file is a FAIL.
# Errors on stderr still show on the terminal.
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

# compare LABEL EXPECTED ARGS...: run ./dishwasher ARGS, compare stdout with EXPECTED
compare() {
    label=$1
    expected=$2
    shift 2
    out=$(./dishwasher "$@")
    status=$?
    if [ "$status" -eq 0 ] && printf '%s\n' "$out" | diff -q - "$expected" > /dev/null; then
        echo "PASS: $label"
        passed=$((passed + 1))
    else
        echo "FAIL: $label (exit status $status)"
        printf '%s\n' "$out" | diff - "$expected" | head -6
        failed=$((failed + 1))
    fi
}

for input in scenarios/*.txt; do
    [ -e "$input" ] || continue     # no scenario files yet
    name=$(basename "$input" .txt)
    trace="scenarios/$name.expected"
    report="scenarios/$name.report.expected"
    if [ ! -e "$trace" ] && [ ! -e "$report" ]; then
        echo "FAIL: scenario $name has no $trace or $report"
        failed=$((failed + 1))
        continue
    fi
    [ -e "$trace" ] && compare "scenario $name" "$trace" "$input"
    [ -e "$report" ] && compare "scenario $name --report" "$report" "$input" --report
done

echo "make test: $passed passed, $failed failed"
[ "$failed" -eq 0 ]
