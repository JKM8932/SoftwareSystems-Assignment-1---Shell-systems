## Changelog

(Section 6, compared to Section 5)

### Subshells (`( ... )`)
- Added `is_subshell()`, which detects a command line that starts with `(` and has
  a matching `)`.
- Added `extract_subshell()`, which separates the commands inside the brackets from
  anything after them (such as a redirection).
- Added `launch_subshell()`: forks a child to run the subshell's commands, applying
  any redirection after the `)` to the whole subshell, and waits for it.
- Added `child_subshell_handler()`, which runs the commands inside the subshell
  (batch, pipe, `cd`, redirection or basic). Because it all happens in a child
  process, a `cd` inside a subshell does not change the main shell's directory.
- Batches can now contain subshells (`echo a ; (cd txt ; ls)`).
- Nested subshells are detected and rejected for now.

### Bracket-aware parsing
- `command_with_pipe()` and `command_with_batch()` ignore `|` and `;` that are
  inside brackets.
- `parse_pipes()` and `parse_batch()` no longer split on `|` or `;` inside brackets,
  so those are left for the subshell to handle.

### Redirection clean-up
- The redirection code was split into smaller helpers:
  `locate_redirection_locations()` (finds the file names),
  `child_redirection_handler()` (applies the redirection in the child) and
  `child_redir_args_cleanup()` (removes redirection tokens before `execvp()`).
- `launch_program_with_redirection()` is now much shorter and uses these helpers.
- `locate_redirection_locations()` also picks out file names written attached to
  the symbol (`>out.txt`, `>>log.txt`, `<in.txt`), but the child still only opens
  the file when the symbol is a separate word, so the attached form does not work
  yet.

### Fixes
- `is_cd()` now allows leading spaces and only matches `cd` as a whole word, so a
  command such as `cdx` is no longer treated as `cd`.
- `parse_command()` also accepts a tab as a separator.
- The stored working directory now uses the correct buffer size.
- Argument counters in `s3main.c` are initialised to 0.
- Updated the `launch_program_pipe()` and `launch_program_batch()` declarations in
  `s3.h`.

### Testing and repository
- Added `test.sh`: builds the shell, runs each test case through both `s3` and
  `/bin/sh` in identical temporary folders, and reports PASS/FAIL with a diff of
  any differences.
- Added `.gitignore` for the compiled binary and test/scratch folders.
