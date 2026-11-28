/* Weltbedrohung: die zwei Entscheidungen, die die Siedlung treffen kann, ohne
   die Wachtafel zu wechseln — Wache halten oder den Zug abkaufen.
   Beide Knöpfe schicken nur Kern-Befehle (`watch`, `peace`); Zahlen, Ablehnung
   und Wirkung kommen aus dem Zustand zurück. */
import { game, el } from "./state.js";

function marching() {
  const threat = game.state && game.state.threat;
  return threat && Number(threat.state) === 1 ? threat : null;
}

/* Beide Knöpfe erscheinen nur, solange der Zug unterwegs ist. Der Anschluss ist
   gesperrt, wenn das Lager den Tribut nicht deckt — dieselbe Grenze wie im Kern. */
export function updateThreatButtons() {
  const threat = marching();
  const peace = el("anschluss");
  if (peace) {
    peace.hidden = !threat;
    if (threat) {
      const stone = (game.state.store && game.state.store.stone) || 0;
      peace.disabled = stone < Number(threat.price || 0);
      peace.textContent = `Anschluss kaufen (${threat.price} Steine)`;
    }
  }
  const watch = el("wachen");
  if (watch) {
    watch.hidden = !threat;
    if (threat) {
      const archers = Number(threat.archers) || 0;
      watch.disabled = false;
      watch.textContent = archers > 0
        ? `Wachen abziehen (${archers})`
        : `Wache halten (${threat.strength})`;
    }
  }
}

export function mountPeace({ refresh }) {
  /* Ein Befehl, ein Eintrag im Strom, eine Rückfrage beim Kern. */
  const wire = (button, command, note) => {
    if (!button) return;
    button.addEventListener("click", async () => {
      const threat = marching();
      if (!threat || !game.state || game.state.status !== "playing") return;
      while (game.busy) await new Promise((resolve) => setTimeout(resolve, 30));
      game.commands.push(command(threat));
      const ok = await refresh({ text: note(threat), tone: "good" });
      if (!ok) game.commands.pop();
    });
  };
  wire(el("anschluss"), () => "peace",
    (threat) => `Anschluss gekauft: ${threat.price} Steine Tribut, der Zug kehrt um.`);
  wire(el("wachen"),
    (threat) => `watch ${Number(threat.archers) > 0 ? 0 : Number(threat.strength) || 0}`,
    (threat) => (Number(threat.archers) > 0
      ? "Die Wachen gehen zurück an die Arbeit."
      : `${threat.strength} Bürger halten Wache.`));
  updateThreatButtons();
}
