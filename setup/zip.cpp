#include "zip.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <fstream>

namespace setup {
namespace {

std::uint32_t u16(const std::uint8_t* at) { return at[0] | at[1] << 8; }
std::uint32_t u32(const std::uint8_t* at) { return u16(at) | u16(at + 2) << 16; }

[[noreturn]] void broken() {
    throw Failed{tr(L"The .zip file is damaged or incomplete. Download it again.")};
}

}  // namespace

std::uint32_t crc_of(const Bytes& bytes) {
    static const std::array<std::uint32_t, 256> table = [] {
        std::array<std::uint32_t, 256> made{};
        for (std::uint32_t n = 0; n < 256; ++n) {
            std::uint32_t value = n;
            for (int bit = 0; bit < 8; ++bit) value = value >> 1 ^ (value & 1 ? 0xEDB88320u : 0);
            made[n] = value;
        }
        return made;
    }();
    std::uint32_t sum = ~0u;
    for (const std::uint8_t byte : bytes) sum = sum >> 8 ^ table[(sum ^ byte) & 0xFF];
    return ~sum;
}

namespace {

// The codes of a block: how many there are of each length, and their symbols in order.
struct Codes {
    std::array<std::uint16_t, 16> count{};
    std::array<std::uint16_t, 288> symbol{};

    void make(const std::uint8_t* lengths, int many) {
        count.fill(0);
        for (int n = 0; n < many; ++n) ++count[lengths[n]];
        std::array<std::uint16_t, 16> from{};
        for (int length = 1; length < 15; ++length) from[length + 1] = static_cast<std::uint16_t>(from[length] + count[length]);
        for (int n = 0; n < many; ++n) {
            if (lengths[n]) symbol[from[lengths[n]]++] = static_cast<std::uint16_t>(n);
        }
        count[0] = 0;
    }
};

class Inflate {
public:
    Inflate(const Bytes& in, std::size_t size) : in_(in) { out_.reserve(size); most_ = size; }

    Bytes run() {
        bool last = false;
        while (!last) {
            last = bits(1) != 0;
            switch (bits(2)) {
                case 0: stored(); break;
                case 1: fixed(); break;
                case 2: dynamic(); break;
                default: broken();
            }
        }
        if (out_.size() != most_) broken();
        return std::move(out_);
    }

private:
    std::uint32_t bits(int many) {
        while (held_ < many) {
            if (at_ >= in_.size()) broken();
            buffer_ |= static_cast<std::uint64_t>(in_[at_++]) << held_;
            held_ += 8;
        }
        const auto value = static_cast<std::uint32_t>(buffer_ & ((1ull << many) - 1));
        buffer_ >>= many;
        held_ -= many;
        return value;
    }

    int symbol(const Codes& codes) {
        int code = 0, first = 0, index = 0;
        for (int length = 1; length <= 15; ++length) {
            code |= static_cast<int>(bits(1));
            const int count = codes.count[length];
            if (code - count < first) return codes.symbol[index + (code - first)];
            index += count;
            first = (first + count) << 1;
            code <<= 1;
        }
        broken();
    }

    void put(std::uint8_t byte) {
        if (out_.size() >= most_) broken();
        out_.push_back(byte);
    }

    void stored() {
        buffer_ = 0;
        // What was read past this byte goes back.
        at_ -= held_ / 8;
        held_ = 0;
        if (at_ + 4 > in_.size()) broken();
        const std::uint32_t length = u16(&in_[at_]);
        if (length != (~u16(&in_[at_ + 2]) & 0xFFFF)) broken();
        at_ += 4;
        if (at_ + length > in_.size() || out_.size() + length > most_) broken();
        out_.insert(out_.end(), in_.begin() + static_cast<std::ptrdiff_t>(at_), in_.begin() + static_cast<std::ptrdiff_t>(at_ + length));
        at_ += length;
    }

    void fixed() {
        std::uint8_t lengths[288];
        for (int n = 0; n < 288; ++n) lengths[n] = n < 144 ? 8 : n < 256 ? 9 : n < 280 ? 7 : 8;
        Codes texts, distances;
        texts.make(lengths, 288);
        std::fill(lengths, lengths + 30, std::uint8_t{5});
        distances.make(lengths, 30);
        block(texts, distances);
    }

    void dynamic() {
        static const std::uint8_t kOrder[19] = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
        const int texts_many = static_cast<int>(bits(5)) + 257;
        const int distances_many = static_cast<int>(bits(5)) + 1;
        const int many = static_cast<int>(bits(4)) + 4;
        if (texts_many > 286 || distances_many > 30) broken();
        std::uint8_t lengths[320] = {};
        for (int n = 0; n < many; ++n) lengths[kOrder[n]] = static_cast<std::uint8_t>(bits(3));
        Codes of_lengths;
        of_lengths.make(lengths, 19);
        std::fill(std::begin(lengths), std::end(lengths), std::uint8_t{0});
        for (int n = 0; n < texts_many + distances_many;) {
            const int value = symbol(of_lengths);
            if (value < 16) {
                lengths[n++] = static_cast<std::uint8_t>(value);
                continue;
            }
            std::uint8_t what = 0;
            int times = 0;
            if (value == 16) {
                if (n == 0) broken();
                what = lengths[n - 1];
                times = 3 + static_cast<int>(bits(2));
            } else {
                times = value == 17 ? 3 + static_cast<int>(bits(3)) : 11 + static_cast<int>(bits(7));
            }
            if (n + times > texts_many + distances_many) broken();
            while (times--) lengths[n++] = what;
        }
        Codes texts, distances;
        texts.make(lengths, texts_many);
        distances.make(lengths + texts_many, distances_many);
        block(texts, distances);
    }

    void block(const Codes& texts, const Codes& distances) {
        static const std::uint16_t kLength[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
        static const std::uint8_t kLengthMore[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
        static const std::uint16_t kDistance[30] = {1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
                                                    193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
        static const std::uint8_t kDistanceMore[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};
        for (;;) {
            int value = symbol(texts);
            if (value == 256) return;
            if (value < 256) {
                put(static_cast<std::uint8_t>(value));
                continue;
            }
            value -= 257;
            if (value >= 29) broken();
            const std::size_t length = kLength[value] + bits(kLengthMore[value]);
            const int far = symbol(distances);
            if (far >= 30) broken();
            const std::size_t distance = kDistance[far] + bits(kDistanceMore[far]);
            if (distance > out_.size() || out_.size() + length > most_) broken();
            for (std::size_t n = 0; n < length; ++n) out_.push_back(out_[out_.size() - distance]);
        }
    }

    const Bytes& in_;
    std::size_t at_ = 0;
    std::uint64_t buffer_ = 0;
    int held_ = 0;
    std::size_t most_ = 0;
    Bytes out_;
};

Bytes part_of(const Path& file, std::uint64_t from, std::size_t size) {
    std::ifstream in(file, std::ios::binary);
    Bytes bytes(size);
    in.seekg(static_cast<std::streamoff>(from));
    if (!in.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size))) broken();
    return bytes;
}

}  // namespace

Zip::Zip(const Path& file) : file_(file) {
    std::error_code error;
    const std::uint64_t size = std::filesystem::file_size(file, error);
    if (error || size < 22) broken();
    // Its list is at its end, before a note of up to 64 KB.
    const std::size_t tail = static_cast<std::size_t>(std::min<std::uint64_t>(size, 22 + 0xFFFF));
    const Bytes end = part_of(file, size - tail, tail);
    std::size_t at = tail - 22;
    while (u32(&end[at]) != 0x06054B50) {
        if (at-- == 0) broken();
    }
    const std::uint32_t many = u16(&end[at + 10]), list_size = u32(&end[at + 12]), list_at = u32(&end[at + 16]);
    if (static_cast<std::uint64_t>(list_at) + list_size > size) broken();
    const Bytes list = part_of(file, list_at, list_size);
    std::size_t here = 0;
    for (std::uint32_t n = 0; n < many; ++n) {
        if (here + 46 > list.size() || u32(&list[here]) != 0x02014B50) broken();
        const std::uint8_t* one = &list[here];
        const std::size_t name = u16(one + 28);
        if (here + 46 + name > list.size()) broken();
        ZipEntry entry;
        entry.name.assign(reinterpret_cast<const char*>(one + 46), name);
        entry.method = static_cast<std::uint16_t>(u16(one + 10));
        entry.crc = u32(one + 16);
        entry.packed = u32(one + 20);
        entry.size = u32(one + 24);
        entry.at = u32(one + 42);
        std::replace(entry.name.begin(), entry.name.end(), '\\', '/');
        here += 46 + name + u16(one + 30) + u16(one + 32);
        if (!entry.name.empty() && entry.name.back() != '/') entries_.push_back(std::move(entry));
    }
}

Bytes Zip::read(const ZipEntry& entry) const {
    const Bytes head = part_of(file_, entry.at, 30);
    if (u32(head.data()) != 0x04034B50) broken();
    Bytes packed = part_of(file_, static_cast<std::uint64_t>(entry.at) + 30 + u16(&head[26]) + u16(&head[28]), entry.packed);
    Bytes bytes;
    if (entry.method == 0) bytes = std::move(packed);
    else if (entry.method == 8) bytes = Inflate(packed, entry.size).run();
    else throw Failed{tr(L"The .zip is packed in a way this program does not read.")};
    if (bytes.size() != entry.size || crc_of(bytes) != entry.crc) broken();
    return bytes;
}

}  // namespace setup
