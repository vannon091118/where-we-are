/* Der Kommandostrom ist das Savegame. Aufeinanderfolgende Ticks werden
   zusammengefasst; der Kern liefert für `tick 3` + `tick 3` denselben Hash wie
   für `tick 6`. Aktionen und ihre Reihenfolge bleiben unangetastet. */
const SAVE_KEY = "zehn-tage-commands";
const MAX_TICK_CHUNK = 2000;
const COMMAND_RE = /^((tick|transfer|consume|add|create|yield|claim|build|work|select|craft|recipe|fire|migrate|watch)\s+[-0-9\s]+|(peace|anschluss))$/;

export { SAVE_KEY, COMMAND_RE };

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
    return compactCommands(list.filter((item) => typeof item === "string" && COMMAND_RE.test(item)));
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
