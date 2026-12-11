Crafted By-

1) Sumit yadav 2023csb1167
2) Parvinder 2023csb1143
3) Jaskaran singh 2023mcb1297

# Freelancing Management System

A console app that matches clients and freelancers, built around three data structures.

## Build and run

    make            # builds ./fms  (needs g++ with C++17)
    ./fms           # data is saved in ./fms_data.txt
    ./fms my.txt    # or choose another data file
    make test       # data-structure fuzz tests + end-to-end menu tests

Try the sample data: `./fms demo.txt < client_task_examples.txt` posts ~70 tasks.

## Features

**Client**
- Enter your name, post projects with a minimum freelancer rating (1-5).
- Duplicate projects are rejected (case and extra spaces are ignored).
- See the applicants for all projects, or search one project by name
  (typos are corrected, e.g. `desinger` -> `Designer`).

**Freelancer**
- Log in with an ID (0-99 are pre-loaded) or register a new profile (name, skills; starts at rating 3).
- Apply for tasks. Typos are corrected, and tasks that need a higher rating than yours are refused.
- View your profile and applications, or browse all open tasks.

Everything (freelancers, projects, applications) is saved after each change.

## Where each data structure is used

| Structure | File | Purpose |
|---|---|---|
| BK-tree | `BK_Tree.*` | typo-tolerant task lookup (edit distance), no size/length limits |
| Bloom filter | `bloom.*` | quick "definitely new" check when posting; a "maybe" is confirmed with an exact lookup, so false positives cannot reject a genuinely new project |
| Suffix tree (Ukkonen) | `Suffix_tree.*`, `PatternSearch.*` | finds which freelancers applied to a task; rebuilt only when applications change |

## Input rules
- 1 to 99 characters per text field; `$`, `|` and control characters are not allowed.
- Task names can contain spaces. Tasks that are subsets of each other (e.g. `Dev` and `Developer`) are now fine.
- Invalid numbers are re-prompted; closing input exits cleanly.
