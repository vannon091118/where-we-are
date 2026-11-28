/* Bogen: einen Pfeil auf eine Stätte schießen.
   Die Seite schickt nur `fire <schütze> <ziel>`; Flug, Treffer und Aufschlag
   rechnet der Kern, und der Zustand zeigt das Geschoss über seine Ticks. */
import { game, el } from "./state.js";

const ae = (value) => (value || 0).toLocaleString("de-DE");

const REFUSAL = {
  [-1]: "Auf diese Stätte lässt sich nicht schießen.",
  [-8]: "Diese Stätte gibt es nicht.",
  [-24]: "Es sind schon zu viele Pfeile in der Luft.",
};

function shooterSite() {
  const sites = (game.state && game.state.sites) || [];
  return sites.find((site) => site.type === "store_tent") || null;
}

function targets() {
  const shooter = shooterSite();
  return (game.meta && game.meta.workSites ? game.meta.workSites : [])
    .filter((site) => !shooter || site.id !== shooter.id);
}

export function renderShot() {
  const bar = el("shotBar");
  if (!bar) return;
  const stats = (game.state && game.state.shot) || {};
  const flying = (game.state && game.state.shots) || [];
  const shooter = shooterSite();
  const playing = game.state && game.state.status === "playing";
  for (const button of bar.querySelectorAll("button[data-target]")) {
    button.disabled = !shooter || !playing;
  }
  const note = bar.querySelector(".note");
  if (note) {
    const last = stats.lastResult
      ? ` · zuletzt: ${stats.lastResult === 1 ? "Treffer"
        : stats.lastResult === 2 ? "Aufschlag am Boden" : "daneben"}`
      : "";
    note.textContent = `Bogen: ${flying.length} in der Luft`
      + ` · Treffer ${ae(stats.hit)} · Boden ${ae(stats.landed)} · daneben ${ae(stats.missed)}`
      + last;
  }
}

async function shoot(target, { refresh, say }) {
  if (!game.state || game.state.status !== "playing") return false;
  const shooter = shooterSite();
  if (!shooter) {
    say("Ohne Lager gibt es keinen Bogen.", "warn");
    return false;
  }
  while (game.busy) await new Promise((resolve) => setTimeout(resolve, 30));
  game.commands.push(`fire ${shooter.id} ${target.id}`);
  const ok = await refresh();
  const answer = ((game.state && game.state.events) || []).slice(-1)[0];
  if (!ok || !answer || answer.status !== 0) {
    game.commands.pop();
    await refresh();
    say(REFUSAL[answer && answer.status] || "Der Schuss wurde abgelehnt.", "bad");
    return false;
  }
  say(`Pfeil auf ${target.display} abgeschossen.`, "good");
  return true;
}

export function mountShot({ refresh, say }) {
  const bar = el("shotBar");
  if (!bar) return;
  bar.textContent = "";
  const note = document.createElement("span");
  note.className = "note";
  bar.appendChild(note);

  for (const site of targets()) {
    const button = document.createElement("button");
    button.dataset.target = site.id;
    button.textContent = `Pfeil → ${site.display}`;
    button.setAttribute("aria-label", `Pfeil auf ${site.display} schießen`);
    button.addEventListener("click", () => shoot(site, { refresh, say }));
    bar.appendChild(button);
  }
  renderShot();
}

export function setShotVisible(mode) {
  const bar = el("shotBar");
  if (bar) bar.hidden = mode === "map";
}

/* Prüfhaken: was fliegt, und wie die Abschüsse ausgingen. */
export function shotInfo() {
  return {
    flying: ((game.state && game.state.shots) || []).map((shot) => ({
      id: shot.id, target: shot.target, ticks: shot.ticks, height: shot.height,
    })),
    stats: (game.state && game.state.shot) || {},
  };
}
