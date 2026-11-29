/* Vollbild-Panels halten die Uhr an. Der manuelle Pausenzustand bleibt
   getrennt: `game.paused` gehört dem Spieler, `game.panelPause` der Ansicht.
   So läuft die Zeit nach dem Schließen nur weiter, wenn sie vorher lief. */
import { game, el } from "./state.js";

const openPanels = new Set();

export function syncClockButton() {
  const button = el("pause");
  if (!button) return;
  const paused = game.paused || game.panelPause;
  button.textContent = paused ? "▶" : "❚❚";
  button.setAttribute("aria-label", paused ? "Zeit weiterlaufen lassen" : "Zeit anhalten");
}

export function setPanelOpen(name, open) {
  if (open) openPanels.add(name);
  else openPanels.delete(name);
  game.panelPause = openPanels.size > 0;
  syncClockButton();
}
