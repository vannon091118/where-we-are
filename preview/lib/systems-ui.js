/* Systeme: alle vorhandenen Kern-Read-Views an einer Stelle.
   Die Seite liest nur `game.state` und `game.meta`; sie berechnet keine
   Bevölkerung, keine Vorräte und keine Weltlage. Jede Zeile nennt ihre Zahl
   und, wo es hilft, die Ursache. */
import { game, el } from "./state.js";
import { pressureLine, threatLine } from "./pressure-ui.js";
import { historyLine } from "./world-map.js";
import { setPanelOpen } from "./panel-clock.js";

const size = (value) => (Number(value || 0) / 1000).toLocaleString("de-DE", {
  minimumFractionDigits: 1, maximumFractionDigits: 3,
});
const num = (value) => Number(value || 0).toLocaleString("de-DE");
const SITE_NAME = {
  bush: "Staude", tree: "Wald", stone_scatter: "Stein", firepit: "Feuerstelle",
  store_tent: "Lager", field: "Feld", forge: "Schmiede", engineering_shop: "Werkstatt",
  clear_ground: "Freifläche",
};

function row(label, value, tone) {
  const line = document.createElement("div");
  line.className = `sysRow${tone ? " " + tone : ""}`;
  const key = document.createElement("span");
  key.textContent = label;
  const val = document.createElement("b");
  val.textContent = value;
  line.append(key, val);
  return line;
}

function block(title, rows, note) {
  const box = document.createElement("section");
  box.className = "systemBlock";
  const head = document.createElement("h3");
  head.textContent = title;
  box.appendChild(head);
  const body = document.createElement("div");
  body.className = "sysRows";
  for (const entry of rows) body.appendChild(entry);
  box.appendChild(body);
  if (note) {
    const foot = document.createElement("p");
    foot.className = "sysNote";
    foot.textContent = note;
    box.appendChild(foot);
  }
  return box;
}

function siteLabel(site) {
  const known = (game.meta.workSites || []).find((entry) => entry.id === site.id);
  return known ? known.display : (SITE_NAME[site.type] || site.type) + ` ${site.id}`;
}

function lotsText(site) {
  const parts = Object.entries(site.lots || {})
    .filter(([, value]) => Number(value) > 0)
    .slice(0, 2)
    .map(([name, value]) => `${game.meta.display[name] || name} ${size(value)}`);
  return parts.length ? parts.join(" · ") : "leer";
}

function populationRows(state) {
  const citizens = state.citizens || [];
  const provisions = state.provisions || {};
  const migration = state.migration || {};
  const working = citizens.filter((citizen) => citizen.workplace).length;
  const hungry = citizens.filter((citizen) => citizen.hunger >= (state.needs.eatAtHunger || 0)).length;
  const rows = [
    row("Bürger", `${citizens.length} · ${working} bei Arbeit`),
    row("Hunger", `${hungry} über der Schwelle`, hungry ? "warn" : null),
    row("Tote", num(provisions.deaths)),
    row("Zuwanderung", `${num(migration.possible)} möglich · ${size(migration.ration)} je Person`),
  ];
  return block("Bevölkerung", rows, "Hunger, Mahlzeit und Tod kommen aus dem Tageslauf des Kerns.");
}

function storeRows(state) {
  const store = state.store || {};
  const food = store[game.meta.foodResource] || 0;
  const daily = game.meta.foodPerDayMilli || 0;
  const rows = [
    row("Nahrung", `${size(food)} / ${size(daily)} für den Tag`, food < daily ? "warn" : "good"),
  ];
  const resources = Object.entries(store)
    .filter(([, value]) => Number(value) > 0)
    .map(([name, value]) => row(game.meta.display[name] || name, size(value)));
  rows.push(...resources.slice(0, 14));
  if (resources.length > 14) rows.push(row("Weitere", `${resources.length - 14} Ressourcen`));
  return block("Vorrat", rows, "Nur was im Lager liegt; die Stände der Stätten stehen unter Arbeit.");
}

function knowledgeRows(state) {
  const knowledge = state.knowledge || { pools: [], skill: [], known: 0, last: 0 };
  const latest = (game.meta.discoveries || []).find((entry) => entry.id === Number(knowledge.last));
  const free = (state.recipes || []).filter((recipe) => recipe.unlocked).length;
  const rows = [
    row("Erkenntnisse", `${num(knowledge.known)} · ${free} Rezepte frei`),
    row("Letzte", latest ? latest.display : "noch keine"),
  ];
  const domains = game.meta.domains || [];
  domains.forEach((domain, index) => {
    const pool = knowledge.pools[index] || 0;
    const skill = knowledge.skill[index] || 0;
    rows.push(row(domain, `Pool ${size(pool)} · Können ${skill}`));
  });
  return block("Wissen", rows, "Der Pool wächst durch Arbeit; Erkenntnis und Freischaltung erst am Tageswechsel.");
}

function workRows(state) {
  const citizens = state.citizens || [];
  const sites = state.sites || [];
  const rooms = state.rooms || [];
  const rows = [];
  for (const site of sites.slice(0, 8)) {
    const workers = citizens.filter((citizen) => citizen.workplace === site.id).length;
    rows.push(row(siteLabel(site), `${workers} Arbeiter · ${lotsText(site)}`));
  }
  if (!rows.length) rows.push(row("Stätten", "keine"));
  const roomCounts = new Map();
  for (const room of rooms) roomCounts.set(room.type, (roomCounts.get(room.type) || 0) + 1);
  const roomText = [...roomCounts.entries()]
    .map(([type, count]) => `${type} ${count}`)
    .join(" · ") || "keine";
  rows.push(row("Räume", roomText));
  return block("Arbeit und Orte", rows, "Arbeiter und Bestände sind die Werte der Stätten im Kern.");
}

function worldRows(state) {
  const world = state.world || {};
  const regions = world.regions || [];
  const owned = regions.filter((region) => region.faction === 1).length;
  const pressure = pressureLine(state.pressure);
  const rows = [
    row("Jahr", num(world.year)),
    row("Regionen", `${owned} eigene von ${regions.length}`),
    row("Karawanen", num((world.caravans || []).length)),
    row("Druck", pressure.text, pressure.tone === "bad" ? "bad" : pressure.tone === "warn" ? "warn" : "good"),
  ];
  const threat = threatLine(state.threat);
  if (threat) rows.push(row("Bedrohung", threat, Number(state.threat && state.threat.state) === 2 ? "bad" : null));
  if (state.gameOver) rows.push(row("Spielende", "keine Bürger", "bad"));
  else rows.push(row("Spielende", "offen", "good"));
  return block("Welt und Sicherheit", rows, "Regionen, Druck und Zug kommen aus Welt- und Sicherheits-Views.");
}

function historyRows(state) {
  const history = ((state.world && state.world.history) || []).slice(-4).reverse();
  const rows = history.map((entry) => row(`Jahr ${entry.year}`, historyLine(entry).replace(/^Jahr \d+: /, "")));
  if (!rows.length) rows.push(row("Vorgeschichte", "keine Einträge"));
  return block("Vorgeschichte", rows, "Die letzten vier Ereignisse, die die Startlage erklärt haben.");
}

export function renderSystems() {
  const panel = el("systemsPanel");
  if (!panel || panel.hidden) return;
  const state = game.state;
  if (!state) return;
  const intro = el("systemsIntro");
  if (intro) {
    intro.textContent = `Tag ${state.day} · Tick ${num(state.tick)} · ${num((state.citizens || []).length)} Bürger · `
      + `Hash ${String(state.hash || "keiner").slice(0, 16)}`;
  }
  const grid = el("systemsGrid");
  if (!grid) return;
  grid.textContent = "";
  grid.append(
    populationRows(state),
    storeRows(state),
    knowledgeRows(state),
    workRows(state),
    worldRows(state),
    historyRows(state),
  );
}

function setOpen(open) {
  const panel = el("systemsPanel");
  if (!panel || panel.hidden === !open) return;
  panel.hidden = !open;
  setPanelOpen("systems", open);
  el("systems").setAttribute("aria-pressed", String(open));
  if (open) renderSystems();
}

function mountSystems() {
  if (!el("systems") || !el("systemsPanel")) return;
  el("systems").addEventListener("click", () => setOpen(el("systemsPanel").hidden));
  el("systemsClose").addEventListener("click", () => setOpen(false));
  window.setInterval(() => {
    if (!el("systemsPanel").hidden) renderSystems();
  }, 650);
}

mountSystems();

game.systemsInfo = () => ({
  open: Boolean(el("systemsPanel") && !el("systemsPanel").hidden),
  blocks: el("systemsGrid") ? el("systemsGrid").children.length : 0,
  tick: game.state && game.state.tick,
  day: game.state && game.state.day,
});
