/* Anschluss: den laufenden Zug abkaufen.
   Die Seite schickt `peace` in denselben Befehlsstrom wie jeden anderen Befehl;
   Tribut, Ablehnung und die eine Welle Frieden entscheidet der Kern. */
import { game, el } from "./state.js";

function marching() {
  const threat = game.state && game.state.threat;
  return threat && Number(threat.state) === 1 ? threat : null;
}

/* Der Knopf erscheint nur, solange der Zug unterwegs ist, und ist gesperrt,
   wenn das Lager den Tribut nicht deckt — dieselbe Grenze wie im Kern. */
export function updatePeaceButton() {
  const button = el("anschluss");
  if (!button) return;
  const threat = marching();
  button.hidden = !threat;
  if (!threat) return;
  const stone = (game.state.store && game.state.store.stone) || 0;
  button.disabled = stone < Number(threat.price || 0);
  button.textContent = `Anschluss kaufen (${threat.price} Steine)`;
}

export function mountPeace({ refresh }) {
  const button = el("anschluss");
  if (!button) return;
  button.addEventListener("click", async () => {
    const threat = marching();
    if (!threat || !game.state || game.state.status !== "playing") return;
    while (game.busy) await new Promise((resolve) => setTimeout(resolve, 30));
    game.commands.push("peace");
    const ok = await refresh({
      text: `Anschluss gekauft: ${threat.price} Steine Tribut, der Zug kehrt um.`,
      tone: "good",
    });
    if (!ok) game.commands.pop();
  });
  updatePeaceButton();
}
