/* Weltbedrohung: die zwei Entscheidungen hängen an der Kolonne am Sichtrand.

   Die Karte `raidCard` steht über dem Zug (raid-ui.js zeichnet und positioniert
   sie). Beide Knöpfe schicken nur Kern-Befehle (`watch`, `peace`); Zahlen,
   Ablehnung und Wirkung kommen aus dem Zustand zurück. */
import { game, el } from "./state.js";
import { regionNameById } from "./world-map.js";

function marching() {
  const threat = game.state && game.state.threat;
  return threat && threat.active && Number(threat.state) === 1 ? threat : null;
}

/* Sichtbar nur, solange der Zug unterwegs ist. Der Anschluss ist gesperrt,
   wenn das Lager den Tribut nicht deckt — dieselbe Grenze wie im Kern. */
export function updateThreatButtons() {
  const card = el("raidCard");
  if (!card) return;
  const threat = marching();
  card.hidden = !threat;
  if (!threat) return;
  const archers = Number(threat.archers) || 0;
  el("raidTitle").textContent = `Überfall · Welle ${threat.wave}`;
  el("raidWave").textContent = `Tag ${threat.arrivesDay}`;
  el("raidMeta").innerHTML = "";
  const meta = document.createElement("span");
  meta.textContent = `${threat.strength} Mann aus ${regionNameById(threat.from)}, `
    + `${threat.distance} Tagesmärsche. `;
  const held = document.createElement("b");
  held.textContent = `${archers} Wachen halten ${Math.max(0, threat.strength - threat.losses)} ab.`;
  el("raidMeta").append(meta, held);

  const stone = (game.state.store && game.state.store.stone) || 0;
  const peace = el("raidPeace");
  peace.disabled = stone < Number(threat.price || 0);
  peace.textContent = `Anschluss kaufen (${threat.price} Steine)`;
  const watch = el("raidWatch");
  watch.disabled = false;
  watch.textContent = archers > 0
    ? `Wachen abziehen (${archers})`
    : `Wache halten (${threat.strength})`;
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
  wire(el("raidPeace"), () => "peace",
    (threat) => `Anschluss gekauft: ${threat.price} Steine Tribut, der Zug kehrt um.`);
  wire(el("raidWatch"),
    (threat) => `watch ${Number(threat.archers) > 0 ? 0 : Number(threat.strength) || 0}`,
    (threat) => (Number(threat.archers) > 0
      ? "Die Wachen gehen zurück an die Arbeit."
      : `${threat.strength} Bürger halten Wache.`));
  updateThreatButtons();
}
