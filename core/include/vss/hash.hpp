// FNV-1a 64 (state hash, contract C2.7 §1) and SHA-256 (package hash, ADR-001 §7).
#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace vss {

class Fnv1a64 {
public:
    void bytes(const void* p, size_t n) {
        const auto* b = static_cast<const unsigned char*>(p);
        for (size_t i = 0; i < n; ++i) {
            h_ ^= b[i];
            h_ *= 0x100000001b3ULL;
        }
    }
    // Canonical little-endian bytes (x64 is little-endian; the build targets x64 only).
    void u8(std::uint8_t v) { bytes(&v, 1); }
    void i64(std::int64_t v) { bytes(&v, 8); }
    void u64(std::uint64_t v) { bytes(&v, 8); }
    // ADR-001 §7.2: reals are binary64 with -0.0 written as +0.0 (R6 M1).
    void f64(double v) {
        if (v == 0.0) v = 0.0;
        bytes(&v, 8);
    }
    std::uint64_t value() const { return h_; }

private:
    std::uint64_t h_ = 0xcbf29ce484222325ULL;
};

std::string hex64(std::uint64_t v);
bool parse_hex64(const std::string& s, std::uint64_t& out);

class Sha256 {
public:
    Sha256();
    void update(const void* data, size_t n);
    void update(const std::string& s) { update(s.data(), s.size()); }
    std::string hex_digest();  // finalizes

private:
    void block(const unsigned char* p);
    std::uint32_t h_[8];
    unsigned char buf_[64];
    size_t len_ = 0;
    std::uint64_t total_ = 0;
};

}  // namespace vss
