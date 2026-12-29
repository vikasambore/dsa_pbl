const $ = (id) => document.getElementById(id);

let state = null;
let view = "home";          // home | taal | workspace
let activeTaalName = null;
let activeMode = "theka";   // theka | vilambit | compose
let activeFormKind = "KAYADA";
let selectedId = null;
let cursorPos = 0;
let highlightedBeat = 0;
let pulseTimer = null;
let toastTimer = null;

const QUICK_BOLS = ["Dha", "Dhin", "Dhi", "Tin", "Ta", "Na", "Ge", "Ke", "Te", "Tirakita", "-"];

function showToast(msg) {
  const t = $("toast");
  t.textContent = msg;
  t.classList.remove("hidden");
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => t.classList.add("hidden"), 2600);
}

async function apiPost(url, data = {}) {
  const res = await fetch(url, {
    method: "POST",
    headers: { "Content-Type": "application/x-www-form-urlencoded" },
    body: new URLSearchParams(data).toString(),
  });
  return res.json();
}

function findNode(nodes, id) {
  for (const n of nodes || []) {
    if (n.id === id) return n;
    const hit = findNode(n.children, id);
    if (hit) return hit;
  }
  return null;
}

function countCompsForTaal(taalName) {
  let total = 0;
  const walk = (nodes) => {
    for (const n of nodes || []) {
      if (n.taal === taalName) total++;
      walk(n.children);
    }
  };
  walk(state.tree);
  return total;
}

function getTaal(name) {
  return state.taals.find((t) => t.name === name) || state.taals[0];
}

async function loadState() {
  const res = await fetch("/api/state");
  state = await res.json();
  if (selectedId && !findNode(state.tree, selectedId)) {
    selectedId = null;
    if (view === "workspace") view = activeTaalName ? "taal" : "home";
  }
  if (activeTaalName && !state.taals.some((t) => t.name === activeTaalName)) {
    activeTaalName = null;
    view = "home";
  }
  render();
}

function render() {
  if (!state) return;
  const s = state.stats;
  $("undoBadge").textContent = s.undo_depth;
  $("redoBadge").textContent = s.redo_depth;
  $("practiceCount").textContent = s.heap_size;
  $("dayLabel").textContent = state.current_day;

  populateTaalSelects();
  renderBreadcrumb();

  $("view-home").classList.toggle("hidden", view !== "home");
  $("view-taal").classList.toggle("hidden", view !== "taal");
  $("view-workspace").classList.toggle("hidden", view !== "workspace");

  if (view === "home") renderHome();
  else if (view === "taal") renderTaalHub();
  else if (view === "workspace") renderWorkspace();

  renderPractice();
  renderStats();
}

function stopPulse() {
  if (pulseTimer) {
    clearInterval(pulseTimer);
    pulseTimer = null;
  }
  const btn = $("autoPulseBtn");
  if (btn) btn.textContent = "Play Visual Tempo";
}

function renderBreadcrumb() {
  const bc = $("breadcrumb");
  bc.innerHTML = "";
  const addCrumb = (label, fn) => {
    const el = document.createElement("span");
    el.textContent = label;
    if (fn) {
      el.className = "crumb";
      el.onclick = fn;
    }
    bc.appendChild(el);
  };
  const sep = () => {
    const s = document.createElement("span");
    s.textContent = "/";
    bc.appendChild(s);
  };

  if (view === "home") return;
  addCrumb("Taals", () => { view = "home"; render(); });
  if (activeTaalName) {
    sep();
    addCrumb(activeTaalName, view === "taal" ? null : () => { view = "taal"; activeMode = "compose"; render(); });
  }
  if (view === "workspace") {
    const node = findNode(state.tree, selectedId);
    if (node) {
      sep();
      addCrumb(node.title, null);
    }
  }
}

/* ---------- VIEW 1: HOME ---------- */
function renderHome() {
  const grid = $("taalGrid");
  grid.innerHTML = "";

  for (const t of state.taals) {
    const card = document.createElement("button");
    card.className = "taal-card";
    const preview = t.beats.slice(0, Math.min(8, t.beats.length)).map((b) => b.bol).join(" ") +
      (t.beats.length > 8 ? " …" : "");
    const pieces = countCompsForTaal(t.name);
    card.innerHTML = `
      <div class="taal-card-top">
        <h3>${t.name}</h3>
        <span class="matra-badge">${t.total_matras} matras</span>
      </div>
      <div class="vibhag-sig">${t.vibhags.join(" · ")}</div>
      <div class="theka-preview">${preview}</div>
      <div class="taal-card-foot">${pieces} saved ${pieces === 1 ? "composition" : "compositions"}</div>
    `;
    card.onclick = () => {
      activeTaalName = t.name;
      activeMode = "theka";
      highlightedBeat = 0;
      view = "taal";
      render();
    };
    grid.appendChild(card);
  }

  const add = document.createElement("button");
  add.className = "taal-card add-card";
  add.innerHTML = `<div class="plus-circle">+</div><strong>Define New Taal</strong><span class="muted">Custom matras, vibhags &amp; theka</span>`;
  add.onclick = () => $("taalModal").classList.remove("hidden");
  grid.appendChild(add);
}

/* ---------- VIEW 2: TAAL HUB ---------- */
function renderTaalHub() {
  const taal = getTaal(activeTaalName);
  if (!taal) return;
  activeTaalName = taal.name;

  $("hubTaalName").textContent = taal.name;
  $("hubTaalMeta").textContent = `${taal.total_matras} matras · Vibhags ${taal.vibhags.join(" + ")}`;

  document.querySelectorAll(".mode-card").forEach((c) => {
    c.classList.toggle("active", c.dataset.mode === activeMode);
  });
  $("panel-theka").classList.toggle("hidden", activeMode !== "theka");
  $("panel-vilambit").classList.toggle("hidden", activeMode !== "vilambit");
  $("panel-compose").classList.toggle("hidden", activeMode !== "compose");

  if (activeMode !== "theka") stopPulse();
  if (activeMode === "theka") {
    renderTaalBeatGrid($("thekaGrid"), taal, false);
    renderCycleRing(taal);
  } else if (activeMode === "vilambit") {
    renderTaalBeatGrid($("vilambitGrid"), taal, true);
    $("vilInput").value = taal.beats.map((b) => b.vilambit).join(",");
  } else {
    renderComposeList(taal);
  }
}

function renderTaalBeatGrid(container, taal, useVilambit) {
  container.innerHTML = "";
  const scroll = document.createElement("div");
  scroll.className = "grid-scroll";
  const grid = document.createElement("div");
  grid.className = "beat-grid";

  let group = null;
  for (const b of taal.beats) {
    if (b.is_vibhag || !group) {
      group = document.createElement("div");
      group.className = "vibhag-group";
      grid.appendChild(group);
    }
    const sym = useVilambit ? b.vilambit : b.bol;
    const cell = document.createElement("div");
    let cls = "beat-cell";
    if (b.marker === "X" || b.marker === "X/0") cls += " sam";
    else if (b.marker === "0") cls += " khali";
    else if (b.marker !== ".") cls += " tali";
    if (sym === "-") cls += " rest";
    cell.className = cls;
    cell.innerHTML = `
      <span class="beat-no">${b.matra}</span>
      <span class="beat-mark">${b.marker === "." ? "" : b.marker}</span>
      <span class="beat-sym">${sym}</span>
    `;
    group.appendChild(cell);
  }
  scroll.appendChild(grid);
  container.appendChild(scroll);
}

function renderCycleRing(taal) {
  const ring = $("cycleRing");
  ring.innerHTML = "";
  const cx = 134, cy = 134, r = 104;

  taal.beats.forEach((b, idx) => {
    const angle = (idx / taal.total_matras) * Math.PI * 2 - Math.PI / 2;
    const el = document.createElement("button");
    let cls = "ring-node";
    if (b.marker === "X" || b.marker === "X/0") cls += " sam";
    else if (b.marker === "0") cls += " khali";
    else if (b.marker !== ".") cls += " tali";
    if (idx === highlightedBeat) cls += " highlight";
    el.className = cls;
    el.style.left = `${cx + r * Math.cos(angle)}px`;
    el.style.top = `${cy + r * Math.sin(angle)}px`;
    el.innerHTML = `<strong>${b.matra}</strong><span>${b.bol.slice(0, 4)}</span>`;
    el.onclick = () => {
      highlightedBeat = idx;
      renderCycleRing(taal);
    };
    ring.appendChild(el);
  });

  const center = document.createElement("div");
  center.className = "ring-center";
  center.innerHTML = `<strong>${taal.name}</strong><span>${taal.total_matras} beats → Sam</span>`;
  ring.appendChild(center);

  const cur = taal.beats[highlightedBeat] || taal.beats[0];
  $("cycleNote").textContent =
    `Click any beat or step next to trace the Circular Linked List. Beat ${taal.total_matras} wraps directly back to Beat 1 (Sam).`;
  const steps = [];
  for (let i = 0; i < 4; i++) {
    const nb = taal.beats[(highlightedBeat + i) % taal.total_matras];
    steps.push(`${nb.matra}(${nb.bol})${nb.matra === 1 ? " [Sam]" : ""}`);
  }
  $("wrapTrace").textContent = `From Beat ${cur.matra}: ${steps.join(" → ")}`;
  document.querySelectorAll("#thekaGrid .beat-cell").forEach((cell, i) => {
    cell.classList.toggle("active-beat", i === highlightedBeat);
  });
}

function renderComposeList(taal) {
  document.querySelectorAll(".form-tab").forEach((t) => {
    t.classList.toggle("active", t.dataset.kind === activeFormKind);
  });
  const nice = activeFormKind.charAt(0) + activeFormKind.slice(1).toLowerCase();
  $("newInFormBtn").textContent = `+ New ${nice}`;

  const matches = [];
  const collect = (nodes) => {
    for (const n of nodes || []) {
      if (n.taal === taal.name && n.kind === activeFormKind) matches.push(n);
      collect(n.children);
    }
  };
  collect(state.tree);

  const list = $("composeList");
  list.innerHTML = "";
  if (matches.length === 0) {
    list.innerHTML = `<p class="muted">No ${nice.toLowerCase()}s in ${taal.name} yet. Click <strong>+ New ${nice}</strong> to compose one.</p>`;
    return;
  }

  for (const n of matches) {
    list.appendChild(makeCompCard(n));
  }
}

function makeCompCard(n) {
  const card = document.createElement("div");
  card.className = "comp-card";
  const ok = n.validation && n.validation.valid;
  const bolPreview = n.bols.map((b) => b.symbol).join(" ");
  const childCount = (n.children || []).length;
  card.innerHTML = `
    <div class="comp-card-head">
      <strong>${n.title}</strong>
      <span class="status-pill ${ok ? "ok" : "err"}">${ok ? "Sam OK" : "Check"}</span>
    </div>
    <div class="comp-card-bols">${bolPreview || "(empty)"}</div>
    <div class="comp-card-foot">${n.kind} · Start ${n.start_matra} · ${n.layakari}x${childCount ? ` · ${childCount} variation(s)` : ""}</div>
  `;
  card.onclick = () => openWorkspace(n.id);
  return card;
}

function openWorkspace(id) {
  const node = findNode(state.tree, id);
  if (!node) return;
  selectedId = id;
  activeTaalName = node.taal;
  cursorPos = 0;
  view = "workspace";
  render();
}

/* ---------- VIEW 3: WORKSPACE ---------- */
function renderWorkspace() {
  const node = findNode(state.tree, selectedId);
  if (!node) return;

  $("wsTitle").textContent = node.title;
  $("wsKind").textContent = node.kind;
  $("wsMeta").textContent = `${node.taal} · ${node.bols.length} bols · Layakari ${node.layakari}x` +
    (node.kind === "TIHAI" ? ` · Repeat ${node.repeat_count}, Gap ${node.gap_slots}` : "");

  const banner = $("wsValidation");
  const ok = node.validation && node.validation.valid;
  banner.className = "validation-banner " + (ok ? "ok" : "err");
  banner.textContent = (ok ? "✓ " : "✗ ") + (node.validation?.message || "");

  $("metaStart").value = node.start_matra;
  $("metaLayakari").value = node.layakari;
  $("metaRepeat").value = node.repeat_count;
  $("metaGap").value = node.gap_slots;
  const isTihai = node.kind === "TIHAI";
  $("metaRepeatWrap").classList.toggle("hidden", !isTihai);
  $("metaGapWrap").classList.toggle("hidden", !isTihai);

  renderTimelineGrid($("wsTimeline"), node.timeline);
  renderBolStrip(node);

  const kids = $("wsChildren");
  kids.innerHTML = "";
  if (!node.children || node.children.length === 0) {
    kids.innerHTML = `<p class="muted">No paltas or tihais attached yet. Add one directly to grow this composition tree.</p>`;
  } else {
    for (const c of node.children) kids.appendChild(makeCompCard(c));
  }
}

function renderTimelineGrid(container, tl) {
  container.innerHTML = "";
  if (!tl || !tl.slots) return;
  const cycleSlots = tl.total_matras * tl.slots_per_matra;

  for (let a = 0; a < tl.avartans; a++) {
    const label = document.createElement("div");
    label.className = "avartan-label";
    label.textContent = `Avartan ${a + 1}`;
    container.appendChild(label);

    const scroll = document.createElement("div");
    scroll.className = "grid-scroll";
    const grid = document.createElement("div");
    grid.className = "beat-grid";

    let group = null;
    for (let i = 0; i < cycleSlots; i++) {
      const sl = tl.slots[a * cycleSlots + i];
      if (sl.is_vibhag || !group) {
        group = document.createElement("div");
        group.className = "vibhag-group";
        grid.appendChild(group);
      }
      const cell = document.createElement("div");
      let cls = "beat-cell";
      if (sl.mark === "X" || sl.mark === "X/0") cls += " sam";
      else if (sl.mark === "0") cls += " khali";
      else if (sl.mark !== ".") cls += " tali";
      if (sl.rest) cls += " rest";
      cell.className = cls;
      cell.innerHTML = `
        <span class="beat-no">${sl.sub === 0 ? sl.m : ""}</span>
        <span class="beat-mark">${sl.mark === "." ? "" : sl.mark}</span>
        <span class="beat-sym">${sl.sym}</span>
      `;
      group.appendChild(cell);
    }
    scroll.appendChild(grid);
    container.appendChild(scroll);
  }
}

function renderBolStrip(node) {
  const strip = $("wsBolStrip");
  strip.innerHTML = "";
  if (node.bols.length === 0) {
    cursorPos = 0;
    strip.innerHTML = `<span class="muted">No bols yet — tap a bol below to begin.</span>`;
    return;
  }
  if (cursorPos >= node.bols.length) cursorPos = node.bols.length - 1;
  if (cursorPos < 0) cursorPos = 0;

  node.bols.forEach((b, idx) => {
    const el = document.createElement("button");
    el.className = "bol-node" + (idx === cursorPos ? " selected" : "");
    el.innerHTML = `<span class="idx">#${idx + 1}</span><span class="sym">${b.symbol}</span>`;
    el.onclick = () => {
      cursorPos = idx;
      $("bolInput").value = b.symbol;
      renderBolStrip(node);
    };
    strip.appendChild(el);
  });
  $("bolInput").value = node.bols[cursorPos].symbol;
}

/* ---------- DRAWERS ---------- */
function openDrawer(name) {
  const titles = {
    search: "Search (Hash Table & Trie)",
    practice: "Practice Queue (Max-Heap)",
    tools: "Analyze & Calculate",
    stats: "Data Structure Inspector",
  };
  $("drawerTitle").textContent = titles[name] || "Tools";
  document.querySelectorAll(".drawer-panel").forEach((p) => p.classList.add("hidden"));
  $(`drawer-${name}`).classList.remove("hidden");
  $("drawerBackdrop").classList.remove("hidden");
}

function renderPractice() {
  const list = $("practiceList");
  list.innerHTML = "";
  for (const item of state.practice) {
    const row = document.createElement("div");
    row.className = "practice-row";
    row.innerHTML = `
      <div>
        <div class="practice-name">${item.name}</div>
        <div class="practice-meta">Day ${item.last_day} · ${item.count}x · Diff ${item.difficulty}</div>
      </div>
      <div>
        <div class="score-val">${item.score.toFixed(2)}</div>
        <button class="btn small" style="margin-top:4px;">Practiced</button>
      </div>
    `;
    row.querySelector(".practice-name").onclick = () => {
      $("drawerBackdrop").classList.add("hidden");
      openWorkspace(item.comp_id);
    };
    row.querySelector("button").onclick = async () => {
      await apiPost("/api/practice/mark", { comp_id: item.comp_id });
      showToast(`Marked "${item.name}" practiced`);
      await loadState();
    };
    list.appendChild(row);
  }
}

function renderStats() {
  const s = state.stats;
  $("statsTable").innerHTML = `
    <tr><td>Taals (Circular LL)</td><td>${s.taal_count}</td></tr>
    <tr><td>Composition Nodes (N-ary Tree)</td><td>${s.tree_nodes}</td></tr>
    <tr><td>Hash Table Entries</td><td>${s.hash_count} / ${s.hash_buckets}</td></tr>
    <tr><td>Hash Load Factor</td><td>${s.hash_load.toFixed(3)}</td></tr>
    <tr><td>Hash Max Chain Length</td><td>${s.hash_max_chain}</td></tr>
    <tr><td>Trie Nodes</td><td>${s.trie_nodes}</td></tr>
    <tr><td>Undo / Redo Stacks</td><td>${s.undo_depth} / ${s.redo_depth}</td></tr>
    <tr><td>Practice Max-Heap</td><td>${s.heap_size}</td></tr>
  `;
}

function populateTaalSelects() {
  for (const sel of [$("calcTaal"), $("formTaal")]) {
    const prev = sel.value;
    sel.innerHTML = state.taals.map((t) => `<option value="${t.name}">${t.name} (${t.total_matras})</option>`).join("");
    if (prev && state.taals.some((t) => t.name === prev)) sel.value = prev;
  }
}

async function runTrie(prefix, targetChips, targetComps, fillInput) {
  const res = await fetch(`/api/autocomplete?q=${encodeURIComponent(prefix)}`);
  const data = await res.json();
  targetChips.innerHTML = "";
  for (const bol of data.bols) {
    const chip = document.createElement("button");
    chip.type = "button";
    chip.className = "chip";
    chip.textContent = bol;
    chip.onclick = () => { if (fillInput) fillInput.value = bol; };
    targetChips.appendChild(chip);
  }
  if (targetComps) {
    targetComps.innerHTML = data.comps.length
      ? "Matching pieces: "
      : (prefix ? "No compositions start with that prefix." : "");
    for (const c of data.comps) {
      const link = document.createElement("span");
      link.className = "trie-link";
      link.textContent = c.title;
      link.onclick = () => {
        $("drawerBackdrop").classList.add("hidden");
        openWorkspace(c.id);
      };
      targetComps.appendChild(link);
    }
  }
}

/* ---------- EVENT WIRING ---------- */
$("homeLink").onclick = () => { stopPulse(); view = "home"; render(); };

$("stepBeatBtn").onclick = () => {
  const taal = getTaal(activeTaalName);
  if (!taal) return;
  highlightedBeat = (highlightedBeat + 1) % taal.total_matras;
  renderCycleRing(taal);
};

$("autoPulseBtn").onclick = () => {
  if (pulseTimer) {
    stopPulse();
    return;
  }
  const bpm = parseInt($("bpmSelect").value, 10) || 80;
  const ms = Math.round(60000 / bpm);
  $("autoPulseBtn").textContent = "Stop";
  pulseTimer = setInterval(() => {
    const taal = getTaal(activeTaalName);
    if (!taal || view !== "taal" || activeMode !== "theka") {
      stopPulse();
      return;
    }
    highlightedBeat = (highlightedBeat + 1) % taal.total_matras;
    renderCycleRing(taal);
  }, ms);
};

$("bpmSelect").onchange = () => {
  if (pulseTimer) {
    stopPulse();
    $("autoPulseBtn").click();
  }
};

document.addEventListener("keydown", (e) => {
  if (e.target.tagName === "INPUT" || e.target.tagName === "SELECT" || e.target.tagName === "TEXTAREA") return;
  if (e.ctrlKey && e.key.toLowerCase() === "z") {
    e.preventDefault();
    $("undoBtn").click();
  } else if (e.ctrlKey && e.key.toLowerCase() === "y") {
    e.preventDefault();
    $("redoBtn").click();
  }
});

document.querySelectorAll("[data-drawer]").forEach((btn) => {
  btn.onclick = () => openDrawer(btn.dataset.drawer);
});
$("drawerCloseBtn").onclick = () => $("drawerBackdrop").classList.add("hidden");
$("drawerBackdrop").onclick = (e) => {
  if (e.target === $("drawerBackdrop")) $("drawerBackdrop").classList.add("hidden");
};

document.querySelectorAll(".mode-card").forEach((card) => {
  card.onclick = () => { activeMode = card.dataset.mode; renderTaalHub(); };
});

document.querySelectorAll(".form-tab").forEach((tab) => {
  tab.onclick = () => { activeFormKind = tab.dataset.kind; renderComposeList(getTaal(activeTaalName)); };
});

$("toggleVilEditBtn").onclick = () => $("vilEditor").classList.toggle("hidden");
$("cancelVilBtn").onclick = () => $("vilEditor").classList.add("hidden");
$("saveVilBtn").onclick = async () => {
  const res = await apiPost("/api/taal/vilambit", {
    name: activeTaalName,
    vilambit: $("vilInput").value.trim(),
  });
  if (!res.ok) { showToast(res.error); return; }
  $("vilEditor").classList.add("hidden");
  showToast(`Updated vilambit variation for ${activeTaalName}`);
  await loadState();
};

function openCompModal({ kind, parentId }) {
  const nice = kind.charAt(0) + kind.slice(1).toLowerCase();
  $("compModalTitle").textContent = parentId > 0 ? `Add ${nice}` : `New ${nice}`;
  $("formParentId").value = parentId;
  $("formKind").value = kind;
  if (activeTaalName) $("formTaal").value = activeTaalName;
  $("formRepeat").value = kind === "TIHAI" ? 3 : 1;
  $("formGap").value = kind === "TIHAI" ? 1 : 0;
  $("formTitle").value = "";
  $("formBols").value = kind === "TIHAI"
    ? "Dha,Dhin,Dha,Ge,Dha"
    : "Dha,Dha,Te,Te,Dha,Dha,Tu,Na,Ta,Ta,Te,Te,Dha,Dha,Dhi,Na";
  $("compModal").classList.remove("hidden");
}

$("newInFormBtn").onclick = () => openCompModal({ kind: activeFormKind, parentId: -1 });
$("addPaltaBtn").onclick = () => openCompModal({ kind: "PALTA", parentId: selectedId || -1 });
$("addTihaiBtn").onclick = () => openCompModal({ kind: "TIHAI", parentId: selectedId || -1 });
$("compModalClose").onclick = () => $("compModal").classList.add("hidden");
$("taalModalClose").onclick = () => $("taalModal").classList.add("hidden");

$("compForm").onsubmit = async (e) => {
  e.preventDefault();
  const payload = {
    title: $("formTitle").value.trim(),
    kind: $("formKind").value,
    taal: $("formTaal").value,
    start: $("formStart").value,
    layakari: $("formLayakari").value,
    repeat: $("formRepeat").value,
    gap: $("formGap").value,
    difficulty: $("formDiff").value,
    bols: $("formBols").value.trim(),
    parent_id: $("formParentId").value,
  };
  const res = await apiPost("/api/comp/create", payload);
  if (!res.ok) { showToast(res.error); return; }
  $("compModal").classList.add("hidden");
  showToast(`Created "${payload.title}"`);
  await loadState();
  openWorkspace(res.id);
};

$("taalForm").onsubmit = async (e) => {
  e.preventDefault();
  const payload = {
    name: $("tName").value.trim(),
    total: $("tTotal").value,
    vibhags: $("tVibhags").value.trim(),
    markers: $("tMarkers").value.trim(),
    theka: $("tTheka").value.trim(),
    vilambit: $("tVilambit").value.trim(),
  };
  const res = await apiPost("/api/taal/create", payload);
  if (!res.ok) { showToast(res.error); return; }
  $("taalModal").classList.add("hidden");
  activeTaalName = res.name;
  activeMode = "theka";
  view = "taal";
  showToast(`Added taal "${res.name}"`);
  await loadState();
};

$("applyMetaBtn").onclick = async () => {
  if (!selectedId) return;
  const res = await apiPost("/api/comp/update", {
    comp_id: selectedId,
    start: $("metaStart").value,
    layakari: $("metaLayakari").value,
    repeat: $("metaRepeat").value,
    gap: $("metaGap").value,
  });
  showToast(res.ok ? "Updated timing & re-validated" : res.error);
  await loadState();
};

$("exportBtn").onclick = () => {
  if (!selectedId) return;
  window.location.href = `/api/comp/export?id=${selectedId}`;
  showToast("Exported composition .txt");
};

$("deleteCompBtn").onclick = async () => {
  const node = findNode(state.tree, selectedId);
  if (!node || !confirm(`Delete "${node.title}" and its variations?`)) return;
  await apiPost("/api/comp/delete", { comp_id: node.id });
  showToast(`Deleted "${node.title}"`);
  selectedId = null;
  view = "taal";
  activeMode = "compose";
  await loadState();
};

/* Bol DLL Controls */
QUICK_BOLS.forEach((bol) => {
  const chip = document.createElement("button");
  chip.type = "button";
  chip.className = "chip";
  chip.textContent = bol;
  chip.onclick = () => { $("bolInput").value = bol; };
  $("quickPad").appendChild(chip);
});

$("bolInput").oninput = (e) => runTrie(e.target.value, $("editorSuggestions"), null, $("bolInput"));
$("trieInput").oninput = (e) => runTrie(e.target.value, $("trieBols"), $("trieComps"), $("bolInput"));

$("cursorLeftBtn").onclick = () => {
  const node = findNode(state.tree, selectedId);
  if (!node || cursorPos <= 0) return;
  cursorPos--;
  renderBolStrip(node);
};
$("cursorRightBtn").onclick = () => {
  const node = findNode(state.tree, selectedId);
  if (!node || cursorPos >= node.bols.length - 1) return;
  cursorPos++;
  renderBolStrip(node);
};
$("insertBeforeBtn").onclick = async () => {
  const sym = $("bolInput").value.trim();
  if (!selectedId || !sym) return;
  await apiPost("/api/bol/insert", { comp_id: selectedId, pos: cursorPos, symbol: sym, dur: 1 });
  showToast(`Inserted "${sym}"`);
  await loadState();
};
$("insertAfterBtn").onclick = async () => {
  const sym = $("bolInput").value.trim();
  if (!selectedId || !sym) return;
  const node = findNode(state.tree, selectedId);
  const pos = node && node.bols.length > 0 ? cursorPos + 1 : 0;
  await apiPost("/api/bol/insert", { comp_id: selectedId, pos, symbol: sym, dur: 1 });
  cursorPos = pos;
  showToast(`Inserted "${sym}"`);
  await loadState();
};
$("editBolBtn").onclick = async () => {
  const sym = $("bolInput").value.trim();
  if (!selectedId || !sym) return;
  await apiPost("/api/bol/edit", { comp_id: selectedId, pos: cursorPos, symbol: sym });
  showToast(`Replaced with "${sym}"`);
  await loadState();
};
$("deleteBolBtn").onclick = async () => {
  if (!selectedId) return;
  await apiPost("/api/bol/delete", { comp_id: selectedId, pos: cursorPos });
  showToast("Deleted bol");
  await loadState();
};

$("undoBtn").onclick = async () => {
  const res = await apiPost("/api/undo");
  showToast(res.ok ? "Undid last edit" : res.error);
  await loadState();
};
$("redoBtn").onclick = async () => {
  const res = await apiPost("/api/redo");
  showToast(res.ok ? "Redid edit" : res.error);
  await loadState();
};
$("saveBtn").onclick = async () => {
  const res = await apiPost("/api/save");
  showToast(res.ok ? "Saved taals, compositions & practice log" : res.error);
};

$("hashBtn").onclick = async () => {
  const name = $("hashInput").value.trim();
  if (!name) return;
  const res = await fetch(`/api/lookup?name=${encodeURIComponent(name)}`);
  const data = await res.json();
  const msg = $("hashResult");
  if (data.found) {
    msg.className = "lookup-msg ok";
    msg.textContent = `Found "${data.title}" in bucket ${data.bucket} — opening…`;
    setTimeout(() => {
      $("drawerBackdrop").classList.add("hidden");
      openWorkspace(data.id);
    }, 350);
  } else {
    msg.className = "lookup-msg err";
    msg.textContent = `Not found (checked bucket ${data.bucket})`;
  }
};

$("calcBtn").onclick = async () => {
  const params = new URLSearchParams({
    taal: $("calcTaal").value,
    start: $("calcStart").value,
    avartans: $("calcAvartans").value,
    gap: $("calcGap").value,
    k: 1,
  });
  const data = await (await fetch(`/api/tihai-calc?${params}`)).json();
  $("calcResults").innerHTML = data.options.length
    ? data.options.map((o) =>
        `<div class="calc-opt"><strong>${o.avartans} avartan(s):</strong> palla = <strong>${o.palla}</strong>, gap = <strong>${o.gap}</strong> matras</div>`
      ).join("")
    : `<div class="calc-opt">No integer solutions in that range.</div>`;
};

$("rqBtn").onclick = async () => {
  const compId = selectedId || (state.tree[0] && state.tree[0].id);
  if (!compId) return;
  const l = $("rqL").value, r = $("rqR").value;
  const data = await (await fetch(`/api/range-query?comp_id=${compId}&l=${l}&r=${r}`)).json();
  if (!data.ok) {
    $("rqResult").textContent = data.error;
    return;
  }
  const maxV = Math.max(1, ...data.per_matra);
  const bars = data.per_matra.map((v, i) => {
    const m = i + 1;
    const h = Math.max(12, Math.round((v / maxV) * 100));
    const inRange = m >= data.l && m <= data.r;
    return `<div class="rq-bar ${inRange ? "in-range" : ""}" style="height:${h}%" title="Matra ${m}: ${v} stroke(s)"></div>`;
  }).join("");
  $("rqResult").innerHTML =
    `<div>Active strokes in matras <strong>${data.l}–${data.r}</strong>: <strong>${data.sum}</strong> (of ${data.total_matras} matras)</div><div class="rq-bars">${bars}</div>`;
};

loadState();
