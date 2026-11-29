/* Weltalter: die Jahresrechnung des Kerns als Chronik.
   Die Seite liest `summary` und `records`; sie berechnet keine Bevölkerung,
   keine Kriege und keine Gründungen. Gezeichnet wird nur die Spur. */
import { game, el } from "./state.js";
import { controlNameOf, historyLine } from "./world-map.js";
import { setPanelOpen } from "./panel-clock.js";

const FACTION_LABELS = ["freies Land", "eigene Siedlung", "Krone", "Hafen", "Mark"];
const FACTION_COLORS = ["#b8ae92", "#e8a33c", "#c2453f", "#7fc4a2", "#a58bd0"];
const SELECTED = 250;

const num = (value) => Number(value || 0).toLocaleString("de-DE");

function setOpen(open) {
  const panel = el("agePanel");
  if (!panel || panel.hidden === !open) return;
  panel.hidden = !open;
  setPanelOpen("age", open);
  el("age").setAttribute("aria-pressed", String(open));
  if (open && !game.age) runAge(SELECTED);
}

async function runAge(years) {
  if (game.ageBusy) return;
  game.ageBusy = true;
  el("ageRun").disabled = true;
  try {
    const response = await fetch("/api/longterm", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify({ seed: game.seed, years }),
    });
    const payload = await response.json();
    if (!response.ok || payload.error) throw new Error(payload.error || "Der Weltalter-Lauf ist gescheitert.");
    game.age = payload;
    renderAge();
    if (game.ageSay) game.ageSay(`Weltalter: ${num(payload.yearsRun)} Jahre aus dem Kern.`, "good");
  } catch (error) {
    if (game.ageSay) game.ageSay(error.message, "bad");
    el("ageFoot").textContent = error.message;
  } finally {
    game.ageBusy = false;
    el("ageRun").disabled = false;
  }
}

function stat(label, value, tone) {
  const box = document.createElement("div");
  box.className = `ageStat${tone ? " " + tone : ""}`;
  const head = document.createElement("span");
  head.textContent = label;
  const val = document.createElement("b");
  val.textContent = value;
  box.append(head, val);
  return box;
}

function renderStats(data) {
  const summary = data.summary || {};
  const box = el("ageStats");
  box.textContent = "";
  box.append(
    stat("Bevölkerung", `${num(summary.populationStart)} → ${num(summary.populationEnd)}`,
      Number(summary.populationEnd) >= Number(summary.populationStart) ? "good" : "warn"),
    stat("Kriege", num(summary.wars), Number(summary.wars) > 0 ? "warn" : null),
    stat("Gründungen", num(summary.foundings), "good"),
    stat("Katastrophen", num(summary.disasters), Number(summary.disasters) > 0 ? "warn" : null),
    stat("Handel", num(summary.trades)),
    stat("Zuwanderung", num(summary.migrations)),
    stat("Dominante Macht", controlNameOf(summary.dominant)),
    stat("Mächte am Ende", num(summary.factionsAlive)),
  );
}

function renderDetail(data) {
  const summary = data.summary || {};
  el("ageDetail").innerHTML = [
    `Eroberungen <b>${num(summary.conquests)}</b>`,
    `Abtretungen <b>${num(summary.secessions)}</b>`,
    `Siedlungen <b>${num(summary.settlements)}</b>`,
    `Weltlagen <b>${num(summary.worldEvents)}</b>`,
    `Auslöschungen <b>${num(summary.extinctions)}</b>`,
    `Hunger-Kriege <b>${num(summary.hungryWars)}</b>`,
    `Kriegsbeute <b>${num(summary.warLoot)}</b>`,
    `Kriegsschaden <b>${num(summary.warDamage)}</b>`,
  ].join(" · ");
}

function renderPowers(data) {
  const box = el("agePowers");
  box.textContent = "";
  const regions = (data.summary && data.summary.regions) || [];
  const total = regions.reduce((sum, value) => sum + Number(value || 0), 0) || 1;
  regions.forEach((value, faction) => {
    const count = Number(value || 0);
    const row = document.createElement("div");
    row.className = "agePower";
    const label = document.createElement("span");
    label.textContent = FACTION_LABELS[faction] || `Macht ${faction}`;
    const track = document.createElement("i");
    const fill = document.createElement("u");
    fill.style.width = `${(count / total) * 100}%`;
    fill.style.background = FACTION_COLORS[faction] || "#b8ae92";
    track.appendChild(fill);
    const number = document.createElement("b");
    number.textContent = `${count}/12`;
    row.append(label, track, number);
    box.appendChild(row);
  });
}

function chart(data) {
  const canvas = el("ageChart");
  const ctx = canvas.getContext("2d");
  const w = canvas.width;
  const h = canvas.height;
  const records = data.records || [];
  ctx.clearRect(0, 0, w, h);
  ctx.fillStyle = "#12110d";
  ctx.fillRect(0, 0, w, h);
  if (!records.length) {
    ctx.fillStyle = "#a89e8d";
    ctx.font = "12px system-ui, sans-serif";
    ctx.fillText("Keine Jahressätze in diesem Lauf.", 16, 28);
    return;
  }
  const start = Number(data.startYear) || Number(records[0].year);
  const end = Number(data.endYear) || Number(records[records.length - 1].year);
  const span = Math.max(1, end - start);
  const populations = records.map((entry) => Number(entry.population || 0));
  const low = Math.min(...populations);
  const high = Math.max(...populations);
  const range = Math.max(1, high - low);
  const pad = { left: 44, right: 14, top: 14, bottom: 24 };
  const x = (year) => pad.left + ((Number(year) - start) / span) * (w - pad.left - pad.right);
  const y = (pop) => pad.top + (1 - (Number(pop) - low) / range) * (h - pad.top - pad.bottom);

  ctx.strokeStyle = "rgba(168,158,141,.16)";
  ctx.lineWidth = 1;
  for (let i = 0; i <= 3; i++) {
    const gy = pad.top + (i / 3) * (h - pad.top - pad.bottom);
    ctx.beginPath();
    ctx.moveTo(pad.left, gy);
    ctx.lineTo(w - pad.right, gy);
    ctx.stroke();
  }

  /* Ereignisjahre als schmale Striche hinter der Kurve: Krieg rot,
     Katastrophe orange, Gründung grün. */
  for (const record of records) {
    const px = x(record.year);
    let color = "";
    if (Number(record.wars) > 0) color = "rgba(217,139,127,.5)";
    else if (Number(record.disasters) > 0) color = "rgba(211,164,104,.45)";
    else if (Number(record.foundings) > 0) color = "rgba(143,183,154,.5)";
    if (!color) continue;
    ctx.strokeStyle = color;
    ctx.beginPath();
    ctx.moveTo(px, pad.top);
    ctx.lineTo(px, h - pad.bottom);
    ctx.stroke();
  }

  ctx.strokeStyle = "#e8a33c";
  ctx.lineWidth = 2;
  ctx.beginPath();
  records.forEach((record, index) => {
    const px = x(record.year);
    const py = y(record.population);
    if (index === 0) ctx.moveTo(px, py);
    else ctx.lineTo(px, py);
  });
  ctx.stroke();

  ctx.fillStyle = "#a89e8d";
  ctx.font = "10px ui-monospace, monospace";
  ctx.fillText(num(high), 4, pad.top + 4);
  ctx.fillText(num(low), 4, h - pad.bottom);
  ctx.fillText(String(start), pad.left, h - 6);
  const endLabel = String(end);
  ctx.fillText(endLabel, w - pad.right - ctx.measureText(endLabel).width, h - 6);
  ctx.fillStyle = "#efe9dd";
  ctx.font = "600 11px ui-monospace, monospace";
  ctx.fillText("Bevölkerung", pad.left, 11);
}

function renderEvents(data) {
  const list = el("ageEvents");
  list.textContent = "";
  const prelude = [];
  const rows = [];
  const preludeEntries = [...(data.prelude || [])].sort((a, b) => a.year - b.year).slice(-6);
  for (const entry of preludeEntries) {
    prelude.push({
      kind: "good",
      year: entry.year,
      text: historyLine(entry).replace(/^Jahr \d+: /, ""),
    });
  }
  for (const record of data.records || []) {
    const parts = [];
    if (record.wars) parts.push(`${record.wars} Krieg${record.wars === 1 ? "" : "e"}`);
    if (record.conquests) parts.push(`${record.conquests} Eroberung${record.conquests === 1 ? "" : "en"}`);
    if (record.secessions) parts.push(`${record.secessions} Abtretung${record.secessions === 1 ? "" : "en"}`);
    if (record.foundings) parts.push(`${record.foundings} Gründung${record.foundings === 1 ? "" : "en"}`);
    if (record.disasters) parts.push(`${record.disasters} Katastrophe${record.disasters === 1 ? "" : "n"}`);
    if (record.worldEvents) parts.push(`${record.worldEvents} Weltlage${record.worldEvents === 1 ? "" : "n"}`);
    if (!parts.length) continue;
    rows.push({
      kind: record.wars || record.disasters ? "war" : "good",
      year: record.year,
      text: parts.join(" · "),
    });
  }
  const visible = [...prelude, ...rows.slice(-24)];
  if (!visible.length) {
    const item = document.createElement("li");
    item.textContent = "Keine besonderen Jahresereignisse in dieser Spur.";
    list.appendChild(item);
    return;
  }
  for (const row of visible) {
    const item = document.createElement("li");
    item.className = row.kind;
    const year = document.createElement("b");
    year.textContent = String(row.year);
    const text = document.createElement("span");
    text.textContent = row.text;
    item.append(year, text);
    list.appendChild(item);
  }
}

function renderAge() {
  const data = game.age;
  if (!data) return;
  const summary = data.summary || {};
  el("ageIntro").textContent = `${data.startYear} → ${data.endYear}: ${num(data.yearsRun)} Jahre, `
    + `${num(data.written)} Jahressätze. Alle Zahlen kommen aus dem C-Kern; die Seite zählt nichts nach.`;
  renderStats(data);
  renderDetail(data);
  chart(data);
  renderPowers(data);
  renderEvents(data);
  el("ageFoot").textContent = `Prüfsumme der Jahresspur: ${data.traceDigest || "keine"} · `
    + `Module ${summary.modules || data.modules || 0} · ${num(summary.regionYears)} Regionen-Jahre`;
}

export function mountAge({ say }) {
  game.ageSay = say;
  game.age = null;
  game.ageBusy = false;
  el("age").addEventListener("click", () => setOpen(el("agePanel").hidden));
  el("ageClose").addEventListener("click", () => setOpen(false));
  for (const button of document.querySelectorAll("#agePanel [data-years]")) {
    button.addEventListener("click", () => {
      const years = Number(button.dataset.years);
      for (const other of document.querySelectorAll("#agePanel [data-years]")) {
        other.setAttribute("aria-pressed", String(other === button));
      }
      game.age = null;
      runAge(years);
    });
  }
  el("ageRun").addEventListener("click", () => {
    const selected = document.querySelector("#agePanel [data-years][aria-pressed=\"true\"]");
    game.age = null;
    runAge(Number(selected ? selected.dataset.years : SELECTED));
  });
}

/* Eigene Moduldatei, damit game.js nicht weiter wächst. Die Reihenfolge der
   Modulskripte in index.html stellt sicher, dass window.game existiert. */
if (typeof document !== "undefined" && document.querySelector("#age")) {
  mountAge({ say: game.say || (() => {}) });
}

game.ageInfo = () => game.age && ({
  startYear: game.age.startYear,
  endYear: game.age.endYear,
  yearsRun: game.age.yearsRun,
  records: (game.age.records || []).length,
  digest: game.age.traceDigest,
});
