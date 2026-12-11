#include "bloom.hpp"
#include <cstdint>

namespace {
using u64 = std::uint64_t;

// Polynomial rolling hash, base 37.
u64 h1(const std::string &s) {
    u64 h = 8;
    for (unsigned char c : s) h = h * 37 + c;
    return h;
}
// djb2.
u64 h2(const std::string &s) {
    u64 h = 5381;
    for (unsigned char c : s) h = ((h << 5) + h) + c;
    return h;
}
// FNV-1a.
u64 h3(const std::string &s) {
    u64 h = 1469598103934665603ULL;
    for (unsigned char c : s) { h ^= c; h *= 1099511628211ULL; }
    return h;
}
// sdbm (uses every character, unlike the old h4 which only read s[0]).
u64 h4(const std::string &s) {
    u64 h = 0;
    for (unsigned char c : s) h = c + (h << 6) + (h << 16) - h;
    return h;
}
} // namespace

BloomFilter::BloomFilter(std::size_t bits) : bits_(bits ? bits : 1, false) {}

void BloomFilter::insert(const std::string &s) {
    const u64 n = bits_.size();
    bits_[h1(s) % n] = true;
    bits_[h2(s) % n] = true;
    bits_[h3(s) % n] = true;
    bits_[h4(s) % n] = true;
}

bool BloomFilter::mightContain(const std::string &s) const {
    const u64 n = bits_.size();
    return bits_[h1(s) % n] && bits_[h2(s) % n] && bits_[h3(s) % n] && bits_[h4(s) % n];
}
