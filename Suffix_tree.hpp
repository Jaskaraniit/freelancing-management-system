#ifndef SUFFIX_TREE_H
#define SUFFIX_TREE_H

constexpr int ALPHABET = 256;

typedef struct SuffixTreeNode {
    struct SuffixTreeNode *suffixLink;
    struct SuffixTreeNode *children[ALPHABET];
    int suffixIndex;   // -1 for internal nodes, start of the suffix for leaves
    int *end;          // inclusive end of the edge label (shared END for leaves)
    int start;         // start of the edge label in the text
} SNode;

SNode* newNode(int start, int *end);
int edgeLength(const SNode *a);

// Builds a suffix tree over `text`. The text must end with a character that
// appears nowhere else (the program uses '$') and must stay alive and
// unchanged for as long as the tree is used.
void buildSuffixTree(const char *text);

// Frees every node and resets the module so a new tree can be built.
void destroySuffixTree();

SNode* returnRoot();

#endif
