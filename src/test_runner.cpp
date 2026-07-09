#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <map>
#include "device_simulator.h"

struct TestCase {
    std::string id;
    std::string module;
    std::string operation;
    int address;
    std::vector<int> inputData;
    std::string expectedRaw; // "EXCEPTION" or comma-separated ints
};

// Splits a CSV line respecting simple quoted fields like "1,2,3,4"
std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string field;
    bool inQuotes = false;
    for (char c : line) {
        if (c == '"') {
            inQuotes = !inQuotes;
        } else if (c == ',' && !inQuotes) {
            fields.push_back(field);
            field.clear();
        } else {
            field += c;
        }
    }
    fields.push_back(field);
    return fields;
}

std::vector<int> parseIntList(const std::string& s) {
    std::vector<int> result;
    std::stringstream ss(s);
    std::string item;
    while (std::getline(ss, item, ',')) {
        if (!item.empty()) result.push_back(std::stoi(item));
    }
    return result;
}

std::vector<TestCase> loadTestCases(const std::string& path) {
    std::vector<TestCase> cases;
    std::ifstream file(path);
    std::string line;
    std::getline(file, line); // skip header

    while (std::getline(file, line)) {
        if (line.empty()) continue;
        auto fields = splitCsvLine(line);
        TestCase tc;
        tc.id = fields[0];
        tc.module = fields[1];
        tc.operation = fields[2];
        tc.address = std::stoi(fields[3]);
        tc.inputData = fields[4].empty() ? std::vector<int>{} : parseIntList(fields[4]);
        tc.expectedRaw = fields[5];
        cases.push_back(tc);
    }
    return cases;
}

struct TestResult {
    std::string id;
    std::string module;
    bool passed;
    std::string details;
};

TestResult runTestCase(StorageDevice& device, const TestCase& tc) {
    TestResult result{tc.id, tc.module, false, ""};

    try {
        if (tc.operation == "WRITE_THEN_READ") {
            device.writeBlock(tc.address, tc.inputData);
            auto actual = device.readBlock(tc.address);
            auto expected = parseIntList(tc.expectedRaw);
            result.passed = (actual == expected);
            result.details = result.passed ? "match" : "mismatch: data not read back correctly";

        } else if (tc.operation == "OVERWRITE_THEN_READ") {
            std::vector<int> dummy(device.blockSize(), 0);
            device.writeBlock(tc.address, dummy);
            device.writeBlock(tc.address, tc.inputData);
            auto actual = device.readBlock(tc.address);
            auto expected = parseIntList(tc.expectedRaw);
            result.passed = (actual == expected);
            result.details = result.passed ? "match" : "mismatch: overwrite not applied";

        } else if (tc.operation == "WRITE_TRIM_READ") {
            device.writeBlock(tc.address, tc.inputData);
            device.trimBlock(tc.address);
            auto actual = device.readBlock(tc.address);
            auto expected = parseIntList(tc.expectedRaw);
            result.passed = (actual == expected);
            result.details = result.passed ? "match" : "mismatch: trim did not clear block";

        } else if (tc.operation == "INVALID_WRITE") {
            try {
                device.writeBlock(tc.address, tc.inputData.empty() ? std::vector<int>(device.blockSize(), 0) : tc.inputData);
                result.passed = false;
                result.details = "expected exception, none thrown";
            } catch (const std::exception&) {
                result.passed = (tc.expectedRaw == "EXCEPTION");
                result.details = "exception correctly thrown";
            }

        } else if (tc.operation == "INVALID_READ") {
            try {
                device.readBlock(tc.address);
                result.passed = false;
                result.details = "expected exception, none thrown";
            } catch (const std::exception&) {
                result.passed = (tc.expectedRaw == "EXCEPTION");
                result.details = "exception correctly thrown";
            }

        } else {
            result.details = "unknown operation: " + tc.operation;
        }

    } catch (const std::exception& e) {
        result.passed = false;
        result.details = std::string("unexpected exception: ") + e.what();
    }

    return result;
}

int main() {
    StorageDevice device(256, 4);
    auto testCases = loadTestCases("tests/test_cases.csv");

    std::vector<TestResult> results;
    for (const auto& tc : testCases) {
        results.push_back(runTestCase(device, tc));
    }

    // Write detailed CSV report
    std::ofstream report("reports/results.csv");
    report << "test_id,module,status,details\n";

    int passCount = 0;
    std::map<std::string, std::pair<int,int>> moduleStats; // module -> (pass, total)

    for (const auto& r : results) {
        report << r.id << "," << r.module << "," << (r.passed ? "PASS" : "FAIL") << "," << r.details << "\n";
        std::cout << "[" << (r.passed ? "PASS" : "FAIL") << "] " << r.id
                  << " (" << r.module << ") - " << r.details << "\n";
        if (r.passed) passCount++;
        moduleStats[r.module].second++;
        if (r.passed) moduleStats[r.module].first++;
    }
    report.close();

    // Write summary report
    std::ofstream summary("reports/summary.txt");
    summary << "=== Test Execution Summary ===\n";
    summary << "Total: " << results.size() << "  Passed: " << passCount
            << "  Failed: " << (results.size() - passCount) << "\n\n";
    summary << "By Module:\n";
    for (const auto& [module, stats] : moduleStats) {
        summary << "  " << module << ": " << stats.first << "/" << stats.second << " passed\n";
    }
    summary.close();

    std::cout << "\nTotal: " << results.size() << "  Passed: " << passCount
              << "  Failed: " << (results.size() - passCount) << "\n";
    std::cout << "Reports written to reports/results.csv and reports/summary.txt\n";

    return 0;
}
