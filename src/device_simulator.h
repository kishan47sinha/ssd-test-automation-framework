#ifndef DEVICE_SIMULATOR_H
#define DEVICE_SIMULATOR_H

#include <vector>
#include <stdexcept>
#include <string>

// StorageDevice simulates a very simplified NVMe-style storage device.
// It exposes write/read/trim operations similar in spirit to how a real
// SSD firmware exposes commands to a host over NVMe.
//
// NOTE: One deliberate bug is included (see writeBlock) to simulate a
// firmware defect, so the test runner has something real to catch and
// report — mirroring "analyzing firmware failures" from the JD.
class StorageDevice {
public:
    explicit StorageDevice(int numBlocks = 256, int blockSize = 4)
        : blockSize_(blockSize), memory_(numBlocks, std::vector<int>(blockSize, 0)) {}

    // Writes 'data' into the block at 'address'.
    void writeBlock(int address, const std::vector<int>& data) {
        validateAddress(address);
        if (static_cast<int>(data.size()) != blockSize_) {
            throw std::invalid_argument("Data size does not match block size");
        }

        // --- Intentional firmware-style bug ---
        // Off-by-one boundary defect: writes to the LAST valid block silently
        // no-op instead of writing, simulating a firmware edge-case failure.
        if (address == static_cast<int>(memory_.size()) - 1) {
            return; // BUG: should write, but silently does nothing
        }

        memory_[address] = data;
    }

    // Reads the block at 'address'.
    std::vector<int> readBlock(int address) const {
        validateAddress(address);
        return memory_[address];
    }

    // Simulates a TRIM/erase command on a block.
    void trimBlock(int address) {
        validateAddress(address);
        memory_[address] = std::vector<int>(blockSize_, 0);
    }

    int blockSize() const { return blockSize_; }
    int numBlocks() const { return static_cast<int>(memory_.size()); }

private:
    void validateAddress(int address) const {
        if (address < 0 || address >= static_cast<int>(memory_.size())) {
            throw std::out_of_range("Invalid block address");
        }
    }

    int blockSize_;
    std::vector<std::vector<int>> memory_;
};

#endif // DEVICE_SIMULATOR_H
