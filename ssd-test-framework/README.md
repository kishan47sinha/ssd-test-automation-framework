# Storage Device Test Automation Framework

A C++ test-automation framework that simulates test-case execution against
a mock storage device, similar in structure to how firmware/SSD validation
teams run module-based test specifications and report pass/fail results.

## Why I built this

I'm an ECE student with a strong C++/Java/DSA foundation, exploring
software/firmware test engineering roles. This project was a self-directed
way to practice:

- Writing test cases against a defined **test specification** (`test_cases.csv`)
- Programming test logic in **C++**
- Root-causing a failure (a deliberately planted firmware bug) instead of
  just reporting red/green
- **Automating** test execution with a Python wrapper script, structured the
  way a CI tool like **Jenkins** would call a build + test stage

## Project structure
```
ssd-test-framework/
├── src/
│   ├── device_simulator.h    # Mock storage device (write/read/trim)
│   └── test_runner.cpp       # Loads test cases, executes, reports results
├── tests/
│   └── test_cases.csv        # Test specification: module, operation, expected result
├── reports/
│   ├── results.csv           # Per-test-case pass/fail output
│   └── summary.txt           # Pass/fail summary by module
├── run_tests.py               # Automation wrapper (build + run + report)
└── README.md
```

## How it works

1. `test_cases.csv` defines test cases across modules (`WRITE_READ`,
   `BOUNDARY`, `OVERWRITE`, `TRIM`, `INVALID_ADDRESS`), each with an
   operation, input data, and expected result — similar to how test
   specifications are written per module in firmware validation.
2. `test_runner.cpp` executes each test case against `StorageDevice`
   (a simplified stand-in for SSD firmware exposing write/read/trim),
   compares actual vs expected output, and writes a report.
3. `run_tests.py` automates the compile → run → report pipeline, so it
   could be dropped into a CI pipeline (e.g. a Jenkins stage) as-is.

## A real bug, on purpose

`device_simulator.h` contains one deliberately planted defect: writing to
the last valid block silently no-ops instead of writing. Test case `TC004`
catches this and fails, which was intentional — the goal was to practice
**identifying and explaining a firmware-level failure**, not just running
tests that all pass.

## Running it

```bash
python3 run_tests.py
```

or manually:

```bash
g++ -std=c++17 -o test_runner src/test_runner.cpp
./test_runner
```

## Sample output

```
[PASS] TC001 (WRITE_READ) - match
[FAIL] TC004 (BOUNDARY) - mismatch: data not read back correctly
...
Total: 8  Passed: 7  Failed: 1
```

## What I'd extend next

- Add more edge-case modules (power-loss simulation, concurrent
  read/write contention)
- Replace the CSV test spec with JSON for nested test parameters
- Add a simple HTML report generator instead of plain text
