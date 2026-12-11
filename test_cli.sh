#!/bin/bash
# End-to-end test: drives the real program through its menus.
set -u
cd "$(dirname "$0")/.."
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
F="$D/data.txt"
fail=0
check() { if grep -qF -- "$2" <<<"$1"; then echo "ok   - $3"; else echo "FAIL - $3 (missing: $2)"; fail=1; fi; }
absent() { if grep -qF -- "$2" <<<"$1"; then echo "FAIL - $3 (unexpected: $2)"; fail=1; else echo "ok   - $3"; fi; }

# Session 1: client posts tasks (incl. duplicate, bad rating), freelancers apply.
OUT=$(printf '%s\n' \
 2 Acme 1 "Web Developer" 4 1 "web  developer" 2 1 "Designer" abc 2 0 \
 1 1 1 1 "Designer" end 0 0 \
 1 1 1 1 "Web Developer" "Desinger" 1 end 0 0 \
 1 1 99 1 "Web Developer" end 0 0 \
 3 | ./fms "$F")
check "$OUT" "\"Web Developer\" posted." "post project"
check "$OUT" "A project with that name already exists." "duplicate (case/space-insensitive) rejected"
check "$OUT" "Please enter a number between 1 and 5." "bad rating re-prompted"
check "$OUT" "Applied for \"Designer\"." "freelancer 1 applies"
check "$OUT" "needs rating 4 but yours is 2." "rating gate"
check "$OUT" "Did you mean" "typo suggestions"
[ -s "$F" ] && echo "ok   - data file written" || { echo "FAIL - no data file"; fail=1; }

# Session 2: data persisted; client sees applicants (suffix tree search).
OUT=$(printf '%s\n' 2 Acme 2 3 desinger 1 0 3 | ./fms "$F")
check "$OUT" "Designer (min rating 2, client: Acme):" "projects persisted across runs"
check "$OUT" "Liam (ID 1)" "applicant listed after restart"
check "$OUT" "1 applicant(s): Liam (ID 1)" "Designer has exactly one applicant"
check "$OUT" "1 applicant(s): Ivy (ID 99)" "ID 99 (old out-of-bounds bug) works"
absent "$OUT" "Liam (ID 1), " "rating-blocked freelancer not listed twice"

# Registration + invalid input + EOF handling.
OUT=$(printf '%s\n' 1 2 "Test User" "c++, python" 2 0 1 1 500 100 0 3 | ./fms "$F")
check "$OUT" "Your freelancer ID is 100" "register new freelancer"
check "$OUT" "Skills: c++, python" "profile shows skills"
check "$OUT" "Please enter a number between 0 and 100." "ID 500 rejected, no crash"
check "$OUT" "Goodbye!" "clean exit on end of input"

# Corrupt data file must not crash.
printf 'garbage\nPROJECT|x\nAPPLY|abc|y\n' > "$F"
OUT=$(printf '3\n' | ./fms "$F"); check "$OUT" "Goodbye!" "corrupt data file tolerated"

[ $fail -eq 0 ] && echo "CLI tests passed" || { echo "CLI TESTS FAILED"; exit 1; }
