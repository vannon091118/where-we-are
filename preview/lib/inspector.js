/* Kontextinspektor und Lage: die Seite liest den Snapshot des Kerns.
   Personenauswahl läuft über den Command `select`; Stätten und Räume sind
   reine Ansicht. Keine Zahl wird hier gerechnet, nur gelesen und benannt. */
import { game, el, ACTIONS, SITE_WORD } from "./state.js";
import { pressureLine } from "./pressure-ui.js";
import { knowledgeLine } from "./knowledge-ui.js";

const size = (value) => (value / 1000).toLocaleString("de-DE", {
  minimumFractionDigits: 1, maximumFractionDigits: 1,
});

function siteOf(state, id) {
  return (state.sites || []).find((entry) => entry.id === id) || null;
}

function displayOfSite(id) {
  const site = (game.meta.workSites || []).find((entry) => entry.id === id);
  return site ? site.display : `Stätte ${id}`;
}

function displayOfRecipe(id) {
  const recipe = (game.meta.recipes || []).find((entry) => entry.id === id);
  return recipe ? recipe.display : `Rezept ${id}`;
}

/* Bestände einer Stätte, nur was wirklich da ist. */
function lotsRow(state, site) {
  const parts = Object.entries(site.lots || {})
    .filter(([, value]) => value > 0)
    .map(([name, value]) => `${name} ${size(value)}`);
  return parts.length ? parts.join(" · ") : "nichts";
}

function workersAt(state, id) {
  return (state.citizens || []).filter((citizen) => citizen.workplace === id).length;
}

function row(label, value, tone) {
  const line = document.createElement("div");
  line.className = `row${tone ? " " + tone : ""}`;
  const key = document.createElement("span");
  key.textContent = label;
  const val = document.createElement("b");
  val.textContent = value;
  line.append(key, val);
  return line;
}

function bar(label, value) {
  const line = document.createElement("div");
  line.className = "meter";
  const head = document.createElement("span");
  head.textContent = `${label} ${size(value)}`;
  const track = document.createElement("i");
  const fill = document.createElement("u");
  fill.style.width = `${Math.max(0, Math.min(100, (value / 1000) * 100))}%`;
  track.appendChild(fill);
  line.append(head, track);
  return line;
}

/* Wissens-Pools und Können je Domäne gehören an den Ort, an dem sie entstehen:
   Werkstatt, Schmiede und Mechanikwerkstatt. Die Seite liest nur den Snapshot;
   die Domäne des Ortes ist markiert, die übrigen stehen daneben. */
const DOMAIN_AT = {
  room: { workshop: "Mechanik" },
  site: { forge: "Schmieden", engineering_shop: "Mechanik" },
};

function knowledgeRows(state, kind, type) {
  const wanted = (DOMAIN_AT[kind] || {})[type];
  if (!wanted) return null;
  const domains = (game.meta && game.meta.domains) || [];
  const knowledge = state.knowledge || { pools: [], skill: [] };
  const rows = [row("Wissen", "Pool · Können")];
  domains.forEach((display, index) => {
    const pool = Number((knowledge.pools || [])[index] || 0);
    const skill = Number((knowledge.skill || [])[index] || 0);
    rows.push(row(display === wanted ? `${display} · hier` : display,
      `${size(pool)} · ${skill}`, skill > 0 ? "good" : null));
  });
  return rows;
}

/* Die Stätte beim Namen nennen, auch wenn sie nicht in der Arbeitsliste steht:
   eine Schmiede heißt Schmiede, nicht `forge 10`. Die Tabelle steht in
   state.js, damit Inspektor, Bewohnerzeile und Auswahlzeile gleich heißen. */

function siteTitle(state, site) {
  const id = site.id;
  const display = displayOfSite(id);
  return display.startsWith("Stätte")
    ? `${SITE_WORD[site.type] || site.type} ${id}`
    : display;
}

export function inspectSite(id) {
  game.inspect = { kind: "site", id };
  renderInspector();
}

export function inspectRoom(id) {
  game.inspect = { kind: "room", id };
  renderInspector();
}

export function clearInspect() {
  game.inspect = null;
  renderInspector();
}

/* Raum unter dem Zeiger: Räume stehen im Zustand mit Lage und Größe. */
export function roomAt(state, col, rowNumber) {
  return (state.rooms || []).find((room) =>
    col >= room.col && col < room.col + room.w
    && rowNumber >= room.row && rowNumber < room.row + room.h) || null;
}

export function renderInspector() {
  const box = el("inspector");
  if (!box) return;
  const state = game.state;
  box.textContent = "";
  if (!state) return;

  const citizen = (state.citizens || []).find((entry) => entry.id === Number(state.selected || 0));
  if (citizen) {
    const site = (game.meta.workSites || []).find((entry) => entry.id === citizen.workplace)
      || (citizen.workplace ? siteOf(state, citizen.workplace) : null);
    const place = site ? (site.display || SITE_WORD[site.type] || `Stätte ${site.id}`) : "ohne Arbeit";
    box.append(
      row("Person", `Person ${citizen.id}`),
      row("Tätigkeit", citizen.action === 0 && !citizen.workplace
        ? "wartet auf Zuweisung" : ACTIONS[citizen.action] || "unterwegs"),
      row("Arbeitsplatz", place, citizen.workplace ? null : "warn"),
      citizen.recipe ? row("Rezept", displayOfRecipe(citizen.recipe)) : row("Rezept", "keins"),
      row("Erfahrung", `${citizen.cycles} Zyklen`),
      bar("Hunger", citizen.hunger),
      bar("Erholung", citizen.rest),
    );
    return;
  }

  const target = game.inspect;
  if (target && target.kind === "site") {
    const site = siteOf(state, target.id);
    if (!site) { game.inspect = null; return; }
    box.append(
      row("Stätte", siteTitle(state, site)),
      row("Bestand", lotsRow(state, site)),
      row("Arbeiter", `${workersAt(state, target.id)} von ${(state.citizens || []).length}`),
    );
    if (site.type === "bush") {
      const berries = (site.lots || {})[game.meta.foodResource] || 0;
      box.append(row("Ernte", berries > 0 ? "Beeren pflücken: auf die Staude tippen" : "leer bis zum Tageswechsel", berries > 0 ? "good" : "warn"));
    }
    const knowledge = knowledgeRows(state, "site", site.type);
    if (knowledge) box.append(...knowledge);
    return;
  }

  if (target && target.kind === "room") {
    const room = (state.rooms || []).find((entry) => entry.id === target.id);
    if (!room) { game.inspect = null; return; }
    box.append(
      row("Raum", room.type),
      row("Größe", `${room.w} × ${room.h} Felder`),
      row("Lage", `Feld ${room.col}, ${room.row}`),
    );
    const knowledge = knowledgeRows(state, "room", room.type);
    if (knowledge) box.append(...knowledge);
    return;
  }

  box.append(row("Auswahl", "Person antippen oder eine Stätte wählen."));
}

/* Lage: die wichtigsten Vorgänge als kurze Liste. Jeder Eintrag führt zur
   Ursache — Stätte in den Inspektor oder Arbeitspanel auf. */
export function renderSituation({ say } = {}) {
  const list = el("situation");
  if (!list) return 0;
  list.textContent = "";
  const state = game.state;
  const meta = game.meta;
  if (!state || !meta) return 0;

  const food = state.store[meta.foodResource] || 0;
  const citizens = state.citizens || [];
  const hungry = citizens.filter((citizen) => citizen.hunger >= state.needs.eatAtHunger).length;
  const idle = citizens.filter((citizen) => !citizen.workplace).length;
  const berries = state.bush[meta.foodResource] || 0;
  const stoneSite = (state.sites || []).find((site) => site.type === "store_tent");
  const bushSite = (state.sites || []).find((site) => site.type === "bush");
  const items = [];

  const provisions = state.provisions || { level: 0, deaths: 0, arrivals: 0, critical: 0 };
  const migration = state.migration || { possible: 0, ration: 0 };
  /* Vorratslage als Kette: knapp, Hunger, Schwäche, Sterben. Kein Spielende. */
  if (provisions.level >= 4) {
    items.push({ tone: "bad", text: "Am Anschlag: am Tageswechsel sterben diese Personen." });
  } else if (provisions.level === 3) {
    items.push({ tone: "bad", text: `${provisions.critical} in Schwäche — ohne Mahlzeit folgt der Tod` });
  } else if (provisions.level === 2) {
    items.push({ tone: "bad", text: "Kein Vorrat. Hunger steigt, bis wieder Beeren im Lager liegen." });
  } else if (food < meta.foodPerDayMilli) {
    items.push({
      tone: "warn",
      text: `Lager ${size(food)} von ${size(meta.foodPerDayMilli)} für den Tag`,
      go: () => { if (stoneSite) inspectSite(stoneSite.id); },
    });
  }
  if (hungry > 0 && provisions.level < 2) items.push({ tone: "bad", text: `${hungry} hungrig — am Feuer wird gegessen` });
  if (provisions.deaths > 0) items.push({ tone: "bad", text: `${provisions.deaths} tot — der Vorrat trug sie nicht` });
  if (migration.possible > 0) {
    items.push({
      tone: "good",
      text: `${migration.possible} könnten zuwandern — ${size(migration.ration)} Vorrat je Person`,
      go: () => { el("work").click(); },
    });
  }
  /* Druck der Welt: Expansion und Zurückbleiben, aus dem Kern gelesen. */
  const pressureState = pressureLine(state.pressure);
  items.push({
    tone: pressureState.tone,
    text: pressureState.text,
    go: () => { if (game.mode !== "map") el("mode").click(); },
  });
  /* Territorium: was die eigenen Regionen taeglich ins Lager legen. Die Zahl
     und der Rohstoff kommen aus dem Kern, die Zeile summiert nur. */
  const territory = state.territory || [];
  if (territory.length) {
    const total = territory.reduce((sum, entry) => sum + entry.amount, 0);
    const names = territory.map((entry) => entry.name).join(", ");
    items.push({
      tone: "good",
      text: `${territory.length} ${territory.length === 1 ? "Region liefert" : "Regionen liefern"} `
        + `${size(total)} ${names} je Tag`,
      go: () => { if (game.mode !== "map") el("mode").click(); },
    });
  }
  /* Wissen: ein gemeinsamer Pool, Erkenntnis erst am Tageswechsel. */
  const knowledgeState = knowledgeLine(state, meta);
  if (knowledgeState) {
    items.push({
      tone: knowledgeState.tone,
      text: knowledgeState.text,
      go: () => { el("work").click(); },
    });
  }
  if (idle > 0) {
    items.push({
      tone: "warn",
      text: `${idle} ohne Arbeit`,
      go: () => { el("work").click(); say && say("Arbeit: Stätte oder Rezept zuweisen.", "good"); },
    });
  }
  if (berries > 0 && food < meta.foodPerDayMilli && bushSite) {
    items.push({
      tone: "good",
      text: `${size(berries)} Beeren an der Staude`,
      go: () => inspectSite(bushSite.id),
    });
  }
  if (!items.length) items.push({ tone: "good", text: "Nichts offen. Die Siedlung läuft." });

  for (const item of items.slice(0, 4)) {
    const entry = document.createElement("li");
    const button = document.createElement("button");
    button.className = `event ${item.tone}`;
    button.textContent = item.text;
    if (item.go) button.addEventListener("click", item.go);
    else button.disabled = true;
    entry.appendChild(button);
    list.appendChild(entry);
  }

  const count = el("railCount");
  if (count) {
    const open = items.filter((item) => item.go).length;
    count.textContent = open ? String(open) : "";
    count.hidden = open === 0;
  }
  return items.length;
}

export function mountInspector({ say }) {
  el("inspectClose").addEventListener("click", clearInspect);
  const knob = el("rail");
  if (knob) {
    knob.addEventListener("click", () => {
      const open = document.body.classList.toggle("rail-open");
      knob.setAttribute("aria-pressed", String(open));
    });
  }
  game.inspectorSay = say;
}
