## Changelog

(Section 2, compared to Section 1)

### Redirection (`<`, `>`, `>>`)
- Added `command_with_redirection()`, which checks a command line for `<` or `>`.
- Added `child_with_input_redirected()`: opens the input file read-only and
  replaces standard input with it using `dup2()`.
- Added `child_with_output_redirected()`: opens the output file and replaces
  standard output with it. `>` truncates the file (`O_TRUNC`), `>>` appends to it
  (`O_APPEND`); the file is created if it does not exist.
- Added `launch_program_with_redirection()`: finds the input/output file names,
  forks, applies the redirection in the child, removes the redirection tokens from
  the argument list, and runs the program. Input only, output only, and both at
  once are all supported.

### Main loop
- `s3main.c` now sends commands containing redirection to
  `launch_program_with_redirection()`, and everything else to `launch_program()`.

### Other
- `child()` skips launching when there are no arguments.
- Removed the start code's placeholder instruction comments.
- Added sample files in `txt/` for trying out redirection, and committed the
  compiled `s3` binary.
