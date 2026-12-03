import { spawnSync } from "node:child_process";
import { readFileSync, writeFileSync } from "node:fs";
import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";
import { CLI, commandLine, initLine, parse, vector } from "./c_bridge.mjs";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "../..");
const VERTRAG = JSON.parse(readFileSync(resolve(ROOT, "config/command-arity.json"), "utf8"));
const daten = vector();

function args(op) {
  if (op === "tick") return "5";
  const [, maximum] = VERTRAG.ops[op];
  return Array.from({ length: maximum }, (_, index) => index + 1).join(" ");
}

const vektoren = [];
for (const op of Object.keys(VERTRAG.ops)) {
  const command = [op, args(op)].filter(Boolean).join(" ");
  const zeilen = [initLine(daten.config), command, "hash", "savecheck", "state", "quit"];
  const lauf = spawnSync(CLI, { input: zeilen.join("\n") + "\n", encoding: "utf8", maxBuffer: 16 * 1024 * 1024 });
  if (lauf.status !== 0) throw new Error(`${op}: Exit ${lauf.status}: ${lauf.stderr}`);
  vektoren.push({ key: [command], ...parse(lauf.stdout) });
}

const kanonisch = daten.commands.map(commandLine);
vektoren.push({
  key: kanonisch,
  hash: daten.expected.coreHash,
  tick: daten.expected.tick,
  day: daten.expected.day,
  size: daten.expected.saveSize,
  equal: daten.expected.saveRoundTrip,
});

writeFileSync(resolve(ROOT, "scripts/js_kette/vektoren.json"),
  JSON.stringify({ version: 1, quelle: "simcore_cli, je Befehl ein frischer Lauf", vektoren }, null, 2) + "\n");
console.log(`aufgezeichnet: ${vektoren.length} Vektoren`);
