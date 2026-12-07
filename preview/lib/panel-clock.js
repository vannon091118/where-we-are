/* Vollbild-Panels halten die Uhr an. Der manuelle Pausenzustand bleibt
   getrennt: `game.paused` gehört dem Spieler, `game.panelPause` der Ansicht.
   So läuft die Zeit nach dem Schließen nur weiter, wenn sie vorher lief. */
import { game, el } from "./state.js";

const openPanels = new Set();
const HOLD_CHIPS = ["ageHold"];

/* Die Marke in den Panel-Köpfen hängt am selben Zustand wie der Pausenknopf:
   sie behauptet nichts, sie zeigt nur, was `panelPause` ohnehin schon sagt. */
function syncHoldChips() {
  for (const id of HOLD_CHIPS) {
    const chip = el(id);
    if (chip) chip.hidden = !game.panelPause;
  }
}

export function syncClockButton() {
  const button = el("pause");
  const paused = game.paused || game.panelPause;
  if (button) {
    button.textContent = paused ? "▶" : "❚❚";
    button.setAttribute("aria-label", paused ? "Zeit weiterlaufen lassen" : "Zeit anhalten");
  }
  syncHoldChips();
}

export function setPanelOpen(name, open) {
  if (open) openPanels.add(name);
  else openPanels.delete(name);
  game.panelPause = openPanels.size > 0;
  syncClockButton();
}
