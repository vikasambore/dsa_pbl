# 06 — Test Cases, Live Demo Script & Viva Prep

## 1. Unit & Integration Test Matrix

### Data Structure Tests (`tests/test_ds.c`)

| Module | Test Case | Expected Result |
|---|---|---|
| **Taal CLL** | Build Teentaal (`4+4+4+4`, 16) | 16 nodes; stepping 16 times from `sam` returns to `sam` |
| **Taal CLL** | Build Jhaptal (`2+3+2+3`, 10) | 10 nodes; vibhag markers at 1 (`S`), 3 (`T2`), 6 (`K`), 8 (`T3`) |
| **Taal CLL** | Invalid vibhag sum (e.g., 16 with `4+4+4+3`) | Rejected cleanly; no allocation leak |
| **Bol DLL** | Insert into empty list | `head == tail == cursor`, `count == 1`, `prev == next == NULL` |
| **Bol DLL** | Insert before/after cursor in middle | Links satisfy `a->next == b && b->prev == a` both ways |
| **Bol DLL** | Delete head, middle, tail, and single node | `head`/`tail`/`cursor` stay valid; count decrements correctly |
| **Bol DLL** | Delete from empty list | Graceful no-op / error code (no crash) |
| **Two Stacks** | Push edit → Undo → Redo | Composition matches modified → original → modified |
| **Two Stacks** | Undo → perform *new* edit → Redo | `redo_stack` is cleared; Redo reports empty; no memory leak |
| **Two Stacks** | Undo on empty stack | Graceful message (no underflow) |
| **Two Stacks** | Add Palta → Undo → Redo | Palta detaches from tree on Undo and reattaches on Redo |
| **Trie** | Insert `"Dha"`, `"Dhin"`, `"Dhi"`, `"Tirakita"`; prefix `"Dh"` | Returns `Dha, Dhi, Dhin` (case-insensitive query `"dh"` works too) |
| **Trie** | Prefix with no match (`"zz"`) | Returns 0 matches cleanly |
| **Trie** | Exact word that is also a prefix (`"Dha"` vs `"DhaGe"`) | Both returned properly (`is_end` honored) |
| **Hash Table** | Insert & lookup (mixed case) | `"teentaal kayada 1"` finds `"Teentaal Kayada 1"` |
| **Hash Table** | Duplicate name insert | Rejected with duplicate error |
| **Hash Table** | Delete entry inside a collision chain | Chain stays intact; other colliding key is still found |
| **Heap** | Insert 3 pieces with scores `2.5, 8.1, 4.0` | `peek_max()` returns `8.1`; popping yields `8.1, 4.0, 2.5` |
| **Heap** | Mark top piece practiced today | Priority drops; second-most-neglected piece moves to top |
| **Comp Tree** | Kayada → 2 Paltas → Tihai under Palta 1 | DFS prints exact hierarchy; freeing root frees entire subtree |

### Validation Tests (`tests/test_validator.c`)

| Case | Taal | Start | Phrase / Params | Expected |
|---|---|---|---|---|
| 1-avartan kayada | Teentaal (16) | 1 | 16 bols (`k=1`) | **VALID** (1 avartan, remainder 0) |
| Short kayada | Teentaal (16) | 1 | 15 bols (`k=1`) | **INVALID** (remainder 15, short by 1) |
| Valid damdar tihai | Teentaal (16) | 1 | `L=5, D=1, R=3, last=1` | **VALID** (lands on matra 1 = Sam) |
| Invalid damdar tihai | Teentaal (16) | 1 | `L=5, D=2, R=3, last=1` | **INVALID** (lands on matra 3, +2 past Sam) |
| Valid bedam tihai from khali | Teentaal (16) | 9 | `L=3, D=0, R=3, last=1` | **VALID** (lands on matra 1 = Sam) |
| Valid Jhaptal tihai | Jhaptal (10) | 1 | `L=3, D=1, R=3, last=1` | **VALID** (lands on matra 1 = Sam) |
| Valid Rupak tihai | Rupak (7) | 1 | `L=2, D=1, R=3, last=1` | **VALID** (lands on matra 1 = Sam) |
| Cross-taal reuse (no hard-coding) | Ektaal (12) | 1 | `L=3, D=2, R=3, last=1` | **VALID** (lands on matra 1 = Sam) |

### Memory & Safety Checks

```bash
# Linux / WSL / MSYS2 with AddressSanitizer + UBSan
gcc -std=c11 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined ... -o tabla_test
./tabla_test

# Or Valgrind (Linux / WSL)
valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=1 ./tabla_mgr
```

---

## 2. Live Demo Script (Teacher Evaluation)

Prepare `data/*.txt` seeded beforehand so the demo takes **3–5 minutes** cleanly with zero awkward typing.

### Scenario 1 — Cyclic Taal, Composition Tree, Undo & Redo
1. Open **1.1 View Taals** → show **Teentaal (16)** wrapping around from matra 16 back to matra 1 (*Sam*).
2. Open **2.2 Create Composition** → create `Demo Kayada` in `Teentaal` (`16` bols from [07_DATA_SEED.md](file:///d:/vikas-data/Desktop/tabla/dsa_pbl/07_DATA_SEED.md)).
3. Open **2.3 View Composition Tree & Grid** → show the 4×4 vibhag grid with `X`, `2`, `0`, `3` markers.
4. Open **2.4 Add Variation** → attach `Palta 1` under `Demo Kayada`; re-print the tree to show the parent → child link.
5. Open **3.5 Undo** → re-print the tree to show `Palta 1` disappeared (moved to `redo_stack`).
6. Open **3.6 Redo** → re-print the tree to show `Palta 1` restored.
7. Optionally edit one bol (e.g., `Dhin` → `Tin`), undo it, and redo it to highlight both DLL editing and command-stack undo/redo.

### Scenario 2 — Sam-Landing Validation (Valid vs. Invalid Tihai)
1. Validate a **correct** Teentaal damdar tihai (`L=5, D=1`, palla `Dha Dhin Dha Ge Dha`):
   - Show output: `total = 17, final Dha strikes matra 1 (Sam) -> VALID`.
2. Change gap `D` from `1` to `2` (or use the seeded invalid tihai):
   - Show output: `total = 19, final Dha strikes matra 3 (+2 matras past Sam) -> INVALID`.
3. Bonus: quickly show **Jhaptal (10)** (`L=3, D=1` → VALID) to prove the code is **not** hard-coded to 16 matras!

### Scenario 3 — Trie Autocomplete, Hash Table Lookup & Practice Heap
1. Open **5.3 Bol Autocomplete** → type `"Dh"` → show matching bols (`Dha, DhaGe, Dhi, Dhin, DhinNa`).
2. Open **5.4 Prefix Composition Search** → type `"Dha"` → show compositions starting with that bol prefix.
3. Open **5.1 Lookup by Name** → enter `"Teentaal Kayada 1"` → retrieved via Hash Table (show bucket index/probe info via **7.3 DS Stats**!).
4. Open **6.1 Practice Queue** → show top most neglected piece → run **6.2 Mark Practiced** → re-open **6.1** to prove the Max-Heap reordered in O(log n).

---

## 3. Likely CS233AI Viva Questions & Concise Answers

| Question | Strong Answer |
|---|---|
| **Why Circular Linked List instead of an array for the taal?** | The cycle structurally wraps matra `N` back to `sam` (`last->next == sam`), modeling tabla's endless cycle cleanly without modulo arithmetic in traversal code. An array would also work with `% N`, so mention that CLL gives O(1) wrap traversal and natural pointer representation, while the matra-indexed timeline array complements it for O(1) random slot access. |
| **Why Doubly Linked List instead of Singly Linked List for bols?** | Inserting before a cursor, deleting the current bol, and moving left/right all take O(1) with `prev` pointers; a singly linked list would need an O(B) rescan to find the predecessor. |
| **Why Two Stacks for undo/redo?** | Edits undo in exact reverse chronological order (LIFO). Undoing pops from `undo_stack` onto `redo_stack`; any new edit clears `redo_stack` to keep history consistent. |
| **Why Trie instead of linear search or Hash Table for autocomplete?** | A Hash Table only answers exact-match queries in O(1); it cannot list all strings sharing a prefix without scanning everything. A Trie resolves a prefix in O(L) time independent of dictionary size. |
| **How do you handle Hash Table collisions?** | Separate chaining with linked lists and a prime bucket count (`101`), using case-insensitive djb2 hashing. Deletion unlinks the node without needing tombstones. |
| **Why Heap instead of sorting the array every time?** | Re-sorting takes O(n log n) after every edit/practice update. A Max-Heap keeps the most neglected composition at the root in O(1) peek and updates in O(log n). |
| **What happens if you undo an action and then make a new edit?** | The `redo_stack` is cleared and any heap-allocated `detached_node` owned by discarded redo entries is freed immediately to prevent memory leaks and branched history. |
| **How is your composition tree stored without limiting paltas per kayada?** | Left-child / right-sibling (`first_child`, `next_sibling`) representation of an N-ary tree, allowing arbitrary variations per composition and sub-tihais per palta. |

