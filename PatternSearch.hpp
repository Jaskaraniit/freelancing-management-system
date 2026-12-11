#ifndef PATTERN_SEARCH_HPP
#define PATTERN_SEARCH_HPP

#include <string>
#include <vector>
#include "Suffix_tree.hpp"

// Returns the (sorted) start positions of every occurrence of `pattern` in the
// text the suffix tree was built from. Empty result when there is no match.
std::vector<int> findOccurrences(const std::string &pattern, const SNode *root, const char *text);

#endif
