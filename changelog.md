## Changelog

(Section 7, compared to Section 6)

### Nested subshells
- `is_subshell()` now tracks bracket depth, so it accepts subshells inside
  subshells and checks that the outermost `(` has a matching `)`.
- `extract_subshell()` now keeps inner brackets as part of the subshell's
  commands, and only treats text after the matching outer `)` as the tail (such as
  a redirection).
- `child_subshell_handler()` launches a nested subshell when the inside of a
  subshell is itself a subshell, so nesting works to any depth.

### Branch note
- This section was branched from Section 6 before Section 6's final commit, so it
  does not include Section 6's `test.sh`, `.gitignore` or the `s3.h` declaration
  update. Instead, `s3main.c` here calls `launch_program_pipe()` and
  `launch_program_batch()` with their full argument lists, matching this
  section's `s3.h`.
