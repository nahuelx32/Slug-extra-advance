// Reading a zip.
#pragma once

#include <cstdint>
#include <string>

#include "core.h"

namespace setup {

struct ZipEntry {
    std::string name;
    std::uint32_t crc = 0;
    std::uint32_t packed = 0;
    std::uint32_t size = 0;
    std::uint32_t at = 0;
    std::uint16_t method = 0;
};

std::uint32_t crc_of(const Bytes& bytes);

class Zip {
public:
    // Failed if it is no zip.
    explicit Zip(const Path& file);
    const std::vector<ZipEntry>& entries() const { return entries_; }
    // One file's bytes, checked by its sum.
    Bytes read(const ZipEntry& entry) const;

private:
    Path file_;
    std::vector<ZipEntry> entries_;
};

}  // namespace setup
