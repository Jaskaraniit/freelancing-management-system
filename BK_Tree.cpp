#include "BK_Tree.hpp"
#include <algorithm>
#include <cstdlib>
#include <utility>

int editDistance(const std::string &a, const std::string &b) {
    const std::size_t n = a.size(), m = b.size();
    std::vector<int> prev(m + 1), cur(m + 1);
    for (std::size_t j = 0; j <= m; j++) prev[j] = static_cast<int>(j);
    for (std::size_t i = 1; i <= n; i++) {
        cur[0] = static_cast<int>(i);
        for (std::size_t j = 1; j <= m; j++) {
            if (a[i - 1] == b[j - 1])
                cur[j] = prev[j - 1];
            else
                cur[j] = 1 + std::min({prev[j], cur[j - 1], prev[j - 1]});
        }
        std::swap(prev, cur);
    }
    return prev[m];
}

int toleranceFor(std::size_t len) {
    if (len <= 3) return 0;
    if (len <= 5) return 1;
    return 2;
}

bool BkTree::add(const std::string &word, int rating) {
    if (nodes_.empty()) {
        nodes_.push_back({word, rating, {}});
        return true;
    }
    std::size_t cur = 0;
    while (true) {
        int d = editDistance(nodes_[cur].word, word);
        if (d == 0)
            return false;
        auto it = nodes_[cur].next.find(d);
        if (it == nodes_[cur].next.end()) {
            nodes_.push_back({word, rating, {}});
            nodes_[cur].next[d] = static_cast<int>(nodes_.size()) - 1;
            return true;
        }
        cur = static_cast<std::size_t>(it->second);
    }
}

std::vector<std::string> BkTree::similar(const std::string &word, int tolerance, int userRating) const {
    std::vector<std::pair<int, std::string>> found;
    if (nodes_.empty())
        return {};

    std::vector<std::size_t> stack{0};
    while (!stack.empty()) {
        const Node &node = nodes_[stack.back()];
        stack.pop_back();
        int d = editDistance(node.word, word);
        if (d <= tolerance && node.rating <= userRating)
            found.push_back({d, node.word});
        for (const auto &edge : node.next)
            if (std::abs(edge.first - d) <= tolerance)
                stack.push_back(static_cast<std::size_t>(edge.second));
    }
    std::sort(found.begin(), found.end());
    std::vector<std::string> out;
    for (auto &f : found) out.push_back(f.second);
    return out;
}
