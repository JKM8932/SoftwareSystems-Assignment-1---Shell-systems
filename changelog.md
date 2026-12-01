## Changelog

(Section 4, compared to Section 3)

### Pipes (`|`)
- Added `command_with_pipe()`, which checks a command line for `|`.
- Added `parse_pipes()`, which splits a command line into its pipeline stages.
- Added `launch_program_pipe()`: creates a `pipe()` between each pair of stages,
  connects each stage's output to the next stage's input, and waits for all of the
  stages once the whole pipeline has started. Pipelines can have any number of
  stages.
- Added the `MAX_PIPES` constant to `s3.h`.

### Launch functions work inside pipelines
- `launch_program()` and `launch_program_with_redirection()` now take optional
  pipe file descriptors (`FD_PREAD`, `FD_PWRITE`). When they are part of a
  pipeline they connect to the pipe and do not wait for the child, so all stages
  can run at the same time; when called normally they behave as before.
- Redirection can be used inside a pipeline (e.g. input redirection on the first
  stage, output redirection on the last).

### Fixes and tidying
- A redirection symbol with no file name after it now prints an error instead of
  failing.
- Debug messages are now written to standard error and labelled (e.g.
  `(Redirection) Child`, `(Read Pipe) Parent`), so they do not end up in pipes or
  redirected files.
- `s3.h` declarations regrouped into shell I/O, checkers, directory, child and
  launch sections.
- Added more lines to `txt/phrases.txt` for testing pipes with `sort`/`uniq`.
