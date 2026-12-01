# Software Systems – Assignment 1: s3 Shell

A small Unix-style shell written in C. It shows a prompt, reads a command line,
works out what kind of command it is, and runs it using `fork()`, `execvp()` and
`wait()`.

(As of Section 1)

**For specific detail on what has changed from the last section, please check `changelog.md`**

## Features

- Runs external programs with their arguments (e.g. `ls -l`, `echo hello`)
- `exit` closes the shell

## Files

| File | Description |
|------|-------------|
| `s3main.c` | Main loop: reads each command line and decides which launcher handles it |
| `s3.c` | The shell's implementation: prompt, parsing, checkers and launch functions |
| `s3.h` | Constants, includes and function declarations shared by the `.c` files |
| `changelog.md` | What changed in this section compared to the previous one |

## Building and running

```bash
gcc *.c -o s3     # compile
./s3              # start the shell
```

The prompt looks like `[s3]$`. Type a command and press Enter; type `exit` to quit.

## Examples

```bash
ls -l
echo hello world
exit
```

## Notes

- The shell prints debug lines such as `Parent (pid:...)` and `Child (pid:...)` to standard output when it runs a program.
