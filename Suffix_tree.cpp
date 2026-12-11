// Ukkonen's linear-time suffix tree construction.
#include "Suffix_tree.hpp"
#include <cstring>

namespace {
const char *test = nullptr;      // text the tree is built over
SNode *root = nullptr;
SNode *lastNewNode = nullptr;
SNode *activeNode = nullptr;
int activeEdge = -1;
int activeLength = 0;
int remainingSuffixCount = 0;
int END = -1;                    // shared end of all leaf edges
int *rootEnd = nullptr;
int textSize = -1;

// Index into children[] must never be negative, so go through unsigned char.
inline int ch(int i) { return static_cast<unsigned char>(test[i]); }

int walkDown(SNode *A) {
    if (activeLength >= edgeLength(A)) {
        activeNode = A;
        activeLength -= edgeLength(A);
        activeEdge += edgeLength(A);
        return 1;
    }
    return 0;
}

void extendSuffixTree(int pos) {
    END = pos;
    remainingSuffixCount++;
    lastNewNode = nullptr;

    while (remainingSuffixCount > 0) {
        if (activeLength == 0)
            activeEdge = pos;

        if (activeNode->children[ch(activeEdge)] == nullptr) {
            activeNode->children[ch(activeEdge)] = newNode(pos, &END);
            if (lastNewNode != nullptr) {
                lastNewNode->suffixLink = activeNode;
                lastNewNode = nullptr;
            }
        } else {
            SNode *next = activeNode->children[ch(activeEdge)];
            if (walkDown(next))
                continue;

            if (test[next->start + activeLength] == test[pos]) {
                if (lastNewNode != nullptr && activeNode != root) {
                    lastNewNode->suffixLink = activeNode;
                    lastNewNode = nullptr;
                }
                activeLength++;
                break;
            }

            int *splitEnd = new int(next->start + activeLength - 1);
            SNode *split = newNode(next->start, splitEnd);
            activeNode->children[ch(activeEdge)] = split;

            split->children[ch(pos)] = newNode(pos, &END);
            next->start += activeLength;
            split->children[ch(next->start)] = next;

            if (lastNewNode != nullptr)
                lastNewNode->suffixLink = split;
            lastNewNode = split;
        }

        remainingSuffixCount--;
        if (activeNode == root && activeLength > 0) {
            activeLength--;
            activeEdge = pos - remainingSuffixCount + 1;
        } else if (activeNode != root) {
            activeNode = activeNode->suffixLink;
        }
    }
}

void setSuffixIndex(SNode *n, int labelHeight) {
    if (n == nullptr)
        return;
    bool isLeaf = true;
    for (int i = 0; i < ALPHABET; i++) {
        if (n->children[i] != nullptr) {
            isLeaf = false;
            setSuffixIndex(n->children[i], labelHeight + edgeLength(n->children[i]));
        }
    }
    if (isLeaf)
        n->suffixIndex = textSize - labelHeight;
}

void freeSubtree(SNode *n) {
    if (n == nullptr)
        return;
    for (int i = 0; i < ALPHABET; i++)
        freeSubtree(n->children[i]);
    if (n->suffixIndex == -1)   // internal nodes (and root) own their end pointer
        delete n->end;
    delete n;
}
} // namespace

SNode* newNode(int start, int *end) {
    SNode *node = new SNode();
    for (int i = 0; i < ALPHABET; i++)
        node->children[i] = nullptr;
    node->suffixLink = root;
    node->start = start;
    node->end = end;
    node->suffixIndex = -1;
    return node;
}

int edgeLength(const SNode *a) {
    if (a == root)
        return 0;
    return *(a->end) - a->start + 1;
}

void buildSuffixTree(const char *text) {
    destroySuffixTree();          // safe when no tree exists; resets all state
    test = text;
    textSize = static_cast<int>(strlen(text));
    rootEnd = new int(-1);
    root = newNode(-1, rootEnd);
    activeNode = root;
    activeEdge = -1;
    activeLength = 0;
    remainingSuffixCount = 0;
    lastNewNode = nullptr;
    END = -1;

    for (int j = 0; j < textSize; j++)
        extendSuffixTree(j);
    setSuffixIndex(root, 0);
}

void destroySuffixTree() {
    freeSubtree(root);
    root = nullptr;
    rootEnd = nullptr;
    activeNode = nullptr;
    test = nullptr;
}

SNode* returnRoot() { return root; }
