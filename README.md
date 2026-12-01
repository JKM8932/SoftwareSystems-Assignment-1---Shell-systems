# Software Systems – Assignment 1: s3 Shell

A small Unix-style shell written in C. It shows a prompt, reads a command line,
works out what kind of command it is, and runs it using `fork()`, `execvp()` and
`wait()`.

(As of Section 6)

**For specific detail on what has changed from the last section, please check `changelog.md`**

## Features

- Runs external programs with their arguments (e.g. `ls -l`, `echo hello`)
- `exit` closes the shell
- Input redirection: `command < file`
- Output redirection: `command > file` (overwrite) and `command >> file` (append)
- Input and output redirection together: `sort < in.txt > out.txt`
- `cd <dir>` changes directory; `cd` on its own goes to `$HOME`
- The prompt shows the current working directory
- Pipes of any length: `cat file | sort | uniq | wc -l`
- Redirection inside a pipeline: `sort < in.txt | uniq`, `cat f | sort > out.txt`
- Batched commands separated by `;`: `cd txt ; ls ; cat phrases.txt | sort`
- Subshells: `(cd txt ; ls)` runs in a child process, so its `cd` does not affect the main shell
- Redirecting a whole subshell's output: `(echo a ; echo b) > out.txt`
- `|` and `;` inside parentheses are left for the subshell to handle

## Files

| File | Description |
|------|-------------|
| `s3main.c` | Main loop: reads each command line and decides which launcher handles it |
| `s3.c` | The shell's implementation: prompt, parsing, checkers and launch functions |
| `s3.h` | Constants, includes and function declarations shared by the `.c` files |
| `s3` | Compiled shell binary (rebuild it with the command below) |
| `txt/` | Sample text files used to try out redirection, pipes and batches |
| `results/` | Sample output produced while testing |
| `test.sh` | Automated tests: runs each case through `s3` and `/bin/sh` and compares the results |
| `.gitignore` | Keeps the binary and test/scratch folders out of version control |
| `changelog.md` | What changed in this section compared to the previous one |

## Building and running

```bash
gcc *.c -o s3     # compile
./s3              # start the shell
```

The prompt looks like `/path/to/current/dir [s3]$`. Type a command and press Enter; type `exit` to quit.

OR, for automated testing:

```bash
# builds s3, runs every test case through s3 and /bin/sh, and reports PASS/FAIL for each
./test.sh
```

## Examples

```bash
ls -l
echo hello world
echo hello > out.txt
echo again >> out.txt
sort < txt/phrases.txt
sort < txt/phrases.txt > sorted.txt
cd txt
cd ..
cd
cat txt/phrases.txt | sort | uniq
cat txt/phrases.txt | sort > sorted.txt
cd txt ; ls ; cat phrases.txt | sort | uniq -c
(cd txt ; ls)
(echo a ; echo b) > out.txt
exit
```

## Notes

- The shell prints debug lines such as `Parent (pid:...)` to standard error, so they never end up inside pipes or redirected files.
- Redirection symbols must be separated by spaces (`echo hi > out.txt`, not `echo hi >out.txt`).
- Nested subshells (a subshell inside another subshell) are not supported in this section.
- Commands in a batch run one after another, left to right.
