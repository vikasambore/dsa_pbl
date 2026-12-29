# Tabla Notebook — Tabla Composition Manager (CS233AI)

A structure-aware digital notebook for tabla students built in **C++17** with a lightweight local **Web GUI**. It models the cyclic structure of taals, validates whether compositions and tihais land on **sam**, organizes variations (*paltas* and *tihais*) in a tree, supports undo/redo editing, speeds up search with a Hash Table and Trie, and prioritizes neglected pieces with a Max-Heap.

**Course:** Data Structures (CS233AI), Semester III  
**Status:** Phases 0–7D complete and smoke-tested

> *Note:* This project inside `dsa_pbl/` is independent of the Flutter/Dart app in `../tabla_core/`.

---

## What Has Been Built Till Now

### Core & Extended Features

- **Taal Cycle Library:** Pre-loaded with **Teentaal (16)**, **Jhaptal (10)**, **Ektaal (12)**, and **Rupak (7, Sam/Khali `X/0`)**, plus the ability to **define new taals** right from the GUI (with validation that vibhag sizes sum to total matras).
- **Main Theka & Vilambit Variation:** Each taal displays both its base *barabar* theka and an **editable vilambit variation**, aligned by vibhag with Sam (`X`), Tali (`2`, `3`, `4`), and Khali (`0`) markers.
- **Interactive Circular Cycle View:** Click any beat or use **Step Next Beat / Play Visual Tempo (60–140 BPM)** to watch wrap-around from the last matra straight back to Sam.
- **Composition Tree (Theme → Variations):** Create root pieces (**Kayada**, **Peshkar**, **Rela**, **Tihai**, **Tukda**, **Mukda**) and attach child **Paltas** and **Tihais** directly under any piece without rewriting notes.
- **Bol Sequence Editor:** Cursor-based editing inside a composition with clickable bol chips, quick-bol pad, insert before/after, replace, delete, and live **Trie autocomplete** suggestions.
- **Undo / Redo:** Reverts and reapplies bol edits and added variations (also mapped to `Ctrl+Z` / `Ctrl+Y`). Discards redo history on any new edit without leaking memory.
- **Automatic Sam-Landing Validation:**
  - Checks cycle fit (`avartans`) for repeating pieces (`Kayada`, `Palta`, `Rela`, `Peshkar`).
  - Checks `3L + 2D` sam-landing for `Tihai` pieces across any taal, reporting exact landing matra and early/late offset when invalid.
- **Tihai Calculator:** Solves valid `(palla_length, gap)` pairs that land on Sam for a given taal, start matra, max avartans, and max gap.
- **Layakari Support:** Switch compositions between `1x` (Barabar), `2x` (Dugun), `3x` (Tigun), and `4x` (Chaugun) and update `start_matra`, `repeat_count`, and `gap_slots` live.
- **Fast Search & Autocomplete:**
  - Exact composition lookup by name via **Hash Table** (displays the exact bucket index).
  - Case-insensitive bol autocomplete and bol-prefix composition search via **Trie**.
- **Practice Priority Queue:** **Max-Heap** ranks compositions by neglect, difficulty, and rehearsal count; clicking **Practiced** updates the score and reorders the heap.
- **Stroke Density Range Query:** **Segment Tree** counts active (non-rest) strokes across any matra range `[L, R]` with a visual bar chart.
- **Persistence & Export:** Saves/loads `taals.txt`, `compositions.txt`, and `practice.txt`, and exports any composition with its vibhag grid and variations as a downloadable `.txt` file.
- **Live DS Stats Inspector:** Shows real-time node counts, Hash Table load factor & max chain length, Trie node count, Undo/Redo stack depths, and Heap size.

### Phase-by-Phase Progress

| Phase | Summary |
|---|---|
| **Planning** | Problem statement, DS plan, architecture, math formulas, roadmap, test/demo script, and seed data (`01_*.md`–`07_*.md`) |
| **Phase 0–1** | Build setup (`Makefile`), string helpers, seed `taals.txt`, and **Circular Linked List** (`TaalCycle`) converted cleanly to **C++17** |
| **Phase 2** | **Doubly Linked List** (`BolList`), **N-ary Composition Tree** (`CompTree`), and **Matra-Indexed Timeline** (`Timeline`) |
| **Phase 3** | Cycle-fit & `Tihai` sam-landing validator + `Tihai` calculator (8/8 tests passing across 4 taals) |
| **Phase 4** | **Hash Table** (`CompHashTable`), **Trie** (`BolTrie`), and **Two Stacks** (`UndoRedoStacks`) |
| **Phase 5** | **Binary Max-Heap** (`PracticeHeap`), file persistence (`storage.cpp`), and unified `AppManager` |
| **Phase 6** | Zero-dependency **WinSock2/POSIX HTTP server** (`http_server.cpp`) and initial Web GUI |
| **Phase 7A–7D** | Added `vilambit` variation per taal, `+ Define New Taal`, `.txt` export endpoint, live meta/layakari updates, **Segment Tree** (`SegTree`), visual tempo stepper, and redesigned warm Bhatkhande-inspired **Tabla Notebook GUI** |

---

## Data Structures Used

All core, custom, and optional data structures in `src/ds/` are **implemented manually from scratch in C++17** (no STL containers such as `std::list`, `std::stack`, `std::unordered_map`, or `std::priority_queue` inside `src/ds/`).

| Data Structure | File | Role in the Project | Key Complexity |
|---|---|---|---|
| **Circular Singly Linked List** | `src/ds/taal_cll.hpp/.cpp` | Represents a taal's cyclic matras (`last->next == sam`) with vibhag, marker, theka, and vilambit bol | Step/wrap: `O(1)`, Build: `O(N)` |
| **Doubly Linked List** | `src/ds/bol_dll.hpp/.cpp` | Stores bols/rests inside each composition with bidirectional cursor navigation | Cursor edit: `O(1)`, Index: `O(B)` |
| **Two LIFO Stacks** | `src/ds/action_stack.hpp/.cpp` | `undo_` and `redo_` command stacks for bol edits and attached variations | Push/Pop/Undo/Redo: `O(1)` |
| **Trie** | `src/ds/bol_trie.hpp/.cpp` | Case-insensitive bol autocomplete and bol-prefix composition lookup | Lookup: `O(L)` |
| **Hash Table (Separate Chaining)** | `src/ds/comp_hash.hpp/.cpp` | Case-insensitive `djb2` lookup by composition name across `101` prime buckets | Insert/Find/Delete: `O(1)` avg |
| **Binary Max-Heap** | `src/ds/practice_heap.hpp/.cpp` | Dynamic array-backed priority queue surfacing the most neglected composition | Peek: `O(1)`, Push/Pop: `O(log n)` |
| **N-ary Tree (Left-Child / Right-Sibling)** | `src/ds/comp_tree.hpp/.cpp` | Models `Composition -> Palta -> Tihai` hierarchy with arbitrary branching | Add child: `O(1)` tail walk / DFS: `O(V)` |
| **Matra-Indexed Timeline Grid** | `src/ds/timeline.hpp/.cpp` | Projects `BolList` onto `TaalCycle` matras & sub-beat slots for validation and layakari | Map/Render: `O(M · k)` |
| **Segment Tree** *(experiential)* | `src/ds/seg_tree.hpp/.cpp` | Counts active (non-rest) strokes in any matra range `[L, R]` | Build: `O(M)`, Query/Update: `O(log M)` |

*Legend: `N` = matras in taal, `B` = bols in phrase, `L` = prefix length, `n` = tracked compositions, `V` = tree nodes, `M` = total matras across avartans, `k` = sub-beat slots per matra.*

---

## Tech Stack

| Layer | Technology |
|---|---|
| **Core Language & DS** | C++17 (`g++ -std=c++17 -Wall -Wextra -Wpedantic -g`) |
| **Build System** | GNU Make (`mingw32-make` on Windows / MSYS2 UCRT64) |
| **Backend Server** | Built-in localhost HTTP server using **WinSock2** (`-lws2_32`, with POSIX socket fallback) — zero external dependencies |
| **Frontend GUI** | Vanilla **HTML5**, **CSS3** (warm parchment notebook theme, Georgia notation typography), and **JavaScript** (`fetch` API) |
| **Persistence** | Plain pipe-delimited text files in `data/` (`taals.txt`, `bols.txt`, `compositions.txt`, `practice.txt`) |
| **Export** | Downloadable `.txt` composition sheet with vibhag grid and variations |

---

## Workflow of the Project

### 1. System Architecture

```mermaid
flowchart TD
    UI["Web GUI (web/index.html, style.css, app.js)<br/>Taal Cards, Grid, Editor, Drawers"]
    HTTP["HTTP Server (src/ui/http_server.cpp)<br/>WinSock2 REST API + Static File Server"]
    APP["AppManager (src/app/manager.cpp)<br/>Coordinates edits, undo/redo, indexing & queries"]
    VAL["Domain Logic (src/core/validator.cpp)<br/>Cycle-fit, Tihai sam check & 3L+2D solver"]
    DS["Manual Data Structures (src/ds/)<br/>CLL, DLL, Stacks, Trie, HashTable, Heap, Tree, Timeline, SegTree"]
    IO["Storage (src/io/storage.cpp & data/*.txt)<br/>taals.txt, bols.txt, compositions.txt, practice.txt"]

    UI <-->|"HTTP / JSON"| HTTP
    HTTP --> APP
    APP --> VAL
    APP --> DS
    APP --> IO
    VAL --> DS
    IO --> DS
```

### 2. User Workflow (In the GUI)

```mermaid
flowchart TD
    HOME["1. Taals Home<br/>Choose Teentaal, Jhaptal, Ektaal, Rupak<br/>or click '+ Define New Taal'"]
    HUB["2. Selected Taal Hub<br/>Breadcrumb navigation & legend"]
    THEKA["3a. Main Theka<br/>Vibhag grid + Circular CLL ring<br/>Step Beat / Visual Tempo (BPM)"]
    VIL["3b. Vilambit Variation<br/>View & edit slow-tempo pattern"]
    COMP["3c. Compose<br/>Tabs: Kayada | Peshkar | Rela | Tihai"]
    WS["4. Composition Workspace<br/>Sam Validator, Layakari, Bol DLL Editor,<br/>Undo/Redo, Export .txt, Child Paltas & Tihais"]
    DRAW["Top-Bar Drawers (Any Screen)<br/>Search (Hash+Trie) | Practice (Heap)<br/>Tools (Tihai Calc + SegTree) | DS Stats"]

    HOME --> HUB
    HUB --> THEKA
    HUB --> VIL
    HUB --> COMP
    COMP --> WS
    HOME -.-> DRAW
    HUB -.-> DRAW
    WS -.-> DRAW
```

### 3. Startup & Request Lifecycle

1. **Startup:** `main.cpp` initializes `AppManager`, loads `data/taals.txt`, `data/compositions.txt`, `data/bols.txt`, and `data/practice.txt`, builds the **CLL**, **N-ary Tree**, **Hash Table**, **Trie**, and **Max-Heap**, then starts the HTTP server (default port `8080`, overridable via `--port`).
2. **State Sync:** The browser requests `GET /api/state`; the server serializes taals, composition trees, live validation results, timelines, practice rankings, and DS metrics as JSON.
3. **Mutations:** Every edit (bol insert/edit/delete, new composition/palta/tihai, undo/redo, layakari update, mark practiced, new taal) executes inside `AppManager`, updates affected indexes/heaps, re-validates Sam landing, and refreshes the UI.
4. **Save / Export:** Clicking **Save** persists all changes back to `data/*.txt`; clicking **Export .txt** downloads a formatted notation sheet.

---

## Project Structure

```text
dsa_pbl/
├── Makefile
├── data/
│   ├── taals.txt              # Taals: matras, vibhags, markers, theka & vilambit
│   ├── bols.txt               # Canonical bol dictionary for Trie autocomplete
│   ├── compositions.txt       # Seed composition tree (Kayada, Peshkar, Rela, Paltas, Tihais)
│   └── practice.txt           # Last-practiced day, count & difficulty
├── src/
│   ├── main.cpp               # Entry point (--check and --port flags)
│   ├── app/
│   │   └── manager.hpp/.cpp   # Central facade owning all data structures
│   ├── core/
│   │   ├── normalize.hpp/.cpp # String trim, lowercase, split helpers
│   │   └── validator.hpp/.cpp # Cycle-fit check, tihai validator & calculator
│   ├── ds/
│   │   ├── taal_cll.hpp/.cpp      # Circular Singly Linked List
│   │   ├── bol_dll.hpp/.cpp       # Doubly Linked List
│   │   ├── comp_tree.hpp/.cpp     # N-ary Tree (left-child / right-sibling)
│   │   ├── timeline.hpp/.cpp      # Matra-indexed sub-beat grid
│   │   ├── comp_hash.hpp/.cpp     # Separate-chaining Hash Table
│   │   ├── bol_trie.hpp/.cpp      # Trie (autocomplete + prefix search)
│   │   ├── action_stack.hpp/.cpp  # Two Stacks (undo / redo)
│   │   ├── practice_heap.hpp/.cpp # Binary Max-Heap
│   │   └── seg_tree.hpp/.cpp      # Segment Tree (range stroke queries)
│   ├── io/
│   │   └── storage.hpp/.cpp   # Plain-text load/save & export helpers
│   └── ui/
│       └── http_server.hpp/.cpp   # Local HTTP server & REST endpoints
├── web/
│   ├── index.html             # Tabla Notebook GUI layout
│   ├── style.css              # Warm parchment Bhatkhande-inspired theme
│   └── app.js                 # Navigation, live editor, drawers & visual tempo
└── 01_*.md .. 07_*.md         # Planning, DS specs, algorithms, tests, demo & seed docs
```

---

## How to Build & Run

```powershell
cd d:\vikas-data\Desktop\tabla\dsa_pbl

# Compile
mingw32-make

# Quick headless health check (verifies all data structures & SegTree)
mingw32-make check

# Run the GUI server on default port 8080
.\tabla_mgr.exe
# Open http://localhost:8080 in your browser

# Or run on a custom port (e.g. if 8080 is already in use)
.\tabla_mgr.exe --port 8081
# Open http://localhost:8081 in your browser
```

> If `tabla_mgr.exe` is locked by an already-running window, stop it with `Ctrl+C` (or run `.\tabla_mgr_new.exe --port 8081` if present).

---

## Key REST API Endpoints

| Method & Path | Purpose |
|---|---|
| `GET /api/state` | Full snapshot: taals, composition tree, validations, timelines, practice heap, DS stats |
| `GET /api/autocomplete?q=<prefix>` | Trie bol autocomplete & matching compositions |
| `GET /api/lookup?name=<title>` | Hash Table exact name lookup (returns bucket index) |
| `GET /api/tihai-calc?taal=&start=&avartans=&gap=&k=` | Solves valid `3L + 2D` tihais |
| `GET /api/range-query?comp_id=&l=&r=` | Segment Tree active-stroke count in matra range `[l, r]` |
| `GET /api/comp/export?id=<id>` | Downloads formatted `.txt` notation sheet |
| `POST /api/taal/create` / `/api/taal/vilambit` | Define new taal / update vilambit pattern |
| `POST /api/comp/create` / `/update` / `/delete` | Create piece or variation / update timing & layakari / delete subtree |
| `POST /api/bol/insert` / `/edit` / `/delete` | Doubly Linked List edits (recorded on undo stack) |
| `POST /api/undo` / `/api/redo` | Undo / redo last edit |
| `POST /api/practice/mark` | Marks composition practiced and reorders Max-Heap |
| `POST /api/save` | Persists taals, compositions, and practice log to `data/*.txt` |

---

## Supporting Documentation

| File | Description |
|---|---|
| [01_PROBLEM_STATEMENT.md](01_PROBLEM_STATEMENT.md) | Problem statement, gap analysis, objectives, scope, glossary, open questions |
| [02_DATA_STRUCTURES.md](02_DATA_STRUCTURES.md) | Detailed data structure designs, invariants, and complexity table |
| [03_ARCHITECTURE_AND_DESIGN.md](03_ARCHITECTURE_AND_DESIGN.md) | Layered design, C vs. C++ trade-offs, persistence formats |
| [04_ALGORITHMS_AND_VALIDATION.md](04_ALGORITHMS_AND_VALIDATION.md) | Cycle-fit & tihai math, layakari mapping, priority formula, SegTree |
| [05_IMPLEMENTATION_PLAN.md](05_IMPLEMENTATION_PLAN.md) | Phase-by-phase build roadmap and cut lines |
| [06_TEST_CASES_AND_DEMO.md](06_TEST_CASES_AND_DEMO.md) | Test matrix, live teacher demo script, CS233AI viva Q&A |
| [07_DATA_SEED.md](07_DATA_SEED.md) | Verified seed data and expected heap rankings |
