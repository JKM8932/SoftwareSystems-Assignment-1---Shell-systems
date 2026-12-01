## Changelog

(Section 1, compared to the original start code)

### Running programs
- Implemented `child()`: loads the requested program with `execvp()`, and prints
  an error and exits if the program cannot be found.
- Implemented `launch_program()`: `fork()`s a child that calls `child()`, while the
  parent waits for it with `waitpid()`.
- Empty command lines are ignored instead of being launched.

### `exit` command
- `exit` is handled by the shell itself (before forking), so the shell closes
  rather than just a child process.

### Debug output
- The parent and child print their process IDs (`Parent (pid:...)`,
  `Child (pid:...)`) when a program is launched.
