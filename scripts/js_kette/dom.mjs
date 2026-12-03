import { mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { dirname } from "node:path";

const PFAD = process.env.ZEHN_TAGE_STORE;

function laden() {
  if (!PFAD) return {};
  try {
    return JSON.parse(readFileSync(PFAD, "utf8"));
  } catch {
    return {};
  }
}

function sichern(daten) {
  if (!PFAD) return;
  mkdirSync(dirname(PFAD), { recursive: true });
  writeFileSync(PFAD, JSON.stringify(daten));
}

const speicher = new Map(Object.entries(laden()));

globalThis.window = {
  localStorage: {
    getItem: (key) => (speicher.has(key) ? speicher.get(key) : null),
    setItem: (key, value) => {
      speicher.set(key, String(value));
      sichern(Object.fromEntries(speicher));
    },
    removeItem: (key) => {
      speicher.delete(key);
      sichern(Object.fromEntries(speicher));
    },
  },
  indexedDB: {},
};

globalThis.document = {
  getElementById: () => null,
};
