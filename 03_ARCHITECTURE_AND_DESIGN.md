# 03 — Architecture, Language Choice & Design

This document covers the layered architecture, C vs. C++ decision, recommended folder layout, file persistence format, CLI flow, and error handling.

---

## 1. Layered Architecture

Keep **data structures**, **tabla rules/logic**, **storage**, and **CLI presentation** strictly separated so every structure can be unit-tested independently without `scanf`/`printf` clutter.

```mermaid
flowchart TD
    UI["CLI Layer (src/ui/cli.c)<br/>Menus, grid display, autocomplete prompt"]
    APP["App Controller (src/app/manager.c)<br/>Coordinates edits, undo/redo, search, practice"]
    VAL["Domain Logic (src/core/validator.c)<br/>Sam-landing, tihai check/calc, layakari mapping"]
    DS["Data Structures (src/ds/)<br/>CLL, DLL, Stacks, Trie, HashTable, Heap, Tree, Timeline"]
    IO["Persistence (src/io/storage.c)<br/>Load/save taals, compositions, practice log, .txt export"]

    UI --> APP
    APP --> VAL
    APP --> DS
    APP --> IO
    VAL --> DS
    IO --> DS
```

---

## 2. C vs. C++ Decision Guide

Choose **one** after checking with the CS233AI instructor:

| Criterion | Pure **C** (`gcc -std=c11`) | **C++** (`g++ -std=c++17`) |
|---|---|---|
| Best fit when project is… | **Implementation-heavy** (focus on pointers, structs, manual memory) | **Application-heavy** (focus on clean UX, modular OOP, faster CLI polish) |
| Manual DS credibility | Highest — zero ambiguity that nothing came from STL | High if you explicitly ban `std::stack`, `std::unordered_map`, `std::priority_queue` for core DS |
| String & file handling | More boilerplate (`strncpy`, `strtok`, `fgets`, manual resizing) | Much cleaner (`std::string`, `std::fstream` for I/O glue only) |
| Memory safety debugging | Manual `free()` everywhere (great practice, must run ASan/Valgrind) | RAII destructors reduce leaks cleanly |
| Course alignment (Sem III DS) | Often the default in Indian engineering DS labs | Commonly accepted when core DS are coded manually |

**Recommendation:**
- If your teacher grades heavily on raw pointer manipulation and C lab style → pick **C (C11)** and follow the structs in [02_DATA_STRUCTURES.md](file:///d:/vikas-data/Desktop/tabla/dsa_pbl/02_DATA_STRUCTURES.md) verbatim.
- If your teacher cares most about clean feature execution and OOP design → pick **C++17**, wrap each manual DS inside its own class (`TaalCycle`, `BolList`, `UndoRedoStacks`, `BolTrie`, `CompHashTable`, `PracticeHeap`, `CompTree`), and keep STL strictly out of the graded DS internals.

---

## 3. Recommended Code Layout

Create a separate `src/` directory inside `dsa_pbl/` when implementation starts:

```text
dsa_pbl/
├── README.md
├── 01_PROBLEM_STATEMENT.md ... 07_DATA_SEED.md
├── Makefile
├── data/
│   ├── taals.txt              # Seed definitions (Teentaal, Jhaptal, Ektaal, Rupak)
│   ├── bols.txt               # Canonical bol vocabulary for Trie autocomplete
│   ├── compositions.txt       # Saved compositions & variation trees
│   └── practice.txt           # Last-practiced day, count, difficulty
├── exports/                   # Generated .txt exports (stretch)
├── src/
│   ├── main.c                 # Startup, load data, run CLI, cleanup
│   ├── ds/
│   │   ├── taal_cll.h / .c        # Circular linked list (taal cycle)
│   │   ├── bol_dll.h / .c         # Doubly linked list (bols)
│   │   ├── action_stack.h / .c    # Two stacks (undo/redo)
│   │   ├── bol_trie.h / .c        # Trie (autocomplete + prefix search)
│   │   ├── comp_hash.h / .c       # Hash table (name & taal lookup)
│   │   ├── practice_heap.h / .c   # Max-heap (practice priority queue)
│   │   ├── comp_tree.h / .c       # N-ary composition tree (first-child/next-sibling)
│   │   ├── timeline.h / .c        # Matra-indexed sub-beat grid
│   │   └── seg_tree.h / .c        # Optional experiential learning structure
│   ├── core/
│   │   ├── validator.h / .c       # Cycle fit, sam-landing, tihai check/calculator
│   │   └── normalize.h / .c       # Lowercasing, trimming, bol tokenizing
│   ├── io/
│   │   └── storage.h / .c         # Text file save/load & .txt export
│   ├── app/
│   │   └── manager.h / .c         # Facade owning all DS instances
│   └── ui/
│       └── cli.h / .c             # Menus, prompts, formatted vibhag table
└── tests/
    ├── test_ds.c                  # Unit tests for all data structures
    └── test_validator.c           # Sam-landing & tihai test suite
```

*(If using C++, swap `.c` → `.cpp` and `.h` → `.hpp`.)*

### Suggested `Makefile` Flags

```makefile
CC      = gcc
CFLAGS  = -std=c11 -Wall -Wextra -Wpedantic -g
# Add -fsanitize=address,undefined during testing (Linux/WSL/MSYS2)
```

---

## 4. Lightweight File Persistence Format

No SQLite or external library needed — use plain line-oriented text files with explicit field delimiters (`|`) and a `#` comment convention.

### `data/taals.txt`
```text
# name|total_matras|vibhag_sizes_csv|markers_csv|theka_csv
# markers: S=Sam, T=Tali, K=Khali, .=None (one per vibhag start or per matra)
Teentaal|16|4,4,4,4|S,T2,K,T3|Dha,Dhin,Dhin,Dha,Dha,Dhin,Dhin,Dha,Dha,Tin,Tin,Ta,Ta,Dhin,Dhin,Dha
Jhaptal|10|2,3,2,3|S,T2,K,T3|Dhi,Na,Dhi,Dhi,Na,Ti,Na,Dhi,Dhi,Na
```

### `data/bols.txt`
```text
# One canonical bol per line (loaded into the Trie at startup)
Dha
Dhin
Dhi
Na
Ta
Tin
Ti
Te
Ke
Ge
Ghe
Tirakita
Kat
DhaGe
DhinNa
```

### `data/compositions.txt`
```text
# schema_version=1
# node_id|parent_id|kind|title|taal|layakari|start_matra|repeat|gap_slots|bols_csv
1|-1|KAYADA|Teentaal Kayada 1|Teentaal|1|1|1|0|Dha,Dha,Te,Te,Dha,Dha,Tu,Na,Ta,Ta,Te,Te,Dha,Dha,Dhi,Na
2|1|PALTA|Palta 1|Teentaal|1|1|1|0|Dha,Dha,Te,Te,Dha,Dha,Te,Te,Ta,Ta,Te,Te,Dha,Dha,Dhi,Na
3|2|TIHAI|Closing Tihai|Teentaal|1|1|3|1|Dha,Dhin,Dha,Ge,Dha
```

*Note:* Load roots (`parent_id == -1`) first, or keep a temporary `id -> CompNode*` lookup array during load, then link `parent_id` edges so file ordering cannot break tree reconstruction.

### `data/practice.txt`
```text
# comp_id|last_practiced_day|practice_count|difficulty
1|10|4|2
2|2|1|3
```

---

## 5. CLI Menu Flow

Keep menus flat, numeric, and fast to navigate during a live classroom demo:

```text
=== Tabla Composition Manager (CS233AI) ===
1. Taals
   1.1 List taals & view circular cycle
   1.2 Define new taal
2. Compositions & Tree
   2.1 List all compositions (with taal)
   2.2 Create composition (kayada/rela/peshkar/tihai/tukda)
   2.3 View composition tree & vibhag grid
   2.4 Add variation (palta or tihai) under a node
   2.5 Delete composition / variation
3. Edit Bols (opens active composition cursor)
   3.1 Insert bol (before / after cursor) — with Trie autocomplete
   3.2 Edit bol at cursor
   3.3 Delete bol at cursor
   3.4 Move cursor (left / right / jump)
   3.5 Undo last action
   3.6 Redo last action
4. Validate & Analyze
   4.1 Check cycle fit (avartan / sam-landing)
   4.2 Validate tihai (accept or show off-by matras)
   4.3 [Stretch] Tihai calculator
   4.4 [Stretch] Range query (Segment Tree)
5. Search & Autocomplete
   5.1 Lookup composition by exact name (Hash Table)
   5.2 Filter compositions by taal
   5.3 Bol prefix autocomplete (Trie)
   5.4 Search compositions by starting bol prefix (Trie)
6. Practice Queue (Heap)
   6.1 Show top N most neglected compositions
   6.2 Mark composition practiced today
7. Save / Export / Exit
   7.1 Save all data
   7.2 [Stretch] Export composition tree to .txt
   7.3 Show data structure stats (load factor, node counts, stack depths)
   0. Exit (prompt if unsaved changes)
```

> [!TIP]
> Menu **7.3 (DS Stats)** is a tiny 20-line addition that makes the viva awesome: show Circular LL size, Hash Table buckets/load factor/max chain length, Trie node count, Undo/Redo stack heights, and Heap size live!

---

## 6. Input Validation & Error Handling Checklist

- Reject empty taal/composition names and duplicate composition names (checked via Hash Table).
- Reject taals where `sum(vibhag_sizes) != total_matras` or `total_matras <= 0`.
- Reject invalid `layakari` values (must be positive integer, typically `1, 2, 3, 4`).
- Reject `start_matra < 1 || start_matra > taal->total_matras`.
- Reject editing/undo/redo on empty lists/stacks with clear messages (never dereference `NULL`).
- Guard all string reads with `fgets` + length checks (never `gets` or unbounded `scanf("%s")`).
- Detect malformed lines in `data/*.txt`, report line number, and skip gracefully instead of crashing.
