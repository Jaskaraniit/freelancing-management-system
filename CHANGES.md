# What was fixed

- Applicant list re-enabled (was commented out); now shows names via the suffix tree.
- BK-tree: removed 100-node and 20-slot limits (out-of-bounds writes); no more debug prints; no VLAs.
- Bloom filter: `h4` only used `s[0]`; weak/overflow-prone hashes replaced; false positives are now confirmed by exact lookup.
- Suffix tree: non-ASCII input no longer indexes negatively; state reset between builds; memory freed; unambiguous record separators (subset skill names OK).
- Input: validation everywhere, no `stoi` crashes, no unchecked index, spaces allowed in names, `goto` removed.
- Freelancer ID 99 read past the end of the names list (99 names, 100 ratings) -> added a 100th name ("Ivy").
- Added: saving/loading, freelancer registration and profile, client name, project browsing, Makefile, tests.
