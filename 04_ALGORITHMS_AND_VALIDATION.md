# 04 — Core Algorithms & Tabla Validation Math

This document gives the exact, bug-free math and pseudocode for every core algorithm so there are no off-by-one bugs during implementation or the live demo.

---

## 1. Two Distinct Conventions (Avoid Off-By-One Bugs!)

In tabla, **repeating compositions** and **cadential tihais** resolve slightly differently:

| Composition Type | Meaning of "Fits / Lands on Sam" | Formula (`N` = matras in taal, `k` = slots/matra) |
|---|---|---|
| **Kayada / Palta / Rela / Peshkar** (cyclic theme) | Occupies an exact integer number of cycles (`avartans`) so the *next* phrase begins cleanly on Sam (matra 1). | `total_slots % (N * k) == 0` *(and if starting at slot `s`, `(s + total_slots) % (N * k) == 0`)* |
| **Tihai** (3 repetitions + 2 equal gaps) | The **final stroke (`Dha*`)** of the 3rd repetition strikes **on Sam** (matra 1 of the next cycle). | `((start_slot + total_slots - last_bol_slots) % (N * k)) == 0` |

> [!IMPORTANT]
> Make this distinction explicit in the validator output and during the viva! It shows genuine domain understanding and eliminates the #1 bug in rhythmic validation code.

---

## 2. Full-Cycle Fit Validation (Kayada / Palta / Rela / Peshkar)

```c
// Returns 1 if phrase fills an exact number of cycles (ending right before Sam),
// 0 otherwise. Also outputs avartans and remainder slots.
int validate_cycle_fit(const Taal *taal, const CompNode *node,
                       int slots_per_matra, int *out_total_slots,
                       int *out_remainder_slots, int *out_avartans) {
    int cycle_slots = taal->total_matras * slots_per_matra;
    int start_slot  = (node->start_matra - 1) * slots_per_matra;
    int total_slots = sum_bol_durations(&node->bols);   // traverses DLL once: O(B)

    int end_slot = (start_slot + total_slots) % cycle_slots;
    *out_total_slots     = total_slots;
    *out_remainder_slots = end_slot;
    *out_avartans        = (total_slots + cycle_slots - 1) / cycle_slots;

    return (total_slots > 0 && end_slot == 0);
}
```

**Example (Teentaal, `N = 16, k = 1, start = 1`):**
- Phrase of `16` matras → `end_slot = 0` → **VALID** (1 avartan, wraps back to Sam).
- Phrase of `32` matras → `end_slot = 0` → **VALID** (2 avartans).
- Phrase of `15` matras → `end_slot = 15` → **INVALID** (short by 1 matra; stops on matra 15 instead of filling matra 16).

---

## 3. Tihai Validation Algorithm (Lands on Sam)

A tihai repeats one phrase (*palla*) **3 times** with **2 equal gaps** (*dam*).

- Let `L` = sum of `duration_slots` across all `BolNode`s in the palla DLL.
- Let `D` = `gap_slots` (`0` for a *bedam* tihai, `> 0` for a *damdar* tihai).
- Let `R` = `repeat_count` (normally `3`).
- Let `last_bol_slots` = `tail->duration_slots` (typically `1` slot at `k = 1`, i.e., the closing `Dha`).
- `total_slots = R * L + (R - 1) * D`
- `sam_strike_offset = total_slots - last_bol_slots`
- `landing_slot = (start_slot + sam_strike_offset) % cycle_slots`
- `lands_on_sam = (landing_slot == 0)`

### Reporting Human-Readable Error When Invalid

When `landing_slot != 0`:
- `landing_matra = (landing_slot / slots_per_matra) + 1` (1-indexed!)
- `landing_sub = landing_slot % slots_per_matra`
- `delta_early = (cycle_slots - landing_slot)` (if smaller, phrase stops `delta_early` slots **before** Sam)
- `delta_late = landing_slot` (phrase overshoots Sam by `delta_late` slots)

Print the closer adjustment: e.g., *"INVALID: Final Dha lands on matra 3 (2 matras past Sam)."*

### Worked Verification Examples

1. **Teentaal (`N=16, k=1, start=1`), Damdar Tihai `L=5, D=1, last=1`:**
   - `total = 3*5 + 2*1 = 17`
   - `landing_slot = (0 + 17 - 1) % 16 = 0` → **VALID (Matra 1 = Sam)**
   - Trace: Rep1 `1..5`, Gap1 `6`, Rep2 `7..11`, Gap2 `12`, Rep3 `13..17` (`Dha*` strikes beat 17 = Sam!).
2. **Teentaal (`N=16, k=1, start=1`), Invalid Tihai `L=5, D=2, last=1`:**
   - `total = 3*5 + 2*2 = 19`
   - `landing_slot = (0 + 19 - 1) % 16 = 2` → **INVALID (Lands on matra 3, +2 matras past Sam)**
3. **Teentaal (`N=16, k=1, start=9` [khali]), Bedam Tihai `L=3, D=0, last=1`:**
   - `start_slot = 8`, `total = 3*3 + 0 = 9`
   - `landing_slot = (8 + 9 - 1) % 16 = 0` → **VALID (Matra 1 = Sam)**
4. **Jhaptal (`N=10, k=1, start=1`), Damdar Tihai `L=3, D=1, last=1`:**
   - `total = 3*3 + 2*1 = 11`
   - `landing_slot = (0 + 11 - 1) % 10 = 0` → **VALID (Matra 1 = Sam)**
5. **Rupak (`N=7, k=1, start=1`), Damdar Tihai `L=2, D=1, last=1`:**
   - `total = 3*2 + 2*1 = 8`
   - `landing_slot = (0 + 8 - 1) % 7 = 0` → **VALID (Matra 1 = Sam)**

---

## 4. Tihai Calculator (Stretch Goal)

Given `(taal, start_matra, max_avartans, max_gap, last_bol_slots=1, slots_per_matra=1)`:

```text
cycle_slots = taal.total_matras * slots_per_matra
start_slot  = (start_matra - 1) * slots_per_matra
for a = 1 to max_avartans:
    target = a * cycle_slots - start_slot + last_bol_slots
    // Need: 3 * L + 2 * D == target   with L >= 1, D >= 0
    for D = 0 to max_gap:
        rem = target - 2 * D
        if rem > 0 and rem % 3 == 0:
            L = rem / 3
            output (avartans=a, palla_slots=L, gap_slots=D)
```

**Time complexity:** O(max_avartans × max_gap) — instant!  
**Demo payoff:** For Teentaal (`N=16, start=1, avartans=1, last=1`), `target = 17`. Checking `D = 0..4` immediately prints: `(L=5, D=1)`, `(L=3, D=4)`.

---

## 5. Matra-Indexed Timeline & Layakari Mapping

When mapping a `CompNode`'s `BolList` onto the taal's **Circular Linked List** and **Timeline**:

- Active grid resolution `k = node->layakari` (1 = barabar, 2 = dugun, 3 = tigun, 4 = chaugun).
- Number of slots per cycle = `N * k`.
- Calculate total raw slot count `T` from the DLL.
- Number of avartans needed = `ceil((start_slot + T) / (N * k))`.
- Walk the taal's **Circular LL** starting at `sam`, advancing to `node->start_matra`, and emit `k` `SubBeatSlot` entries per matra node:
  - Fill consecutive slots with each `BolNode->symbol` for `duration_slots` slots.
  - Mark trailing unused slots in the final cycle as empty/rest (`-`).
  - Copy `BeatMarker` (`SAM`, `TALI`, `KHALI`) from the `TaalNode` onto `sub_index == 0` so grid printing automatically displays `X`, `2`, `0`, `3` above the right beats.

**Effective matra duration:** `effective_matras = (double)total_slots / (double)k`.  
*Example:* 16 bols played at `dugun (k=2)` fit into `8` matras (half of Teentaal).

---

## 6. Undo / Redo Mechanics

```text
execute_edit(action):
    apply(action)
    push(undo_stack, action)
    clear(redo_stack)           // free any detached_node inside discarded actions!

undo():
    if is_empty(undo_stack): return ERROR_EMPTY
    a = pop(undo_stack)
    apply_inverse(a)
    push(redo_stack, a)

redo():
    if is_empty(redo_stack): return ERROR_EMPTY
    a = pop(redo_stack)
    apply(a)
    push(undo_stack, a)
```

| Action Type | `apply(a)` | `apply_inverse(a)` |
|---|---|---|
| `ACT_INSERT_BOL` | Insert `new_symbol` at `position` | Delete bol at `position` |
| `ACT_DELETE_BOL` | Delete bol at `position` | Insert `old_symbol` at `position` |
| `ACT_EDIT_BOL` | Set bol at `position` to `new_symbol` | Restore `old_symbol` at `position` |
| `ACT_ADD_VARIATION` | Attach `detached_node` as child of `node_id` | Detach node from parent (do **not** free; store in `detached_node`) |

*Memory rule:* A `detached_node` is freed **only** when `redo_stack` is cleared (by a new edit or on program exit), never immediately during `undo()`.

---

## 7. Practice Priority Scoring (Heap Key)

Each composition tracks:
- `last_practiced_day`: logical session day integer (e.g., increments per session or uses `time(NULL) / 86400`).
- `practice_count`: total completed practice sessions.
- `difficulty`: `1` (easy) to `5` (challenging).

```text
days_since = max(0, current_day - item.last_practiced_day)
priority_score = (days_since + 1.0) * (1.0 + 0.25 * item.difficulty) / (1.0 + 0.1 * item.practice_count)
```

- Higher score = **more neglected / harder / less rehearsed** → sits at top of the **Max-Heap**.
- Marking a piece practiced sets `last_practiced_day = current_day`, increments `practice_count`, recomputes `priority_score`, and restores the heap invariant (`sift_down`).

---

## 8. Optional Experiential Learning: Segment Tree

If you add a **Segment Tree** after core features pass:

- Leaf `i` (`0 <= i < M`) represents matra `i+1` and stores `bol_count[i]` (number of non-rest bols playing inside that matra).
- Internal node stores `left + right`.
- **Query `range_sum(l, r)`:** O(log M) — returns total active bols between matra `l` and matra `r`.
- **Update `point_update(matra_idx, new_val)`:** O(log M) — updates when a bol is inserted, deleted, or toggled to a rest.
- **Why useful:** Instantly answers *"how dense is vibhag 2 vs vibhag 4?"* without rescanning the linked list.

