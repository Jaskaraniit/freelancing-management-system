CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra
SRC       = main.cpp Suffix_tree.cpp PatternSearch.cpp bloom.cpp BK_Tree.cpp

fms: $(SRC) $(wildcard *.hpp)
	$(CXX) $(CXXFLAGS) -o $@ $(SRC)

tests/test_structures: tests/test_structures.cpp Suffix_tree.cpp PatternSearch.cpp bloom.cpp BK_Tree.cpp $(wildcard *.hpp)
	$(CXX) $(CXXFLAGS) -fsanitize=address,undefined -I. -o $@ tests/test_structures.cpp Suffix_tree.cpp PatternSearch.cpp bloom.cpp BK_Tree.cpp

test: tests/test_structures fms
	./tests/test_structures
	./tests/test_cli.sh

clean:
	rm -f fms tests/test_structures

.PHONY: test clean
