/* Zuwanderung: der Kern nimmt auf, was Vorrat und Platz hergeben.
   Die Seite fragt nur an; wen und wie viele der Kern aufnimmt, entscheidet er
   selbst und meldet die Zahl zurück. */
import { game, el } from "./state.js";

const REFUSAL = {
  [-1]: "Diese Zahl passt nicht.",
  [-6]: "Im Lager liegt keine Ration für eine weitere Person.",
  [-8]: "Ohne Lager nimmt die Siedlung niemanden auf.",
  [-25]: "Die Siedlung ist voll.",
};

function amount(milli) {
  return (milli / 1000).toLocaleString("de-DE", {
    minimumFractionDigits: 1, maximumFractionDigits: 1,
  });
}

async function recruit(want, { refresh, say }) {
  if (!game.state || game.state.status !== "playing") return false;
  while (game.busy) await new Promise((resolve) => setTimeout(resolve, 30));
  game.commands.push(`migrate ${want}`);
  const ok = await refresh();
  const answer = ((game.state && game.state.events) || []).slice(-1)[0];
  if (!ok || !answer || answer.status !== 0) {
    game.commands.pop();
    await refresh();
    say(REFUSAL[answer && answer.status] || "Der Kern hat die Zuwanderung abgelehnt.", "bad");
    return false;
  }
  const arrived = Number(answer.arrived || 0);
  say(`Zuwanderung: ${arrived} ${arrived === 1 ? "Person ist" : "Personen sind"} angekommen.`, "good");
  return true;
}

export function mountMigration({ refresh, say }) {
  const bar = el("migrationBar");
  if (!bar) return;
  bar.textContent = "";
  const note = document.createElement("span");
  note.className = "note";
  bar.appendChild(note);

  for (const want of [1, 3]) {
    const button = document.createElement("button");
    button.dataset.want = String(want);
    button.textContent = `+${want}`;
    button.setAttribute("aria-label", `${want} Zuwanderer aufnehmen`);
    button.addEventListener("click", () => recruit(want, { refresh, say }));
    bar.appendChild(button);
  }
  renderMigration();
}

export function renderMigration() {
  const bar = el("migrationBar");
  if (!bar) return;
  const migration = (game.state && game.state.migration) || { possible: 0, ration: 0 };
  const possible = Number(migration.possible || 0);
  const ration = Number(migration.ration || 0);
  const note = bar.querySelector(".note");
  if (note) {
    note.textContent = possible > 0
      ? `Zuwanderung: ${possible} aufnehmbar · ${amount(ration)} Vorrat je Person`
      : `Zuwanderung: keine Ration im Lager (${amount(ration)} je Person)`;
  }
  for (const button of bar.querySelectorAll("button")) {
    button.disabled = Number(button.dataset.want) > possible;
  }
}

export function setMigrationVisible(mode) {
  const bar = el("migrationBar");
  if (bar) bar.hidden = mode === "map";
}
