# 07 — Ready-to-Use Seed Data

Verified tabla seed data to drop straight into `data/*.txt` during Phase 1–5 so you never waste time inventing rhythmic examples while coding.

> [!NOTE]
> Traditional bol phrasing can vary slightly across gharanas. Before the final demo, double-check the thekas and kayada against your own class notes if desired — mathematically, every matra count and tihai below has been verified.

---

## 1. Taals (`data/taals.txt`)

| Taal | Matras (`N`) | Vibhags | Markers (at vibhag starts) | Theka (1 token = 1 matra at `k = 1`) |
|---|---:|---|---|---|
| **Teentaal** | 16 | `4,4,4,4` | `S` (1), `T2` (5), `K` (9), `T3` (13) | `Dha Dhin Dhin Dha \| Dha Dhin Dhin Dha \| Dha Tin Tin Ta \| Ta Dhin Dhin Dha` |
| **Jhaptal** | 10 | `2,3,2,3` | `S` (1), `T2` (3), `K` (6), `T3` (8) | `Dhi Na \| Dhi Dhi Na \| Ti Na \| Dhi Dhi Na` |
| **Ektaal** | 12 | `2,2,2,2,2,2` | `S` (1), `K` (3), `T2` (5), `K` (7), `T3` (9), `T4` (11) | `Dhin Dhin \| DhaGe Tirakita \| Tu Na \| Kat Ta \| DhaGe Tirakita \| Dhi Na` |
| **Rupak** | 7 | `3,2,2` | `S` (1, khali*), `T2` (4), `T3` (6) | `Tin Tin Na \| Dhi Na \| Dhi Na` |

*\*Note on Rupak:* Traditionally beat 1 is both *sam* and *khali* (`0`). Store `marker = MARK_SAM` with a note/flag or display `X/0` so the evaluator recognizes it.

### Copy-Paste `data/taals.txt`
```text
# name|total_matras|vibhag_sizes_csv|markers_csv|theka_csv
Teentaal|16|4,4,4,4|S,T2,K,T3|Dha,Dhin,Dhin,Dha,Dha,Dhin,Dhin,Dha,Dha,Tin,Tin,Ta,Ta,Dhin,Dhin,Dha
Jhaptal|10|2,3,2,3|S,T2,K,T3|Dhi,Na,Dhi,Dhi,Na,Ti,Na,Dhi,Dhi,Na
Ektaal|12|2,2,2,2,2,2|S,K,T2,K,T3,T4|Dhin,Dhin,DhaGe,Tirakita,Tu,Na,Kat,Ta,DhaGe,Tirakita,Dhi,Na
Rupak|7|3,2,2|S,T2,T3|Tin,Tin,Na,Dhi,Na,Dhi,Na
```

---

## 2. Bol Dictionary (`data/bols.txt`)

Designed to make Trie prefix demos clear (e.g., `"Dh"` → 5 matches, `"T"` → 7 matches, `"Ti"` → 3 matches):

```text
# One canonical bol per line (case-insensitive Trie matching)
-
Dha
DhaGe
Dhi
Dhin
DhinNa
Ga
Ge
Ghe
Ka
Kat
Ke
Na
Ne
Re
Ta
Te
Ti
Tin
Tirakita
Tu
Tun
```

---

## 3. Sample Compositions & Variation Tree (`data/compositions.txt`)

Every length below is verified at `layakari = 1` (1 bol token = 1 matra slot):

- **Node 1 — `Teentaal Kayada 1`** (`KAYADA`, Teentaal, start=1, 16 bols → **VALID**, 1 avartan):
  `Dha Dha Te Te | Dha Dha Tu Na | Ta Ta Te Te | Dha Dha Dhi Na`
- **Node 2 — `Palta 1`** (`PALTA`, child of Node 1, Teentaal, start=1, 16 bols → **VALID**, 1 avartan):
  `Dha Dha Te Te | Dha Dha Te Te | Ta Ta Te Te | Dha Dha Dhi Na`
- **Node 3 — `Closing Tihai Valid`** (`TIHAI`, child of Node 2, Teentaal, start=1, `R=3, D=1`, palla length `L=5`):
  Palla: `Dha Dhin Dha Ge Dha`  
  Check: `3*5 + 2*1 = 17` → final `Dha` strikes slot `(0 + 17 - 1) % 16 = 0` (**Matra 1 = Sam → VALID**).
- **Node 4 — `Closing Tihai Invalid`** (`TIHAI`, child of Node 2, Teentaal, start=1, `R=3, D=2`, palla length `L=5`):
  Palla: `Dha Dhin Dha Ge Dha`  
  Check: `3*5 + 2*2 = 19` → final `Dha` strikes slot `(0 + 19 - 1) % 16 = 2` (**Matra 3, +2 past Sam → INVALID**).
- **Node 5 — `Khali Bedam Tihai`** (`TIHAI`, child of Node 1, Teentaal, start=9, `R=3, D=0`, palla length `L=3`):
  Palla: `Dha Ge Dha`  
  Check: `start_slot = 8`, `3*3 + 0 = 9` → final `Dha` strikes slot `(8 + 9 - 1) % 16 = 0` (**Matra 1 = Sam → VALID**).
- **Node 6 — `Jhaptal Tihai`** (`TIHAI`, root, Jhaptal `N=10`, start=1, `R=3, D=1`, palla length `L=3`):
  Palla: `Dhi Na Dha`  
  Check: `3*3 + 2*1 = 11` → final `Dha` strikes slot `(0 + 11 - 1) % 10 = 0` (**Matra 1 = Sam → VALID**).

### Copy-Paste `data/compositions.txt`
```text
# schema_version=1
# node_id|parent_id|kind|title|taal|layakari|start_matra|repeat|gap_slots|bols_csv
1|-1|KAYADA|Teentaal Kayada 1|Teentaal|1|1|1|0|Dha,Dha,Te,Te,Dha,Dha,Tu,Na,Ta,Ta,Te,Te,Dha,Dha,Dhi,Na
2|1|PALTA|Palta 1|Teentaal|1|1|1|0|Dha,Dha,Te,Te,Dha,Dha,Te,Te,Ta,Ta,Te,Te,Dha,Dha,Dhi,Na
3|2|TIHAI|Closing Tihai Valid|Teentaal|1|1|3|1|Dha,Dhin,Dha,Ge,Dha
4|2|TIHAI|Closing Tihai Invalid|Teentaal|1|1|3|2|Dha,Dhin,Dha,Ge,Dha
5|1|TIHAI|Khali Bedam Tihai|Teentaal|1|9|3|0|Dha,Ge,Dha
6|-1|TIHAI|Jhaptal Tihai|Jhaptal|1|1|3|1|Dhi,Na,Dha
```

---

## 4. Sample Practice Log (`data/practice.txt`)

Assume `current_day = 15` during the demo so **Node 6 (`Jhaptal Tihai`)** immediately floats to the top of the Max-Heap as most neglected:

```text
# comp_id|last_practiced_day|practice_count|difficulty
1|14|6|2
2|10|3|3
3|12|2|2
5|8|1|3
6|1|1|4
```

**Expected Heap Ranking (with `current_day = 15`):**
Formula: `(days_since + 1) * (1 + 0.25 * diff) / (1 + 0.1 * count)`
1. `Jhaptal Tihai` (id 6): `(14+1) * 2.0 / 1.1 = 27.27` ← **top of heap**
2. `Khali Bedam Tihai` (id 5): `(7+1) * 1.75 / 1.1 = 12.73`
3. `Palta 1` (id 2): `(5+1) * 1.75 / 1.3 = 8.08`
4. `Closing Tihai Valid` (id 3): `(3+1) * 1.5 / 1.2 = 5.00`
5. `Teentaal Kayada 1` (id 1): `(1+1) * 1.5 / 1.6 = 1.88`
