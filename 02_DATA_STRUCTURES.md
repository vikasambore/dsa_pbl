# 02 — Data Structure Plan

This document specifies every data structure used in the Tabla Composition Manager, why it is the best fit, its complexity, C-style blueprints (easily wrapped in C++ classes), invariants, and fallback priorities.

---

## 1. Summary & Complexity Matrix

| # | Structure | Domain Role | Key Operations | Time | Space | Syllabus Status |
|---|---|---|---|---|---|---|
| 1 | **Circular Linked List** | Taal cycle (matras wrap to Sam) | Step next/wrap, get matra by index, build cycle | Step: O(1), Index: O(N) | O(N) | Core |
| 2 | **Doubly Linked List** | Bol sequence inside a phrase/composition | Insert/delete at cursor, move forward/back | Cursor edit: O(1), Search: O(B) | O(B) | Core |
| 3 | **Two Stacks** | Undo / Redo edit history | Push action, undo, redo, clear redo | O(1) | O(U) | Core |
| 4 | **Trie** | Bol dictionary autocomplete & prefix search | Insert bol, prefix match, collect suggestions | O(L) lookup, O(L + K) list | O(Σ·L) | Core |
| 5 | **Hash Table** | Composition library lookup by name (and taal tag index) | Insert, lookup by name, delete | O(1) avg, O(n) worst | O(n) | Core |
| 6 | **Binary Heap (Priority Queue)** | Practice priority (most neglected first) | Peek top, pop, insert, update score | Peek: O(1), Push/Pop: O(log n) | O(n) | Core |
| 7 | **N-ary Tree** | Composition tree (Kayada → Palta → Tihai) | Attach variation, delete subtree, DFS print | Attach: O(1), Print: O(V) | O(V) | Custom / Advanced |
| 8 | **Matra-Indexed Slot Grid** | Maps bols onto cycle slots (validation + layakari) | Map phrase, read matra/slot, validate | Map/Validate: O(M·k) | O(M·k) | Custom / Advanced |
| 9 | **Segment Tree** *(optional)* | Range queries over timeline (e.g., bol/matra count in `[l, r]`) | Build, range sum, point update | Build: O(M), Query/Update: O(log M) | O(M) | Experiential (extra) |

*Legend: `N` = matras in taal, `B` = bols in phrase, `U` = undo stack depth, `L` = prefix length, `K` = chars in matching suggestions, `n` = saved compositions, `V` = nodes in composition tree, `M` = matras in timeline, `k` = sub-beat slots per matra.*

> [!TIP]
> **If time is short (Keep 5 Core Rule):**
> Keep **(1) Circular Linked List**, **(2) Doubly Linked List**, **(3) Two Stacks**, **(4) Trie**, and **(5) Hash Table** (drop Heap temporarily and do a linear scan for practice priority if critically short on time — though a simple array-backed Max-Heap is only ~60 lines of C!). Always keep **Composition Tree (7)** if possible because it visually sells the demo.

---

## 2. Core Data Structures (Blueprints & Invariants)

### 2.1 Circular Linked List — Taal Cycle

- **Why:** A taal has no "end" — after matra `N`, the rhythm wraps directly back to matra `1` (*sam*). A circular singly linked list encodes wrap-around structurally instead of duplicating modulo checks in every loop.
- **Blueprint (C):**
  ```c
  typedef enum { MARK_NONE = 0, MARK_SAM, MARK_TALI, MARK_KHALI } BeatMarker;

  typedef struct TaalNode {
      int matra_no;              /* 1..total_matras */
      int vibhag_no;             /* 1..num_vibhags */
      BeatMarker marker;         /* SAM, TALI, KHALI, or NONE */
      int tali_no;               /* 1 for sam, 2/3/... for talis, 0 otherwise */
      char theka_bol[32];        /* e.g. "Dha", "Dhin", "Tin", "Ta" */
      struct TaalNode *next;     /* last->next == sam_head */
  } TaalNode;

  typedef struct Taal {
      char name[64];             /* e.g. "Teentaal" */
      int total_matras;          /* e.g. 16 (never hard-coded!) */
      int num_vibhags;
      int vibhag_sizes[16];      /* e.g. {4, 4, 4, 4} */
      TaalNode *sam;             /* entry point: matra 1 */
  } Taal;
  ```
- **Invariants:**
  - `sam != NULL` iff `total_matras > 0`.
  - Starting at `sam` and following `next` exactly `total_matras` times returns to `sam` (no broken links, no `NULL` tail).
  - Never traverse with `while (cur != NULL)`! Always use `do { ... cur = cur->next; } while (cur != sam);` or a bounded `for (int i = 0; i < total_matras; i++)`.
- **Deallocation rule:** Break the loop (`tail->next = NULL`) or loop exactly `total_matras` steps before calling `free()`.

---

### 2.2 Doubly Linked List — Bols Inside a Composition/Phrase

- **Why:** Students constantly insert a bol mid-phrase, fix a typo, delete a bol, and step left/right with a cursor. A DLL supports O(1) insert/delete around a cursor and natural bidirectional traversal.
- **Blueprint (C):**
  ```c
  typedef struct BolNode {
      char symbol[24];           /* e.g. "Dha", "Tirakita", "-" (rest) */
      int is_rest;               /* 1 if rest/avagraha/dam */
      int duration_slots;        /* in active grid resolution (default 1) */
      struct BolNode *prev;
      struct BolNode *next;
  } BolNode;

  typedef struct BolList {
      BolNode *head;
      BolNode *tail;
      BolNode *cursor;           /* optional current edit focus */
      int count;                 /* total BolNodes */
  } BolList;
  ```
- **Invariants:**
  - Empty list: `head == NULL && tail == NULL && cursor == NULL && count == 0`.
  - Single node: `head == tail`, `head->prev == NULL`, `tail->next == NULL`, `count == 1`.
  - For every adjacent pair `(a, b)`: `a->next == b` iff `b->prev == a`.
- **Operations:** `push_back`, `insert_before_cursor`, `insert_after_cursor`, `delete_at_cursor`, `edit_at_cursor`, `move_cursor_left`, `move_cursor_right`, `clone_list` (handy for Undo/Redo and deriving a Palta from a Kayada).

---

### 2.3 Two Stacks — Undo / Redo

- **Why:** Most-recent-first editing history is strictly LIFO. Two stacks (`undo_stack` and `redo_stack`) give O(1) undo and redo.
- **Command-record approach (preferred over full tree copies):**
  ```c
  typedef enum {
      ACT_INSERT_BOL,
      ACT_DELETE_BOL,
      ACT_EDIT_BOL,
      ACT_ADD_VARIATION
  } ActionType;

  typedef struct EditAction {
      ActionType type;
      int node_id;               /* target composition tree node */
      int position;              /* 0-based bol index */
      char old_symbol[24];
      char new_symbol[24];
      int old_duration;
      int new_duration;
      /* For ACT_ADD_VARIATION: store child_id / detached pointer if undone */
      void *detached_node;
  } EditAction;

  typedef struct ActionStack {
      EditAction items[256];     /* or dynamically resized array / linked stack */
      int top;                   /* -1 when empty */
  } ActionStack;
  ```
- **Rules / Edge cases:**
  - **On any new user edit:** push action onto `undo_stack` AND **clear `redo_stack`** (freeing any `detached_node` owned by discarded redo entries!).
  - **On Undo:** pop from `undo_stack`, apply inverse edit, push onto `redo_stack`.
  - **On Redo:** pop from `redo_stack`, reapply edit, push back onto `undo_stack`.
  - Avoid dangling `BolNode*` pointers inside `EditAction`: store `(node_id, position)` indices rather than raw node pointers (raw pointers become invalid once deleted!).

---

### 2.4 Trie — Bol Autocomplete & Prefix Search

- **Why:** Prefix lookup depends only on the query length `L`, not on the number of stored bols or composition names. Supports interactive autocomplete while typing `"Dh"` → `Dha, Dhi, Dhin, DhaGe, DhaTirakita` and prefix search across compositions.
- **Character set choice:** Use **printable ASCII / case-folded alphabet** (e.g., 26 letters `a-z` + space/`-` = 28 children, or dynamic child list/array of size 27) and normalize input to lowercase for matching while storing the canonical display string (e.g., `"Tirakita"`) at terminal nodes.
- **Blueprint (C):**
  ```c
  #define TRIE_ALPHA 27  /* 0..25 = 'a'..'z', 26 = '-' (rest/separator) */

  typedef struct TrieNode {
      struct TrieNode *children[TRIE_ALPHA];
      int is_end;
      char canonical[32];        /* original casing, e.g. "Dhin" */
      int comp_ids[16];          /* optional: IDs of compositions starting with prefix */
      int comp_count;
  } TrieNode;
  ```
- **Note:** Using a second Trie (or reusing the same Trie struct) for **bol-prefix composition search** maps a normalized prefix of bols (e.g., `"dhadhin"`) directly to matching composition IDs. Keep the Trie cleanly separated from raw display strings (store original `"Dha"` in `canonical`).

---

### 2.5 Hash Table — Composition Library Lookup by Name

- **Why:** Instant average O(1) retrieval of a composition by its exact name (and optional secondary hash table keyed by taal name pointing to a list of composition IDs).
- **Recommended implementation:** **Separate chaining** with a prime bucket count (e.g., `TABLE_SIZE = 101`) and **djb2** hash function (case-insensitive normalized key). Separate chaining is much simpler to delete from than open addressing (no tombstones!).
- **Blueprint (C):**
  ```c
  typedef struct HashEntry {
      char key[64];              /* normalized lowercase composition name */
      int comp_id;
      void *comp_ptr;            /* points to root CompNode* */
      struct HashEntry *next;
  } HashEntry;

  typedef struct HashTable {
      int size;                  /* prime, e.g. 101 */
      HashEntry **buckets;
      int count;
  } HashTable;
  ```
- **Collision strategy:** Separate chaining handles collisions deterministically and lets you report load factor & collision count during the viva!
- **Update rule:** When renaming or deleting a composition, remember to remove the old key from the Hash Table before inserting the new one (or removing the entry).

---

### 2.6 Binary Heap (Priority Queue) — Practice Priority

- **Why:** Always surfaces the most neglected composition in O(1) peek and O(log n) pop/re-insert.
- **Type:** **Max-Heap** keyed on `priority_score` (higher score = more neglected / practice sooner).
- **Blueprint (C):**
  ```c
  typedef struct PracticeItem {
      int comp_id;
      char name[64];
      long last_practiced_day;   /* epoch day or logical session counter */
      int practice_count;
      int difficulty;            /* 1 (easy) .. 5 (hard) */
      double priority_score;     /* recomputed on load / practice / time tick */
  } PracticeItem;

  typedef struct MaxHeap {
      PracticeItem *data;
      int size;
      int capacity;
  } MaxHeap;
  ```
- **Score formula** (see [04_ALGORITHMS_AND_VALIDATION.md](file:///d:/vikas-data/Desktop/tabla/dsa_pbl/04_ALGORITHMS_AND_VALIDATION.md#practice-priority-scoring)):
  `priority = days_since_practice * (1.0 + 0.25 * difficulty) / (1.0 + 0.1 * practice_count)`
- **Updating an item when practiced:** Update `last_practiced_day`, increment `practice_count`, recompute `priority_score`, and call `sift_down` (or `heapify` / index-map update). For small libraries (< 500 pieces), updating by linear scan + `sift_up`/`sift_down` is simple and bug-free; maintain a `pos_in_heap` map if you want strict O(log n) decrease-key.

---

## 3. Advanced / Custom Data Structures

### 3.1 N-ary Composition Tree (Kayada → Palta → Tihai)

- **Why:** Tabla compositions grow hierarchically. A `kayada` is the root; each `palta` is a child; a `tihai` can hang off a `palta` or directly off the root. Adding a new variation never requires copying or rewriting prior pages.
- **Representation:** **First-child / next-sibling** (left-child right-sibling) binary representation — clean, zero fixed limit on number of variations, textbook-friendly in C!
  ```c
  typedef enum {
      NODE_PESHKAR,
      NODE_KAYADA,
      NODE_RELA,
      NODE_TUKDA,
      NODE_MUKDA,
      NODE_PALTA,
      NODE_TIHAI
  } CompKind;

  typedef struct CompNode {
      int id;
      char title[64];
      CompKind kind;
      char taal_name[64];
      int layakari;              /* 1=barabar, 2=dugun, 3=tigun, 4=chaugun */
      int start_matra;           /* 1-indexed start beat (usually 1) */
      int repeat_count;          /* 1 normally, 3 for tihai */
      int gap_slots;             /* dam between tihai repetitions */
      BolList bols;              /* Doubly Linked List of bols */
      struct CompNode *parent;
      struct CompNode *first_child;
      struct CompNode *next_sibling;
  } CompNode;
  ```
- **Why evaluators like this:** Demonstrating both **left-child/right-sibling N-ary tree** and **DFS indented printing** (`Kayada` → `  ├─ Palta 1` → `  │    └─ Tihai 1`) looks great in a terminal demo.

### 3.2 Matra-Indexed Timeline (Sub-Beat Grid)

- **Why:** A linked list of bols knows *order*, while the timeline knows *time position inside the taal cycle*. Mapping a composition onto `(matra, sub-beat)` slots enables:
  - exact **sam-landing validation** at any resolution,
  - **layakari** (e.g., `dugun` fits 2 bols per matra slot; `chaugun` fits 4 bols per matra slot), and
  - pretty **vibhag-aligned grid display** (`| Dha Dhin Dhin Dha | ... |`).
- **Blueprint:**
  ```c
  typedef struct SubBeatSlot {
      int matra_no;              /* 1..N */
      int sub_index;             /* 0..slots_per_matra - 1 */
      char symbol[24];           /* bol text or "-" */
      int is_rest;
      BeatMarker marker;         /* copied from taal node at sub_index == 0 */
  } SubBeatSlot;

  typedef struct Timeline {
      int total_matras;          /* N */
      int slots_per_matra;       /* k (e.g. 1, 2, 3, or 4) */
      int avartans;              /* number of cycles spanned */
      int total_slots;           /* N * k * avartans */
      SubBeatSlot *slots;
  } Timeline;
  ```

---

## 4. Optional Experiential Learning Structure

Only start **after** all core demo scenarios pass:

- **Option A — Segment Tree (Recommended):** Built over the matras of a composition (or a multi-section timeline). Supports O(log M) range queries:
  - *"How many total bols / non-rest strokes occur between matra `l` and matra `r`?"*
  - *"What is the total effective matra duration of sections `[i, j]`?"*
  - Supports O(log M) point updates whenever a bol is edited.
- **Option B — Skip List:** Sorted index of compositions by `(taal, name)` or `practice_score` for O(log n) search/insert without balanced-tree rotations.

---

## 5. Cross-Cutting Memory & Safety Rules

1. **Single ownership:** Every dynamically allocated node has one clear owner (e.g., `CompNode` owns its `BolList` and children; `HashTable` only holds *non-owning* pointers to root `CompNode*`s).
2. **Paired lifecycle functions:** Write `*_create` and `*_free` for every structure on day one.
3. **Zero leaks target:** Verify with `valgrind --leak-check=full` (Linux/WSL) or `-fsanitize=address,undefined` (GCC/Clang).
4. **No fixed 16-matra assumptions:** Every function takes `Taal *t` and reads `t->total_matras`.

