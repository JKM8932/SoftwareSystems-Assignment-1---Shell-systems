#!/bin/bash
# Usage: ./test.sh
# Builds s3, then runs each test case through s3 and through /bin/sh
# in identical scratch directories, and compares their outputs.

cd "$(dirname "$0")"
ROOT="$(pwd)"

gcc *.c -o s3 || { echo "BUILD FAILED"; exit 1; }

WORK="$(cd "$(mktemp -d)" && pwd -P)"
trap 'rm -rf "$WORK"' EXIT

PASS=0
FAIL=0

# Creates the same starting files for every test
setup() {
    rm -rf "$1"
    mkdir -p "$1/sub/deeper" "$1/home"
    printf "banana\napple\ncherry\napple\n" > "$1/fruits.txt"
    printf "one\ntwo\nthree\n" > "$1/nums.txt"
}

# run_test "name" "command line 1" "command line 2" ...
run_test() {
    local name="$1"; shift
    local input=""
    for line in "$@"; do input+="$line"$'\n'; done

    setup "$WORK/s3"
    setup "$WORK/sh"

    (cd "$WORK/s3" && HOME="$WORK/s3/home" printf "%s" "$input" | HOME="$WORK/s3/home" "$ROOT/s3" 2>/dev/null) \
        | sed -E 's#[^ ]* \[s3\]\$##g' | sed "s#$WORK/s3#<DIR>#g" > "$WORK/out_s3"
    (cd "$WORK/sh" && printf "%s" "$input" | HOME="$WORK/sh/home" /bin/sh 2>/dev/null) \
        | sed "s#$WORK/sh#<DIR>#g" > "$WORK/out_sh"

    # Also compare any files the commands created
    (cd "$WORK/s3" && find . -type f | sort | xargs cat) > "$WORK/files_s3" 2>/dev/null
    (cd "$WORK/sh" && find . -type f | sort | xargs cat) > "$WORK/files_sh" 2>/dev/null

    if cmp -s "$WORK/out_s3" "$WORK/out_sh" && cmp -s "$WORK/files_s3" "$WORK/files_sh"; then
        echo "PASS  $name"
        PASS=$((PASS + 1))
    else
        echo "FAIL  $name"
        echo "      input:"; printf "%s" "$input" | sed 's/^/        /'
        echo "      --- expected (sh) / +++ got (s3):"
        diff "$WORK/out_sh" "$WORK/out_s3" | sed 's/^/        /'
        cmp -s "$WORK/files_s3" "$WORK/files_sh" || echo "        (files created on disk differ)"
        FAIL=$((FAIL + 1))
    fi
}

echo "== Basic commands"
run_test "echo"                   "echo hello world"
run_test "command with args"      "ls sub"
run_test "multiple commands"      "echo first" "echo second"

echo "== Redirection"
run_test "output >"               "echo hi > out.txt" "cat out.txt"
run_test "overwrite >"            "echo one > out.txt" "echo two > out.txt" "cat out.txt"
run_test "append >>"              "echo one > out.txt" "echo two >> out.txt" "cat out.txt"
run_test "input <"                "sort < fruits.txt"
run_test "input < and output >"   "sort < fruits.txt > sorted.txt" "cat sorted.txt"

echo "== cd"
run_test "cd into dir"            "cd sub" "pwd"
run_test "cd nested and back"     "cd sub/deeper" "cd ../.." "pwd"
run_test "cd with no args (HOME)" "cd" "pwd"
run_test "cd then relative file"  "cd sub" "echo inside > f.txt" "cd .." "cat sub/f.txt"

echo "== Pipes"
run_test "two-stage pipe"         "cat fruits.txt | sort"
run_test "three-stage pipe"       "cat fruits.txt | sort | uniq"
run_test "four-stage pipe"        "cat fruits.txt | sort | uniq | wc -l"
run_test "pipe into redirection"  "cat fruits.txt | sort > piped.txt" "cat piped.txt"

echo "== Batch (;)"
run_test "two commands"           "echo a ; echo b"
run_test "batch with cd"          "cd sub ; pwd"
run_test "batch with pipe"        "echo x ; cat nums.txt | sort"
run_test "batch with redirection" "echo y > b.txt ; cat b.txt"

echo "== Subshells"
run_test "basic subshell"         "(echo inside)"
run_test "subshell cd is isolated" "(cd sub ; pwd)" "pwd"
run_test "subshell redirect"      "(echo a ; echo b) > sub.txt" "cat sub.txt"

echo "== Globbing"
MK="touch a.c b.c ab.c x.h y.h"
run_test "* matches any name"           "$MK" "ls *.c"
run_test "? matches one character"      "$MK" "ls ?.c"
run_test "* and ? in one pattern"       "$MK" "ls ?*.c"
run_test "several patterns"             "$MK" "ls *.c *.h"
run_test "* on its own"                 "$MK" "echo *"
run_test "pattern with a folder"        "echo sub/*"
run_test "no match passes through"      "echo *.xyz"
run_test "plain words untouched"        "$MK" "echo hello *.h world"
run_test "cd with a pattern"            "cd su*" "pwd"
run_test "glob with output redirect"    "cat *.txt > all.out" "cat all.out"
run_test "glob with append"             "$MK" "ls *.h > list.out" "ls *.c >> list.out" "cat list.out"
run_test "glob in first pipe stage"     "cat *.txt | sort"
run_test "glob in later pipe stage"     "echo x | cat - n*.txt"
run_test "glob in batch"                "$MK" "ls *.c ; ls *.h"
run_test "glob after cd in batch"       "cd sub ; echo *"
run_test "glob in subshell"             "(cd sub ; echo *)" "echo *"
run_test "glob in subshell + redirect"  "(echo *.txt) > g.out" "cat g.out"

echo
echo "Passed: $PASS   Failed: $FAIL"
[ "$FAIL" -eq 0 ]
