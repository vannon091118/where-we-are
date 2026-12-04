/* Spielstände im Browser: drei Slots in IndexedDB.

   Der Stand ist der Befehlsstrom, nicht ein zweiter Zustand. Der Kern rechnet
   beim Laden dieselben Befehle auf denselben Seed und liefert denselben Hash.
   Diese Datei speichert, liest und prüft nur; sie simuliert nichts. */
import { MAX_COMMANDS, compactCommands, validCommand } from "./commands.js";

const DB_NAME = "zehn-tage-saves";
const DB_VERSION = 1;
const STORE = "slots";
export const SLOT_COUNT = 3;
const FORMAT = "wwa-save";
const MAX_HASH = 128;
const MAX_FILE = 1000000;

function openDb() {
  return new Promise((resolve, reject) => {
    const request = window.indexedDB.open(DB_NAME, DB_VERSION);
    request.onupgradeneeded = () => {
      const db = request.result;
      if (!db.objectStoreNames.contains(STORE)) db.createObjectStore(STORE, { keyPath: "slot" });
    };
    request.onsuccess = () => resolve(request.result);
    request.onerror = () => reject(request.error || new Error("Kein Speicher verfügbar."));
  });
}

function run(mode, action) {
  return openDb().then((db) => new Promise((resolve, reject) => {
    const tx = db.transaction(STORE, mode);
    const request = action(tx.objectStore(STORE));
    request.onsuccess = () => resolve(request.result);
    request.onerror = () => reject(request.error || new Error("Der Speicher antwortet nicht."));
    tx.oncomplete = () => db.close();
  }));
}

export function recordOf(slot, stand) {
  return {
    slot,
    seed: Number(stand.seed),
    commands: compactCommands(stand.commands.slice()),
    tick: Number(stand.tick || 0),
    day: Number(stand.day || 1),
    hash: String(stand.hash || ""),
    savedAt: new Date().toISOString(),
  };
}

export function validRecord(record) {
  if (!record || typeof record !== "object") return null;
  const seed = Number(record.seed);
  if (!Number.isInteger(seed) || seed < 0) return null;
  if (!Array.isArray(record.commands) || record.commands.length > MAX_COMMANDS) return null;
  const commands = record.commands.filter((item) => validCommand(item));
  if (commands.length !== record.commands.length) return null;
  const slot = Number(record.slot ?? 1);
  const tick = Number(record.tick ?? 0);
  const day = Number(record.day ?? 1);
  if (!Number.isInteger(slot) || slot < 1 || slot > SLOT_COUNT) return null;
  if (!Number.isFinite(tick) || tick < 0 || !Number.isFinite(day) || day < 1) return null;
  return {
    slot,
    seed,
    commands: compactCommands(commands),
    tick,
    day,
    hash: String(record.hash || "").slice(0, MAX_HASH),
    savedAt: String(record.savedAt || new Date().toISOString()),
  };
}

export async function listSlots() {
  const rows = await run("readonly", (store) => store.getAll());
  const byslot = new Map((rows || []).map((row) => [row.slot, row]));
  return Array.from({ length: SLOT_COUNT }, (_, index) => {
    const slot = index + 1;
    return { slot, record: byslot.get(slot) || null };
  });
}

export async function writeSlot(slot, record) {
  const clean = validRecord({ ...record, slot });
  if (!clean) throw new Error("Der Stand ist unvollständig.");
  await run("readwrite", (store) => store.put(clean));
  return clean;
}

export async function readSlot(slot) {
  const record = await run("readonly", (store) => store.get(slot));
  return record ? validRecord(record) : null;
}

export async function removeSlot(slot) {
  await run("readwrite", (store) => store.delete(slot));
}

/* Export und Import sind dieselbe Struktur wie ein Slot, nur mit Kopfzeile. */
export function toExport(record) {
  return JSON.stringify({ format: FORMAT, version: 1, ...recordOf(record.slot || 1, record) }, null, 2);
}

export function fromExport(text) {
  if (typeof text !== "string" || text.length > MAX_FILE) throw new Error("Die Datei ist zu groß.");
  let payload;
  try {
    payload = JSON.parse(text);
  } catch (error) {
    throw new Error("Die Datei ist kein lesbarer Spielstand.");
  }
  if (!payload || payload.format !== FORMAT) throw new Error("Die Datei ist kein Spielstand dieses Spiels.");
  const clean = validRecord(payload);
  if (!clean) throw new Error("Der Spielstand in der Datei ist unvollständig.");
  return clean;
}
