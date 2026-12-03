/* Der Kommandostrom ist das Savegame. Aufeinanderfolgende Ticks werden
   zusammengefasst; der Kern liefert für `tick 3` + `tick 3` denselben Hash wie
   für `tick 6`. Aktionen und ihre Reihenfolge bleiben unangetastet. */
const SAVE_KEY = "zehn-tage-commands";
const MAX_TICK_CHUNK = 2000;
import { ARITY, MAX_COMMANDS, MAX_TICK } from "./command-arity.js";

const COMMAND_RE = /^[a-z]+(?:\s+[0-9]+)*$/;

export { SAVE_KEY, COMMAND_RE, ARITY, MAX_COMMANDS, MAX_TICK };

export function validCommand(text) {
  if (typeof text !== "string" || text !== text.trim() || !COMMAND_RE.test(text)) return false;
  const teile = text.split(/\s+/);
  const grenze = ARITY[teile[0]];
  if (!grenze) return false;
  const anzahl = teile.length - 1;
  if (anzahl < grenze[0] || anzahl > grenze[1]) return false;
  if (teile[0] === "tick" && !(Number(teile[1]) >= 1 && Number(teile[1]) <= MAX_TICK)) return false;
  return true;
}

export function compactCommands(commands) {
  const out = [];
  let pendingTicks = 0;
  const flush = () => {
    while (pendingTicks > 0) {
      const chunk = Math.min(MAX_TICK_CHUNK, pendingTicks);
      out.push(`tick ${chunk}`);
      pendingTicks -= chunk;
    }
  };
  for (const command of commands) {
    const tick = /^tick (\d+)$/.exec(command);
    if (tick) {
      pendingTicks += Number(tick[1]);
      continue;
    }
    flush();
    out.push(command);
  }
  flush();
  return out;
}

export function loadCommands() {
  try {
    const raw = window.localStorage.getItem(SAVE_KEY);
    if (!raw) return [];
    const list = JSON.parse(raw);
    if (!Array.isArray(list)) return [];
    return compactCommands(list.filter((item) => validCommand(item)));
  } catch (error) {
    return [];
  }
}

export function saveCommands(commands) {
  try {
    const compacted = compactCommands(commands);
    commands.length = 0;
    commands.push(...compacted);
    window.localStorage.setItem(SAVE_KEY, JSON.stringify(commands));
  } catch (error) {
    /* Ohne Speicher läuft das Spiel weiter, nur ohne Fortsetzung. */
  }
}
