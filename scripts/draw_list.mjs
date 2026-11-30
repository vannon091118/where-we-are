/* Liest den Host-Snapshot und schreibt die Draw-Liste der Preview als JSON.

   scene.js ist Browser-Code: es setzt window und greift im Import auf state.js
   zu. Fuer den Node-Lauf stehen hier nur die Attrappen, die der Import braucht;
   gezeichnet wird nichts, es entstehen nur Entscheidungen. */
import { readFileSync } from "node:fs";

globalThis.window = globalThis.window ?? globalThis;
globalThis.document = globalThis.document ?? {
  getElementById: () => null,
  createElement: () => ({ getContext: () => null }),
};

const path = process.argv[2];
if (!path) {
  console.error("BLOCK: Snapshot-Datei fehlt");
  process.exit(2);
}
const { drawEntries } = await import("../preview/lib/draw-list.js");
const snapshot = JSON.parse(readFileSync(path, "utf8"));
process.stdout.write(JSON.stringify(drawEntries(snapshot)));
