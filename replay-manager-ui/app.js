const state = {
  replays: [],
  activeIndex: -1,
  zoom: 2,
  search: ""
};

const el = {
  fileInput: document.getElementById("fileInput"),
  loadSampleBtn: document.getElementById("loadSampleBtn"),
  replayList: document.getElementById("replayList"),
  dropZone: document.getElementById("dropZone"),
  levelTitle: document.getElementById("levelTitle"),
  metaBadges: document.getElementById("metaBadges"),
  statInputs: document.getElementById("statInputs"),
  statDuration: document.getElementById("statDuration"),
  statMaxCps: document.getElementById("statMaxCps"),
  statTps: document.getElementById("statTps"),
  zoomRange: document.getElementById("zoomRange"),
  zoomLabel: document.getElementById("zoomLabel"),
  timelineCanvas: document.getElementById("timelineCanvas"),
  searchTickInput: document.getElementById("searchTickInput"),
  inputTableBody: document.getElementById("inputTableBody"),
  shiftTicksBtn: document.getElementById("shiftTicksBtn"),
  exportBtn: document.getElementById("exportBtn"),
  copyPathBtn: document.getElementById("copyPathBtn"),
  geodePathText: document.getElementById("geodePathText"),
  toast: document.getElementById("toast")
};

function showToast(msg) {
  el.toast.textContent = msg;
  el.toast.classList.add("show");
  setTimeout(() => el.toast.classList.remove("show"), 2200);
}

function getActiveReplay() {
  if (state.activeIndex < 0 || state.activeIndex >= state.replays.length) return null;
  return state.replays[state.activeIndex];
}

function buttonName(btn) {
  if (btn === 1) return "Jump";
  if (btn === 2) return "Left";
  if (btn === 3) return "Right";
  return `Btn(${btn})`;
}

function computeMaxCps(inputs, tps) {
  const downs = inputs.filter(i => i.down).map(i => i.tick).sort((a, b) => a - b);
  let maxCps = 0;
  let left = 0;
  for (let right = 0; right < downs.length; right++) {
    while (downs[right] - downs[left] > tps) {
      left++;
    }
    maxCps = Math.max(maxCps, right - left + 1);
  }
  return maxCps;
}

function renderSidebar() {
  if (state.replays.length === 0) {
    el.replayList.innerHTML = `<div class="empty-hint">왼쪽 버튼이나 드래그 앤 드롭으로<br/><code>.gdrep.json</code> 파일을 열어주세요.</div>`;
    return;
  }

  el.replayList.innerHTML = "";
  state.replays.forEach((item, idx) => {
    const div = document.createElement("div");
    div.className = `replay-item ${idx === state.activeIndex ? "active" : ""}`;
    div.innerHTML = `
      <div class="replay-item-title">${item.data.levelName || item.filename}</div>
      <div class="replay-item-sub">
        <span>${item.data.inputs.length} inputs</span>
        <span>${((item.data.durationTicks || 0) / (item.data.tps || 240)).toFixed(1)}s</span>
      </div>
    `;
    div.onclick = () => {
      state.activeIndex = idx;
      renderAll();
    };
    el.replayList.appendChild(div);
  });
}

function renderHeaderAndStats(entry) {
  if (!entry) {
    el.levelTitle.textContent = "리플레이를 선택하세요";
    el.metaBadges.innerHTML = `<span class="badge">대기 중</span>`;
    el.statInputs.textContent = "0";
    el.statDuration.textContent = "0.00s";
    el.statMaxCps.textContent = "0";
    el.statTps.textContent = "240";
    el.shiftTicksBtn.disabled = true;
    el.exportBtn.disabled = true;
    return;
  }

  const d = entry.data;
  const tps = d.tps || 240;
  const durationSec = (d.durationTicks || (d.inputs.at(-1)?.tick ?? 0)) / tps;

  el.levelTitle.textContent = d.levelName || entry.filename;
  el.metaBadges.innerHTML = `
    <span class="badge">ID: ${d.levelId ?? 0}</span>
    <span class="badge">작성자: ${d.author || "Player"}</span>
    <span class="badge">파일: ${entry.filename}</span>
  `;

  el.statInputs.textContent = String(d.inputs.length);
  el.statDuration.textContent = `${durationSec.toFixed(2)}s`;
  el.statMaxCps.textContent = String(computeMaxCps(d.inputs, tps));
  el.statTps.textContent = String(tps);

  el.shiftTicksBtn.disabled = false;
  el.exportBtn.disabled = false;
}

function renderTimeline(entry) {
  const canvas = el.timelineCanvas;
  const ctx = canvas.getContext("2d");

  if (!entry) {
    canvas.width = canvas.parentElement.clientWidth || 800;
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    return;
  }

  const d = entry.data;
  const tps = d.tps || 240;
  const maxTick = Math.max(d.durationTicks || 0, d.inputs.at(-1)?.tick || 240, 240);
  const pxPerTick = 0.25 * state.zoom;
  const minWidth = canvas.parentElement.clientWidth || 800;
  canvas.width = Math.max(minWidth, Math.ceil(maxTick * pxPerTick) + 80);

  const w = canvas.width;
  const h = canvas.height;
  ctx.clearRect(0, 0, w, h);

  // Grid lines every 1 second
  ctx.strokeStyle = "#1c2539";
  ctx.fillStyle = "#6e7c9c";
  ctx.font = "11px sans-serif";
  for (let tick = 0; tick <= maxTick; tick += tps) {
    const x = 30 + tick * pxPerTick;
    ctx.beginPath();
    ctx.moveTo(x, 0);
    ctx.lineTo(x, h);
    ctx.stroke();
    ctx.fillText(`${(tick / tps).toFixed(0)}s`, x + 4, 14);
  }

  // Player Y trajectory if x/y present
  const pts = d.inputs.filter(i => typeof i.y === "number" && i.y !== 0);
  if (pts.length > 1) {
    const ys = pts.map(p => p.y);
    const minY = Math.min(...ys);
    const maxY = Math.max(...ys, minY + 1);
    ctx.strokeStyle = "#fbbf24";
    ctx.lineWidth = 1.8;
    ctx.beginPath();
    pts.forEach((p, idx) => {
      const x = 30 + p.tick * pxPerTick;
      const normY = (p.y - minY) / (maxY - minY);
      const y = h - 30 - normY * 70;
      if (idx === 0) ctx.moveTo(x, y);
      else ctx.lineTo(x, y);
    });
    ctx.stroke();
  }

  // Draw hold intervals for P1 and P2
  const drawPlayerTrack = (isP1, yBase, color) => {
    let downTick = null;
    ctx.fillStyle = color;
    for (const ev of d.inputs) {
      if (ev.player1 !== isP1) continue;
      if (ev.down && downTick === null) {
        downTick = ev.tick;
      } else if (!ev.down && downTick !== null) {
        const x1 = 30 + downTick * pxPerTick;
        const x2 = 30 + ev.tick * pxPerTick;
        ctx.fillRect(x1, yBase, Math.max(4, x2 - x1), 22);
        downTick = null;
      }
    }
    if (downTick !== null) {
      const x1 = 30 + downTick * pxPerTick;
      ctx.fillRect(x1, yBase, 8, 22);
    }
  };

  drawPlayerTrack(true, 36, "#38bdf8");
  drawPlayerTrack(false, 70, "#f472b6");
}

function renderTable(entry) {
  if (!entry) {
    el.inputTableBody.innerHTML = `<tr><td colspan="8" class="empty-cell">리플레이 데이터를 불러오면 상세 입력 목록이 표시됩니다.</td></tr>`;
    return;
  }

  const d = entry.data;
  const tps = d.tps || 240;
  const q = state.search.trim().toLowerCase();

  const rows = [];
  d.inputs.forEach((ev, idx) => {
    const btnStr = buttonName(ev.button);
    const matchStr = `${ev.tick} ${btnStr} ${ev.down ? "down press" : "up release"} ${ev.player1 ? "p1" : "p2"}`.toLowerCase();
    if (q && !matchStr.includes(q)) return;
    rows.push({ ev, idx, btnStr });
  });

  if (rows.length === 0) {
    el.inputTableBody.innerHTML = `<tr><td colspan="8" class="empty-cell">조건에 맞는 입력이 없습니다.</td></tr>`;
    return;
  }

  el.inputTableBody.innerHTML = "";
  rows.slice(0, 500).forEach(({ ev, idx, btnStr }) => {
    const tr = document.createElement("tr");
    tr.innerHTML = `
      <td>${idx + 1}</td>
      <td>${ev.tick}</td>
      <td>${(ev.tick / tps).toFixed(3)}s</td>
      <td><span class="${ev.down ? "pill-down" : "pill-up"}">${ev.down ? "▼ Press" : "▲ Release"}</span></td>
      <td>${btnStr}</td>
      <td>${ev.player1 ? "P1" : "P2"}</td>
      <td>(${(ev.x ?? 0).toFixed(1)}, ${(ev.y ?? 0).toFixed(1)})</td>
      <td><button class="btn-danger-sm" data-idx="${idx}">삭제</button></td>
    `;
    tr.querySelector("button").onclick = () => {
      d.inputs.splice(idx, 1);
      renderAll();
      showToast("입력 이벤트를 삭제했습니다.");
    };
    el.inputTableBody.appendChild(tr);
  });
}

function renderAll() {
  const entry = getActiveReplay();
  renderSidebar();
  renderHeaderAndStats(entry);
  renderTimeline(entry);
  renderTable(entry);
}

async function handleFiles(files) {
  for (const file of files) {
    try {
      const text = await file.text();
      const parsed = JSON.parse(text);
      if (!Array.isArray(parsed.inputs)) {
        throw new Error("inputs 배열이 없습니다.");
      }
      state.replays.unshift({
        filename: file.name,
        data: parsed
      });
      state.activeIndex = 0;
    } catch (err) {
      showToast(`파일 오류 (${file.name}): ${err.message}`);
    }
  }
  renderAll();
}

el.fileInput.addEventListener("change", (e) => {
  if (e.target.files.length) handleFiles(e.target.files);
});

el.dropZone.addEventListener("dragover", (e) => {
  e.preventDefault();
  el.dropZone.classList.add("drag-over");
});

el.dropZone.addEventListener("dragleave", () => {
  el.dropZone.classList.remove("drag-over");
});

el.dropZone.addEventListener("drop", (e) => {
  e.preventDefault();
  el.dropZone.classList.remove("drag-over");
  if (e.dataTransfer.files.length) handleFiles(e.dataTransfer.files);
});

el.zoomRange.addEventListener("input", (e) => {
  state.zoom = parseFloat(e.target.value);
  el.zoomLabel.textContent = `${state.zoom.toFixed(1)}x`;
  renderTimeline(getActiveReplay());
});

el.searchTickInput.addEventListener("input", (e) => {
  state.search = e.target.value;
  renderTable(getActiveReplay());
});

el.shiftTicksBtn.addEventListener("click", () => {
  const entry = getActiveReplay();
  if (!entry) return;
  const raw = prompt("모든 입력의 틱을 얼마나 이동할까요? (예: +10 또는 -5)", "0");
  if (raw === null) return;
  const delta = parseInt(raw, 10);
  if (Number.isNaN(delta)) {
    showToast("올바른 정수를 입력해 주세요.");
    return;
  }
  entry.data.inputs.forEach(ev => {
    ev.tick = Math.max(0, ev.tick + delta);
  });
  renderAll();
  showToast(`모든 입력을 ${delta >= 0 ? "+" : ""}${delta} 틱 이동했습니다.`);
});

el.exportBtn.addEventListener("click", () => {
  const entry = getActiveReplay();
  if (!entry) return;
  const blob = new Blob([JSON.stringify(entry.data, null, 2)], { type: "application/json" });
  const url = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = url;
  a.download = entry.filename.endsWith(".gdrep.json") ? entry.filename : `${entry.filename}.gdrep.json`;
  a.click();
  URL.revokeObjectURL(url);
  showToast("리플레이 파일을 저장했습니다!");
});

el.copyPathBtn.addEventListener("click", async () => {
  try {
    await navigator.clipboard.writeText(el.geodePathText.textContent);
    showToast("Geode 리플레이 폴더 경로를 복사했습니다.");
  } catch {
    showToast("복사에 실패했습니다.");
  }
});

el.loadSampleBtn.addEventListener("click", () => {
  const sample = {
    format: "gd-replay-studio",
    version: 1,
    levelName: "Stereo Madness (Sample)",
    levelId: 1,
    author: "Chae",
    tps: 240.0,
    durationTicks: 1680,
    recordedAt: new Date().toISOString(),
    inputs: [
      { tick: 120, down: true, button: 1, player1: true, x: 210, y: 105 },
      { tick: 155, down: false, button: 1, player1: true, x: 268, y: 148 },
      { tick: 310, down: true, button: 1, player1: true, x: 520, y: 105 },
      { tick: 342, down: false, button: 1, player1: true, x: 572, y: 142 },
      { tick: 520, down: true, button: 1, player1: true, x: 860, y: 105 },
      { tick: 610, down: false, button: 1, player1: true, x: 1010, y: 175 },
      { tick: 780, down: true, button: 1, player1: true, x: 1280, y: 105 },
      { tick: 815, down: false, button: 1, player1: true, x: 1340, y: 150 },
      { tick: 1040, down: true, button: 1, player1: true, x: 1710, y: 185 },
      { tick: 1120, down: false, button: 1, player1: true, x: 1845, y: 240 },
      { tick: 1320, down: true, button: 1, player1: true, x: 2160, y: 105 },
      { tick: 1360, down: false, button: 1, player1: true, x: 2230, y: 148 }
    ]
  };
  state.replays.unshift({
    filename: "stereo_madness_sample.gdrep.json",
    data: sample
  });
  state.activeIndex = 0;
  renderAll();
  showToast("샘플 리플레이를 불러왔습니다.");
});

renderAll();
