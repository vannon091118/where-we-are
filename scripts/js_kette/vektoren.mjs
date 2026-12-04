import { readFileSync } from "node:fs";

const DATEI = new URL("./vektoren.json", import.meta.url);
let zwischenspeicher;

export function vektoren() {
  if (!zwischenspeicher) {
    const daten = JSON.parse(readFileSync(DATEI, "utf8"));
    zwischenspeicher = daten.vektoren;
  }
  return zwischenspeicher;
}

export function finde(commands) {
  const schluessel = JSON.stringify(commands);
  return vektoren().find((eintrag) => JSON.stringify(eintrag.key) === schluessel);
}

export function abdeckung(ops, vektorenListe) {
  const vorhanden = new Set(vektorenListe.map((eintrag) => eintrag.key[0]?.split(" ")[0]));
  return Object.keys(ops).filter((op) => !vorhanden.has(op));
}
