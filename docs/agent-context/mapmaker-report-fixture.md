# Portable MapMaker report fixtures

See the [shared mutation and route contracts](controls-options.md#portable-mutation-and-route-fixtures-2026-12-01)
and [package/MapMaker release fixtures](build-test-details.md#mapmaker-release-fixtures).

`tests/mapmaker/test_mapmaker_report.py` compiles the real report and validator
against `tests/mapmaker/mapmaker_report.c`, including overlap environment changes.
The Linux fixture defines `_DEFAULT_SOURCE` before libc headers so glibc declares
`putenv` with the compiler's explicit POSIX.2008 feature set. Without it, 36 Linux
cases stop at compilation before exercising their original report assertions.
Windows and Darwin declarations remain unchanged. This is a fixture portability
repair, with no production report, guest memory, environment policy or cap change.

Run the complete `tests/mapmaker/test_mapmaker_report.py` file on all three hosts;
retain fixed-report success, mutation rejection and guest-memory preservation
checks. A mutation's compile failure is not evidence that its runtime assertion
detected the mutation.
