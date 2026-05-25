# log-insight

`log-insight` is a small C++ command line tool for analyzing server logs. The
first version focuses on common access-log style lines and reports status code
counts, error volume, and top IP/path statistics.

## Build

```powershell
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

The project uses CLI11 for command line parsing. During local development, CMake
will use a sibling `../CLI11` checkout if it exists; otherwise it will fetch
CLI11 from GitHub.

The test suite currently includes smoke tests for the command line executable
and focused unit tests for the log analyzer core.

## Usage

```powershell
.\build\log-insight.exe analyze .\samples\access.log --top 3
.\build\log-insight.exe analyze .\samples\access.log --json
```

Example text output:

```text
Total lines: 8
Parsed access lines: 7
Error lines: 4
```

## Roadmap

- Add parser tests for additional access log variants.
- Support more log formats.
- Add streaming performance benchmarks.
- Add multithreaded analysis for large files.
- Export machine-readable reports.
