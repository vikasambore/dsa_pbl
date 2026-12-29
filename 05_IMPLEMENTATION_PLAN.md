# 05 — Implementation Plan & Milestones

Follow these phases strictly in order so you always have a working, demoable build at the end of every phase.

---

## Phase Overview

```mermaid
flowchart LR
    P0["Phase 0<br/>Setup & Lock C/C++"] --> P1["Phase 1<br/>Taal CLL + Timeline"]
    P1 --> P2["Phase 2<br/>Bol DLL + Comp Tree"]
    P2 --> P3["Phase 3<br/>Sam & Tihai Validator"]
    P3 --> P4["Phase 4<br/>Hash, Trie & Undo/Redo"]
    P4 --> P5["Phase 5<br/>Heap & File I/O"]
    P5 --> P6["Phase 6<br/>Tests, Leaks & Demo"]
    P6 -. optional .-> P7["Phase 7<br/>Stretch & SegTree"]
```

---

## Phase-by-Phase Checklist

### Phase 0 — Decisions & Project Setup
- [ ] Confirm open questions with the teacher ([01_PROBLEM_STATEMENT.md](file:///d:/vikas-data/Desktop/tabla/dsa_pbl/01_PROBLEM_STATEMENT.md#6-open-questions)): C vs C++, scratch-only rules, experiential DS requirement.
- [ ] Create `src/`, `data/`, `tests/`, and `Makefile` inside `dsa_pbl/`.
- [ ] Verify compiler (`gcc --version` or `g++ --version`) builds a minimal `main` with `-Wall -Wextra -Wpedantic`.
- **Exit criterion:** `make` compiles cleanly with zero warnings.

### Phase 1 — Taal Cycle (Circular LL) & Normalization
- [ ] Implement `normalize.h/.c` (trim, lowercase, CSV splitting).
- [ ] Implement `taal_cll.h/.c` (`taal_create`, `taal_build_from_vibhags`, `taal_get_matra`, `taal_print_cycle`, `taal_free`).
- [ ] Validate `sum(vibhag_sizes) == total_matras` and reject invalid taals.
- [ ] Load and display **Teentaal (16)** and **Jhaptal (10)** without hard-coding 16.
- **Exit criterion:** Printing a taal wraps smoothly back to Sam and passes CLL leak check.

### Phase 2 — Bol Sequence (Doubly LL) & Composition Tree (N-ary Tree)
- [ ] Implement `bol_dll.h/.c` (`push_back`, `insert_before_cursor`, `insert_after_cursor`, `delete_at_cursor`, `edit_at_cursor`, `move_left/right`, `sum_durations`, `clone`, `free`).
- [ ] Implement `comp_tree.h/.c` (first-child / next-sibling: `create_node`, `add_child`, `detach_child`, `find_by_id`, `print_tree_dfs`, `free_subtree`).
- [ ] Implement `timeline.h/.c` (map `CompNode` + `Taal` CLL into vibhag-aligned slot grid).
- **Exit criterion:** Create a Kayada, add Palta 1 and Tihai 1 beneath it, edit bols mid-phrase, and print the indented tree + vibhag grid.

### Phase 3 — Validation Engine (Core Differentiator)
- [ ] Implement `validate_cycle_fit()` for repeating compositions (kayada, palta, rela, peshkar).
- [ ] Implement `validate_tihai()` with exact landing beat and early/late error delta.
- [ ] Verify all worked examples from [04_ALGORITHMS_AND_VALIDATION.md](file:///d:/vikas-data/Desktop/tabla/dsa_pbl/04_ALGORITHMS_AND_VALIDATION.md#worked-verification-examples) in `tests/test_validator.c`.
- **Exit criterion:** Valid tihai reports `VALID (lands on Sam)`, invalid tihai reports `INVALID (lands on matra X, off by Y)`.

### Phase 4 — Search (Hash Table + Trie) & Undo/Redo (Two Stacks)
- [ ] Implement `comp_hash.h/.c` (separate chaining, djb2 case-insensitive hash, insert/find/delete/stats).
- [ ] Implement `bol_trie.h/.c` (bol dictionary autocomplete + optional bol-prefix → composition ID lookup).
- [ ] Implement `action_stack.h/.c` (undo & redo stacks with command records; clearing redo frees any detached variation nodes).
- [ ] Hook `insert`, `edit`, `delete`, and `add_variation` through the undo/redo controller.
- **Exit criterion:** Typing `"Dh"` lists matching bols; lookup by name returns composition in O(1) avg; undo/redo cleanly reverts and reapplies both bol edits and added paltas.

### Phase 5 — Practice Priority Queue (Max-Heap) & Persistence
- [ ] Implement `practice_heap.h/.c` (`insert`, `peek_max`, `pop_max`, `update_practiced`, `rebuild`, `print_top_n`, `free`).
- [ ] Implement `storage.h/.c` to load/save `taals.txt`, `bols.txt`, `compositions.txt`, and `practice.txt`.
- [ ] Seed `data/*.txt` using [07_DATA_SEED.md](file:///d:/vikas-data/Desktop/tabla/dsa_pbl/07_DATA_SEED.md).
- **Exit criterion:** Restarting the program preserves compositions, variations, and practice history; marking the top piece practiced drops its priority and promotes the next neglected piece.

### Phase 6 — Full CLI Polish, Unit Tests & Memory Verification
- [ ] Wire up the complete menu from [03_ARCHITECTURE_AND_DESIGN.md](file:///d:/vikas-data/Desktop/tabla/dsa_pbl/03_ARCHITECTURE_AND_DESIGN.md#5-cli-menu-flow) including **7.3 DS Stats**.
- [ ] Complete `tests/test_ds.c` covering edge cases in [06_TEST_CASES_AND_DEMO.md](file:///d:/vikas-data/Desktop/tabla/dsa_pbl/06_TEST_CASES_AND_DEMO.md).
- [ ] Run Valgrind / AddressSanitizer + UBSan with zero leaks and zero invalid reads/writes.
- [ ] Rehearse the 3 teacher demo scenarios end-to-end.
- **Exit criterion:** All core features + 3 demo scenarios work reliably from a clean build.

### Phase 7 — Stretch Goals (Only After Phase 6 Is Complete!)
- [ ] **Layakari:** Allow per-section `k = 1, 2, 3, 4` rendering inside `timeline.c` with sub-beat grouping `[Dha Dhin]`.
- [ ] **Tihai Calculator:** Solve valid `(palla_length, gap)` pairs for a given taal and start matra.
- [ ] **Text Export:** Write formatted tree + vibhag grid report to `exports/<name>.txt`.
- [ ] **Experiential Learning DS:** Add `seg_tree.h/.c` for O(log M) range bol-count queries (or a Skip List).

---

## Suggested Cut Line (If Deadline Hits Early)

| Priority | Must Keep | Safe to Simplify / Defer |
|---|---|---|
| **P0 (Core Demo)** | Taal CLL, Bol DLL, Undo/Redo Stacks, Trie, Hash Table, Composition Tree, Sam/Tihai Validator | CLI pretty colors, multi-line prompts |
| **P1 (Complete Core)** | Max-Heap practice queue, File load/save, DS Stats view | Dynamic resizing (fixed safe capacities ok if bounds-checked) |
| **P2 (Stretch)** | Layakari grid, Tihai calculator, `.txt` export, Segment Tree / Skip List | Defer unless P0 and P1 are 100% tested |
