import { spawnSync } from "node:child_process";
import { readFileSync } from "node:fs";
import { finde } from "./vektoren.mjs";
import { dirname, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const ROOT = resolve(dirname(fileURLToPath(import.meta.url)), "../..");
export const CLI = resolve(ROOT, "cpp-core/build/simcore_cli");
const VECTOR = resolve(ROOT, "content/parity.json");
const MOCK = process.env.JS_KETTE_MOCK === "1";

const FELDER = {
  create: ["id", "type", "x", "y"],
  add: ["site", "resource", "amount"],
  yield: ["site", "resource", "amount", "cap"],
  citizen: ["id", "hunger", "rest"],
  work: ["person", "site"],
  watch: ["archers"],
  claim: ["region"],
  buildsite: ["site"],
};

export function vector() {
  return JSON.parse(readFileSync(VECTOR, "utf8"));
}

export function initLine(config) {
  return [
    "init", config.seed, config.tickLength, config.ticksPerDay, config.foodPerDayMilli,
    config.foodResource, config.citizenRationMilli, config.hungerPerDay, config.restPerDay,
    config.eatThreshold, config.restThreshold,
  ].join(" ");
}

export function commandLine(step) {
  if (step.op === "tick") return `tick ${step.count}`;
  const keys = FELDER[step.op];
  if (!keys) throw new Error(`unbekannter Vektorschritt ${step.op}`);
  return [step.op, ...keys.map((key) => step[key] ?? 0)].join(" ");
}

export function parse(stdout) {
  const answers = stdout.split("\n").filter(Boolean).map((line) => JSON.parse(line));
  const hash = answers.find((entry) => entry.hash)?.hash ?? "";
  const save = answers.find((entry) => typeof entry.size === "number") ?? {};
  const state = answers.filter((entry) => typeof entry.tick === "number").at(-1) ?? {};
  return {
    hash,
    size: save.size ?? -1,
    equal: save.equal ?? 0,
    tick: state.tick ?? -1,
    day: state.day ?? -1,
  };
}

export function runNative(lines) {
  const result = spawnSync(CLI, { input: lines.join("\n") + "\n", encoding: "utf8", maxBuffer: 16 * 1024 * 1024 });
  if (result.error) throw result.error;
  if (result.status !== 0) throw new Error(`simcore_cli Exit ${result.status}: ${result.stderr}`);
  return parse(result.stdout);
}

export function runMock(commands) {
  const eintrag = finde(commands);
  if (!eintrag) {
    throw new Error(`Mock kennt den Strom nicht: ${commands.join(" ").slice(0, 80)}`);
  }
  return { hash: eintrag.hash, size: eintrag.size, equal: eintrag.equal, tick: eintrag.tick, day: eintrag.day };
}

export function run(commands) {
  const daten = vector();
  const zeilen = [initLine(daten.config), ...commands, "hash", "savecheck", "state", "quit"];
  return MOCK ? runMock(commands) : runNative(zeilen);
}

export const mockMode = MOCK;
