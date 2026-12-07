/* Pausenmarke der Vollbild-Panels ohne Browser: dieselben Module, ein Stub-DOM.
   Geprueft wird die Verdrahtung, die man sonst nur durch Klicken sieht:
   `setPanelOpen` setzt `panelPause`, die Marke im Panel-Kopf folgt ihm, und
   `game.paused` bleibt davon unberuehrt. Die Tick-Wirkung im laufenden Spiel
   wird im Browser gemessen, nicht hier behauptet. */
const knoten = new Map();

function knotenFuer(id) {
  if (!knoten.has(id)) {
    knoten.set(id, {
      id, hidden: false, textContent: "", attrs: {},
      setAttribute(schluessel, wert) { this.attrs[schluessel] = String(wert); },
    });
  }
  return knoten.get(id);
}

globalThis.document = { getElementById: (id) => knotenFuer(id) };
globalThis.window = {};

const { game } = await import("../../preview/lib/state.js");
const { setPanelOpen, syncClockButton } = await import("../../preview/lib/panel-clock.js");

const PANELS = ["age", "day", "save", "work"];
const CHIPS = { age: "ageHold", day: "dayHold", save: "saveHold", work: "workHold" };
let fehler = 0;

function pruefe(name, bedingung, detail = "") {
  console.log(`${bedingung ? "PASS" : "FAIL"}  ${name}${detail ? `  ${detail}` : ""}`);
  if (!bedingung) fehler += 1;
}

syncClockButton();
pruefe("Marken ohne offenes Panel versteckt",
  PANELS.every((name) => knotenFuer(CHIPS[name]).hidden === true));

for (const name of PANELS) {
  setPanelOpen(name, true);
  pruefe(`panelPause bei ${name} offen`, game.panelPause === true);
  pruefe(`Marke ${CHIPS[name]} sichtbar`, knotenFuer(CHIPS[name]).hidden === false);
  pruefe(`nur die Marke von ${name}`,
    PANELS.filter((p) => p !== name).every((p) => knotenFuer(CHIPS[p]).hidden === true));
  pruefe(`Pausenknopf zeigt ▶ bei ${name}`, knotenFuer("pause").textContent === "▶");
  setPanelOpen(name, false);
  pruefe(`panelPause nach ${name} zu`, game.panelPause === false);
  pruefe(`Marke ${CHIPS[name]} wieder versteckt`, knotenFuer(CHIPS[name]).hidden === true);
  pruefe(`Pausenknopf zeigt ❚❚ nach ${name}`, knotenFuer("pause").textContent === "❚❚");
}

setPanelOpen("day", true);
setPanelOpen("save", true);
pruefe("zwei Panels halten die Uhr", game.panelPause === true);
setPanelOpen("day", false);
pruefe("ein offenes Panel haelt weiter", game.panelPause === true);
setPanelOpen("save", false);
pruefe("letztes Panel zu, Uhr frei", game.panelPause === false);

game.paused = true;
setPanelOpen("age", true);
pruefe("Handpause und Panel getrennt", game.paused === true && game.panelPause === true);
setPanelOpen("age", false);
pruefe("Handpause ueberlebt das Panel", game.paused === true && game.panelPause === false);
pruefe("Knopf bleibt ▶ bei Handpause", knotenFuer("pause").textContent === "▶");
game.paused = false;

pruefe("doppeltes Oeffnen zaehlt nicht doppelt", (() => {
  setPanelOpen("work", true);
  setPanelOpen("work", true);
  const einmal = game.panelPause === true;
  setPanelOpen("work", false);
  return einmal && game.panelPause === false;
})());

process.exit(fehler === 0 ? 0 : 1);
