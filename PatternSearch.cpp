#include "PatternSearch.hpp"
#include <algorithm>

namespace {
void collectLeaves(const SNode *n, std::vector<int> &out) {
    if (n == nullptr)
        return;
    if (n->suffixIndex > -1) {
        out.push_back(n->suffixIndex);
        return;
    }
    for (int i = 0; i < ALPHABET; i++)
        collectLeaves(n->children[i], out);
}
} // namespace

std::vector<int> findOccurrences(const std::string &pattern, const SNode *root, const char *text) {
    std::vector<int> result;
    if (root == nullptr || pattern.empty())
        return result;

    const SNode *node = root;
    size_t idx = 0;
    while (true) {
        const SNode *child = node->children[static_cast<unsigned char>(pattern[idx])];
        if (child == nullptr)
            return result;

        int len = edgeLength(child);
        for (int k = 0; k < len && idx < pattern.size(); k++, idx++) {
            if (text[child->start + k] != pattern[idx])
                return result;
        }
        if (idx == pattern.size()) {      // whole pattern matched inside/at end of this edge
            collectLeaves(child, result);
            std::sort(result.begin(), result.end());
            return result;
        }
        node = child;
    }
}
