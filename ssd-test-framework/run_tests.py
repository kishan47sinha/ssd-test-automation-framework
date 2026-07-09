#!/usr/bin/env python3
"""
run_tests.py

Automates building and executing the C++ test suite, then prints a
human-readable pass/fail summary. This script is written so it could be
dropped straight into a Jenkins 'stage' as a build + test step, mirroring
"automating test programs and using Jenkins for test execution" from the JD.

Usage:
    python3 run_tests.py
"""

import subprocess
import sys
import csv
import os

ROOT = os.path.dirname(os.path.abspath(__file__))


def run_step(name, cmd):
    print(f"\n>>> {name}")
    result = subprocess.run(cmd, cwd=ROOT, shell=True)
    if result.returncode != 0:
        print(f"!!! Step failed: {name}")
        sys.exit(1)


def print_report():
    report_path = os.path.join(ROOT, "reports", "results.csv")
    if not os.path.exists(report_path):
        print("No report found.")
        return

    print("\n=== Test Report ===")
    fail_count = 0
    with open(report_path, newline="") as f:
        reader = csv.DictReader(f)
        for row in reader:
            status = row["status"]
            marker = "PASS" if status == "PASS" else "FAIL <<<"
            print(f"{row['test_id']:6} | {row['module']:16} | {marker}")
            if status != "PASS":
                fail_count += 1

    print("\nBuild result:", "SUCCESS" if fail_count == 0 else f"UNSTABLE ({fail_count} failing)")


if __name__ == "__main__":
    run_step("Compile test runner", "g++ -std=c++17 -o test_runner src/test_runner.cpp")
    run_step("Execute test suite", "./test_runner")
    print_report()
