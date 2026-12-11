// Randomised checks of the three data structures against naive implementations.
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>
#include <set>
#include "BK_Tree.hpp"
#include "PatternSearch.hpp"
#include "Suffix_tree.hpp"
#include "bloom.hpp"

static int failures = 0;
#define CHECK(c) do { if (!(c)) { std::cerr << "FAIL line " << __LINE__ << ": " #c "\n"; failures++; } } while (0)

static std::vector<int> naive(const std::string &t, const std::string &p) {
    std::vector<int> r;
    for (size_t i = 0; i + p.size() <= t.size(); i++)
        if (t.compare(i, p.size(), p) == 0) r.push_back((int)i);
    return r;
}

int main() {
    std::mt19937 rng(12345);

    // Suffix tree: many random texts (small alphabet = lots of repeats), rebuilt repeatedly.
    for (int iter = 0; iter < 300; iter++) {
        int len = 1 + rng() % 60;
        std::string t;
        for (int i = 0; i < len; i++) t += "abc\xC3"[rng() % 4];   // includes a non-ASCII byte
        t += '$';
        buildSuffixTree(t.c_str());
        for (int q = 0; q < 30; q++) {
            std::string p;
            int pl = 1 + rng() % 5;
            for (int i = 0; i < pl; i++) p += "abc\xC3"[rng() % 4];
            CHECK(findOccurrences(p, returnRoot(), t.c_str()) == naive(t, p));
        }
    }
    destroySuffixTree();

    // Edit distance known values.
    CHECK(editDistance("kitten", "sitting") == 3);
    CHECK(editDistance("", "abc") == 3);
    CHECK(editDistance("same", "same") == 0);

    // BK-tree vs brute force, with words far longer than the old 10-char limit.
    BkTree bk;
    std::vector<std::pair<std::string, int>> words;
    std::set<std::string> seen;
    for (int i = 0; i < 500; i++) {
        std::string w;
        int wl = 1 + rng() % 40;
        for (int j = 0; j < wl; j++) w += (char)('a' + rng() % 4);
        int rating = 1 + rng() % 5;
        bool fresh = seen.insert(w).second;
        CHECK(bk.add(w, rating) == fresh);
        if (fresh) words.push_back({w, rating});
    }
    CHECK(bk.size() == words.size());
    for (int q = 0; q < 200; q++) {
        std::string w;
        int wl = 1 + rng() % 40;
        for (int j = 0; j < wl; j++) w += (char)('a' + rng() % 4);
        int tol = rng() % 4, rating = 1 + rng() % 5;
        std::set<std::string> expect;
        for (auto &p : words)
            if (editDistance(p.first, w) <= tol && p.second <= rating) expect.insert(p.first);
        auto got = bk.similar(w, tol, rating);
        CHECK(std::set<std::string>(got.begin(), got.end()) == expect);
        CHECK(got.size() == expect.size());
    }

    // Bloom filter: no false negatives, and a sane false-positive rate.
    BloomFilter bf(8192);
    for (int i = 0; i < 300; i++) bf.insert("task" + std::to_string(i));
    for (int i = 0; i < 300; i++) CHECK(bf.mightContain("task" + std::to_string(i)));
    int fp = 0;
    for (int i = 1000; i < 3000; i++) fp += bf.mightContain("other" + std::to_string(i));
    std::cout << "bloom false positives: " << fp << "/2000\n";
    CHECK(fp < 200);

    std::cout << (failures ? "FAILED\n" : "structure tests passed\n");
    return failures ? 1 : 0;
}
