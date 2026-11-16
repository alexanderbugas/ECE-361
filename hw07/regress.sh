#!/bin/sh
# regress.sh: the HW7 regression test. Runs ./balance on every file in
# inputs/ and compares what it prints, followed by a line with its exit
# status, with the file of the same name in expected/.
# Usage, in hw07/ after make:   sh regress.sh
# Exits with 1 if any file differs, so that make test fails.
passed=0
failed=0
for input in inputs/*.txt; do
    [ -e "$input" ] || continue     # no inputs yet: the pattern stays unmatched
    name=$(basename "$input")
    # $? is read right after balance, inside the braces, so it is balance's
    # exit status and not diff's
    if { ./balance < "$input"; echo "exit status $?"; } | diff - "expected/$name" > /dev/null; then
        echo "PASS  regression $name"
        passed=$((passed + 1))
    else
        echo "FAIL  regression $name"
        failed=$((failed + 1))
    fi
done
echo
echo "$passed passed, $failed failed"
[ "$failed" -eq 0 ]
