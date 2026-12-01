## Changelog

(Section 5, compared to Section 4)

### Batched commands (`;`)
- Added `command_with_batch()`, which checks a command line for `;`.
- Added `parse_batch()`, which splits the line into separate commands.
- Added `launch_program_batch()`: runs each command in turn, choosing the right
  handler for each one (`cd`, pipe, redirection, or a basic command). A `cd` in a
  batch affects the commands after it.

### Main loop
- `s3main.c` checks for batches first, then `cd`, pipes, redirection and basic
  commands. Each branch is now labelled with a short comment.

### Other
- Added `results/rev_sort_phr.txt`, sample output from testing.
