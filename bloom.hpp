#ifndef BLOOM_H
#define BLOOM_H

#include <cstddef>
#include <string>
#include <vector>

// Bloom filter with four independent hash functions.
// mightContain() == false  -> the string was definitely never inserted.
// mightContain() == true   -> it was probably inserted (false positives possible),
//                             so callers must confirm with an exact lookup.
class BloomFilter {
public:
    explicit BloomFilter(std::size_t bits = 8192);
    void insert(const std::string &s);
    bool mightContain(const std::string &s) const;

private:
    std::vector<bool> bits_;
};

#endif
