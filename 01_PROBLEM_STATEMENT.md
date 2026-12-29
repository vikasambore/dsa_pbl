# 01 — Problem Statement, Scope & Objectives

## 1. Problem Statement

Tabla students currently maintain compositions in static handwritten notebooks or generic word processors. These tools:

- cannot represent the **cyclic structure** of a taal,
- cannot **validate** whether a phrase fits the matra count and lands on **sam**,
- do not let students add **variations (paltas)** to a composition over time without rewriting or pasting extra pages, and
- fail to capture **timing, gaps, and practice history**, so nuances are forgotten when pieces are not practiced.

This project builds a **structure-aware Tabla Composition Manager** in C/C++ that applies appropriate data structures to store, modify, validate, search, and prioritize tabla compositions efficiently.

---

## 2. Why Existing Tools Fall Short

Generic text editors store flat sequences of characters and understand none of the rules of tabla notation. A composition lives inside a cyclic taal with a fixed number of matras and a *sam*. Variations branch off a base theme, and different sections can run at different tempos (*layakari*).

Existing tabla apps address parts of the problem:

| Tool | What It Offers (per public listings) | Gap Targeted by This Project |
|---|---|---|
| **Paltas (Tabla Journal)** | Stores taals and variations in Bhatkhande notation with a bol keyboard | No automatic sam-landing validation or layakari-aware sections highlighted in listings |
| **Tabla Notebook** | Bol keyboard, bol dictionary, PDF export | Focused on note entry/export rather than hierarchical composition trees or practice scheduling |
| **TaalMala / Rhythm with Tabla & Tanpura / SurTaal** | Practice accompaniment and rhythmic playback | Not structured composition notebooks with variation trees or undoable editing |

> *Disclaimer: This comparison is based on app store listings and developer pages reviewed during ideation, not hands-on testing.*

**Target Gap:** Combine a **cyclic taal model**, **composition tree** (theme → palta → tihai), **automatic sam-landing validation**, **fast prefix/name lookup**, and **neglect-based practice prioritization** — with **layakari-aware sections** as a stretch goal.

---

## 3. Objectives

1. **Faithful representation:** Model taals and compositions accurately, including cyclic wrap-around, vibhags, tali/khali markers, and *sam*.
2. **Dynamic editing:** Allow adding, editing, and deleting bols and variations (paltas) at any position and at any time, with undo/redo.
3. **Rule validation:** Verify that a composition fits its taal cycle and that a tihai lands on *sam*.
4. **Fast retrieval:** Retrieve compositions quickly by name, taal, or bol prefix (with autocomplete).
5. **Guided practice:** Surface the most neglected compositions first so students practice what they are most likely to forget.

---

## 4. Features & Scope

### Core Features (Must Demo)

1. **Define a taal** — name, matra count, vibhag sizes, sam position, tali/khali markers, and optional theka.
2. **Create a composition** — `kayada`, `rela`, `peshkar`, `tihai` (and basic `tukda`/`mukda`) made of bols.
3. **Edit bols and variations** — insert, edit, delete bols inside a phrase; attach paltas and tihais under a parent composition.
4. **Undo and redo** — revert and reapply bol/variation edits cleanly.
5. **Search & autocomplete** — lookup compositions by name or taal; prefix search / autocomplete over bols using a Trie.
6. **Validation** — check whether a composition fits the taal cycle (full avartan check) and whether a tihai lands on *sam* (accept valid, reject invalid with exact landing beat).
7. **Practice priority list** — track last-practiced timestamp/session count and return the most neglected composition first.

### Stretch Features (After Core Works)

- **Layakari:** per-section tempo multiplier (`barabar` 1x, `dugun` 2x, `tigun` 3x, `chaugun` 4x).
- **Tihai calculator:** given taal, start matra, and desired repetition count (3), solve valid `(palla_length, gap)` pairs that land on *sam*.
- **Text export:** export a composition tree formatted in beat/vibhag grid layout to a `.txt` file.
- **Experiential learning DS:** Segment Tree (or Skip List) for range queries such as total matras/bols between two markers.

### Explicitly Out of Scope

- Audio synthesis / playback / lehra metronome.
- GUI / mobile app interface (handled separately by the Flutter project in `../tabla_core/`).
- Cloud sync, user accounts, or external SQL databases (use lightweight local text files).

---

## 5. Domain Glossary (For Non-Tabla Evaluators)

| Term | Short Meaning |
|---|---|
| **Bol** | A tabla syllable (e.g., `Dha`, `Dhin`, `Na`, `Ta`, `Tin`, `Ge`, `Ke`, `Tirakita`) or a rest (`-` / `S`) |
| **Matra** | One beat in a rhythmic cycle; can hold 1 bol, a rest, or multiple subdivided bols |
| **Vibhag** | A grouping of matras within a taal (e.g., Teentaal has `4 + 4 + 4 + 4`) |
| **Taal** | A fixed-length cyclic rhythmic framework (e.g., Teentaal = 16 matras, Jhaptal = 10 matras) |
| **Theka** | The characteristic base bol pattern of a taal |
| **Sam** | Beat 1 — the focal point of the cycle where compositions and tihais must resolve |
| **Tali / Khali** | Clap (`tali`, marked `X`/`2`/`3`...) and wave (`khali`, marked `0`) indicators on vibhag starts |
| **Kayada / Rela / Peshkar** | Composition forms: theme-with-variations (`kayada`), fast flowing (`rela`), slow opening (`peshkar`) |
| **Palta** | A variation derived from a parent composition (usually a kayada or rela) |
| **Tihai** | A phrase (*palla*) played 3 times with equal gaps (*dam*), ending on *sam* |
| **Avartan** | One complete cycle of the taal (e.g., 16 matras in Teentaal) |
| **Layakari** | Speed multiplier relative to the base beat (`barabar` = 1x, `dugun` = 2x, `tigun` = 3x, `chaugun` = 4x) |

---

## 6. Open Questions

Resolve these with the CS233AI instructor before writing Phase 1 code:

1. **Implementation-heavy vs. Application-heavy?**
   - *Implementation-heavy:* Pure **C** (`gcc`, manual memory management, every data structure coded from scratch).
   - *Application-heavy:* **C++** (`g++`, clean classes/encapsulation, manual implementations for graded DS with optional `std::string`/`std::vector` for non-graded glue).
2. **Which data structures must be implemented strictly from scratch?**
   - Confirm whether standard library helpers (`std::stack`, `std::unordered_map`, `std::priority_queue`) are prohibited for the core structures. *(Default assumption in this plan: implement ALL 6 core + 2 custom structures from scratch.)*
3. **File persistence & demo expectations:**
   - Are `.txt`/`.csv` seed files loaded automatically at startup preferred so the demo skips slow typing?
4. **Experiential learning requirement:**
   - Is one out-of-syllabus structure (Segment Tree or Skip List) required for full marks, or optional?
5. **Solo vs. Team:**
   - Confirm module ownership splits if working in a team of 2–4 students.

