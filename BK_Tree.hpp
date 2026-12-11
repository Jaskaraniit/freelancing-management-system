#ifndef BK_TREE_H
#define BK_TREE_H

#include <map>
#include <string>
#include <vector>

int editDistance(const std::string &a, const std::string &b);

// Largest typo distance accepted for a word of the given length
// (short words get a stricter limit so "cat" does not match "dog").
int toleranceFor(std::size_t wordLength);

// BK-tree over strings with no limit on node count or word length.
class BkTree {
public:
    // Adds a word with the minimum rating needed for it.
    // Returns false (and changes nothing) if the word is already stored.
    bool add(const std::string &word, int rating);

    // Words within `tolerance` edits of `word` whose required rating is
    // <= userRating, closest first.
    std::vector<std::string> similar(const std::string &word, int tolerance, int userRating) const;

    std::size_t size() const { return nodes_.size(); }

private:
    struct Node {
        std::string word;
        int rating;
        std::map<int, int> next;   // edit distance -> index of child node
    };
    std::vector<Node> nodes_;
};

#endif
