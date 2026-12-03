import { spawnSync } from "node:child_process";
import { existsSync, mkdtempSync, readFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";
import { fileURLToPath } from "node:url";

const ROOT = fileURLToPath(new URL("../..", import.meta.url));
const storePfad = join(mkdtempSync(join(tmpdir(), "zehn-tage-")), "store.json");
process.env.ZEHN_TAGE_STORE = storePfad;

await import("./dom.mjs");
const { commandLine, mockMode, run, runMock, vector } = await import("./c_bridge.mjs");
const { abdeckung, finde, vektoren } = await import("./vektoren.mjs");
const { ARITY, COMMAND_RE, MAX_COMMANDS, MAX_TICK, compactCommands, loadCommands, saveCommands, SAVE_KEY, validCommand } =
  await import("../../preview/lib/commands.js");
const { recordOf, validRecord, toExport, fromExport } = await import("../../preview/lib/save.js");

let fehler = 0;
const zeilen = [];
const kurz = (wert) => {
  const text = JSON.stringify(wert);
  return text.length > 140 ? `${text.slice(0, 137)}...` : text;
};

function pruefe(name, bedingung, detail = "") {
  zeilen.push(`${bedingung ? "PASS" : "FAIL"}  ${name}${detail ? `  ${detail}` : ""}`);
  if (!bedingung) fehler += 1;
}

function gleich(name, ist, soll) {
  pruefe(name, JSON.stringify(ist) === JSON.stringify(soll), `ist=${kurz(ist)} soll=${kurz(soll)}`);
}

const vertrag = JSON.parse(readFileSync(new URL("../../config/command-arity.json", import.meta.url), "utf8"));
const daten = vector();
const kanonisch = daten.commands.map(commandLine);
const browserStrom = kanonisch.filter((befehl) => !befehl.startsWith("citizen "));
const vek = vektoren();

gleich("Argumentzahl-Vertrag im Client", Object.fromEntries(Object.entries(ARITY)), vertrag.ops);
gleich("Tick-Grenze im Client", MAX_TICK, vertrag.maxTick);
gleich("Befehlsgrenze im Client", MAX_COMMANDS, vertrag.maxCommands);
gleich("Vektoren decken alle Vertragsformen", abdeckung(vertrag.ops, vek), []);
gleich("Vertragsluecke wird erkannt", abdeckung({ ...vertrag.ops, geisterbefehl: [1, 1] }, vek), ["geisterbefehl"]);
pruefe("Jede Vertragsform hat einen Vektor", Object.keys(vertrag.ops).every((op) => vek.some((e) => e.key.length === 1 && e.key[0].split(" ")[0] === op)));
gleich("Vektor ohne Vertragsform", vek.filter((e) => e.key.length === 1 && !vertrag.ops[e.key[0].split(" ")[0]]).map((e) => e.key[0]), []);

for (const op of Object.keys(vertrag.ops)) {
  const eintrag = vek.find((e) => e.key.length === 1 && e.key[0].split(" ")[0] === op);
  if (!eintrag) continue;
  const mock = runMock(eintrag.key);
  gleich(`Mock ${op}`, [mock.hash, mock.tick, mock.day, mock.size], [eintrag.hash, eintrag.tick, eintrag.day, eintrag.size]);
  if (!mockMode) {
    const echt = run(eintrag.key);
    gleich(`Kern ${op}`, echt.hash, eintrag.hash);
  }
}

gleich("Vektor ist kompakt", compactCommands(kanonisch), kanonisch);
pruefe("Browserstrom besteht den Filter", browserStrom.every((befehl) => validCommand(befehl)));
pruefe("citizen bleibt Server-Setup", !validCommand("citizen 1 750 1000"));
const uiBefehle = ["tick 3", "transfer 2 1 4 100", "claim 8", "buildsite 7", "build 1 2 3 4",
  "migrate 2", "peace", "anschluss", "select 3", "fire 1 2 300", "work 1 2", "craft 1 2"];
gleich("Alle UI-Befehle bestehen den Filter", uiBefehle.filter((befehl) => !validCommand(befehl)), []);
gleich("Tick-Faltung 3+3", compactCommands(["tick 3", "tick 3"]), ["tick 6"]);
gleich("Tick-Faltung vor Befehl", compactCommands(["tick 3", "claim 8", "tick 3"]), ["tick 3", "claim 8", "tick 3"]);
gleich("Tick-Stueckelung", compactCommands(["tick 4500"]), ["tick 2000", "tick 2000", "tick 500"]);
pruefe("Muell wird gefiltert", !validCommand("quatsch 1") && !validCommand("tick -2"));
pruefe("Argumentzahl wird geprueft", !validCommand("tick 2 3") && validCommand("tick 2000") && !validCommand("tick 2001"));

const korpus = [...kanonisch, "buildsite 3", "tick -2", "tick 0", "tick 2 3", "quatsch 1", "tick 2001", "peace", "anschluss", "build 1 2 3 4",
  " tick 1", "peace ", "tick ١", "tick ²", "transfer ² 1 2 3", "tick 1\n", "tick 1\r", "tick 1\t"];
const probe = spawnSync("python3", ["-c",
  "import sys, json; sys.path.insert(0, 'preview'); from command_contract import command_ok; print(json.dumps([command_ok(x) for x in json.loads(sys.argv[1])]))",
  JSON.stringify(korpus)], { cwd: ROOT, encoding: "utf8" });
pruefe("Server-Vertrag lesbar", probe.status === 0, (probe.stderr || "").trim().slice(-120));
if (probe.status === 0) {
  gleich("Client und Server pruefen gleich", korpus.map((x) => validCommand(x)), JSON.parse(probe.stdout));
}

saveCommands(["buildsite 7", "tick 3"]);
gleich("Speichern laedt zurueck", loadCommands(), ["buildsite 7", "tick 3"]);
pruefe("Persistenz liegt auf Platte", existsSync(storePfad) && readFileSync(storePfad, "utf8").includes(SAVE_KEY));
if (existsSync(storePfad)) {
  const roh = JSON.parse(readFileSync(storePfad, "utf8"));
  gleich("Platte traegt den Strom", JSON.parse(roh[SAVE_KEY] || "[]"), ["buildsite 7", "tick 3"]);
}

const ist = run(kanonisch);
const quelle = mockMode ? "Vektor" : "Kern";
gleich(`${quelle}-Hash`, ist.hash, daten.expected.coreHash);
gleich(`${quelle}-Tick`, ist.tick, daten.expected.tick);
gleich(`${quelle}-Tag`, ist.day, daten.expected.day);
gleich(`${quelle}-Save-Groesse`, ist.size, daten.expected.saveSize);
gleich(`${quelle}-Save-Rundreise`, ist.equal, daten.expected.saveRoundTrip);

const zerlegt = [...kanonisch.slice(0, -1), "tick 144", "tick 144", "tick 144"];
gleich("Zerlegter Tick wird gefaltet", compactCommands(zerlegt), kanonisch);
gleich("Zerlegter Tick liefert denselben Hash", run(compactCommands(zerlegt)).hash, ist.hash);

const mock = runMock(kanonisch);
gleich("Mock gleich Vektor", mock.hash, daten.expected.coreHash);
if (mockMode) {
  zeilen.push("SKIP  Mock gleich Kern: im Mock-Modus laeuft kein Kern");
} else {
  gleich("Mock gleich Kern (Hash)", mock.hash, ist.hash);
  gleich("Mock gleich Kern (Save)", mock.size, ist.size);
}

const http = spawnSync("python3", ["scripts/js_kette/http_probe.py"], { cwd: ROOT, encoding: "utf8" });
pruefe("HTTP-Pfad laeuft headless", http.status === 0, (http.stderr || "").trim().slice(-160));
if (http.status === 0) {
  const antwort = JSON.parse(http.stdout.trim().split("\n").at(-1));
  pruefe("HTTP /api/game antwortet", antwort.game === 200 && Boolean(antwort.hash), kurz({ game: antwort.game, tick: antwort.tick }));
  pruefe("HTTP weist Argumente ab", antwort.argumentfehler === 400);
  pruefe("HTTP nimmt leeren Strom", antwort.leerer_strom === 200);
}

const record = recordOf(2, { seed: 20261128, commands: ["tick 6", "claim 8"], tick: 6, day: 1, hash: ist.hash });
const zurueck = fromExport(toExport(record));
gleich("Export/Import-Runde",
  { seed: zurueck.seed, commands: zurueck.commands, tick: zurueck.tick, day: zurueck.day },
  { seed: 20261128, commands: ["tick 6", "claim 8"], tick: 6, day: 1 });
pruefe("Muell wird abgewiesen", validRecord({ seed: -1, commands: [] }) === null && validRecord({ seed: 1, commands: ["quatsch 1"] }) === null);
pruefe("Import begrenzt Befehle", validRecord({ seed: 1, commands: Array(10001).fill("claim 8") }) === null
  && validRecord({ seed: 1, commands: Array(301).fill("claim 8") }) === null
  && validRecord({ seed: 1, commands: Array(300).fill("claim 8") }) !== null);
pruefe("Import prueft Zahlen", validRecord({ seed: 1, commands: ["claim 8"], tick: "abc" }) === null);
pruefe("Import prueft Slot", validRecord({ seed: 1, commands: ["claim 8"], slot: 999 }) === null);
pruefe("Riesige Datei abgewiesen", (() => {
  try { fromExport("x".repeat(1000001)); return false; } catch { return true; }
})());
pruefe("Speicherschluessel bleibt", SAVE_KEY === "zehn-tage-commands");

zeilen.push("", `${fehler === 0 ? "PASS" : "FAIL"}  JS-Kette${mockMode ? " (Mock)" : " (C-Kern)"}`);
console.log(zeilen.join("\n"));
process.exit(fehler === 0 ? 0 : 1);
