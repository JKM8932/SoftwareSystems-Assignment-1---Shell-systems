## Changelog

(Section 3, compared to Section 2)

### `cd` command
- Added `is_cd()`, which detects a `cd` command.
- Added `run_cd()`: changes directory with `chdir()`. With no argument it goes to
  `$HOME`; on failure it prints an error and the shell carries on.
- `cd` runs inside the shell process itself (not in a child), because a child's
  directory change would be lost as soon as it exits.

### Prompt shows the current directory
- Added `init_lwd()`, which stores the starting working directory using `getcwd()`.
- `construct_shell_prompt()` and `read_command_line()` now take the current
  directory, so the prompt reads `/current/path [s3]$`.
- After a successful `cd`, the stored directory is updated so the prompt follows.

### Main loop
- `s3main.c` keeps the current directory (`lwd`) and checks for `cd` before
  redirection and basic commands.
