#!/usr/bin/env python3
"""Kleiner JSON-Schema-Prüfer für den hier verwendeten Teil von Draft-07.

Unterstuetzt type, const, enum, pattern, minLength, maxLength, minimum,
maximum, required, properties, additionalProperties, items, minItems,
maxItems und oneOf (als Variantenwahl über `properties.op.const`).
"""
from __future__ import annotations

import re
from typing import Any


def _typ_ok(wert: Any, typ: str) -> bool:
    if typ == "object":
        return isinstance(wert, dict)
    if typ == "array":
        return isinstance(wert, list)
    if typ == "string":
        return isinstance(wert, str)
    if typ == "integer":
        return isinstance(wert, int) and not isinstance(wert, bool)
    if typ == "number":
        return isinstance(wert, (int, float)) and not isinstance(wert, bool)
    if typ == "boolean":
        return isinstance(wert, bool)
    if typ == "null":
        return wert is None
    return False


def _fehler(code: str, pointer: str, meldung: str) -> dict:
    return {"code": code, "pointer": pointer, "message": meldung}


def _variante(schema: dict, wert: Any) -> dict | None:
    if not isinstance(wert, dict):
        return None
    for kandidat in schema["oneOf"]:
        const = kandidat.get("properties", {}).get("op", {}).get("const")
        if const is not None and wert.get("op") == const:
            return kandidat
    return None


def _pruefe(wert: Any, schema: dict, pointer: str, fehler: list[dict]) -> None:
    if "oneOf" in schema:
        gewaehlt = _variante(schema, wert)
        if gewaehlt is None:
            fehler.append(_fehler("schema_violation", pointer, "keine passende Variante"))
            return
        _pruefe(wert, gewaehlt, pointer, fehler)
        return
    if "const" in schema and wert != schema["const"]:
        fehler.append(
            _fehler("schema_violation", pointer, f"erwartet {schema['const']!r}")
        )
        return
    if "enum" in schema and wert not in schema["enum"]:
        fehler.append(_fehler("schema_violation", pointer, "Wert ist nicht zugelassen"))
        return
    typ = schema.get("type")
    if typ is not None and not _typ_ok(wert, typ):
        fehler.append(_fehler("schema_violation", pointer, f"erwartet Typ {typ}"))
        return
    if isinstance(wert, str):
        muster = schema.get("pattern")
        if muster is not None and re.search(muster, wert) is None:
            fehler.append(
                _fehler("schema_violation", pointer, f"passt nicht zu {muster}")
            )
        if "minLength" in schema and len(wert) < schema["minLength"]:
            fehler.append(_fehler("schema_violation", pointer, "Zeichenkette zu kurz"))
        if "maxLength" in schema and len(wert) > schema["maxLength"]:
            fehler.append(_fehler("schema_violation", pointer, "Zeichenkette zu lang"))
    if isinstance(wert, int) and not isinstance(wert, bool):
        if "minimum" in schema and wert < schema["minimum"]:
            fehler.append(_fehler("schema_violation", pointer, "Wert zu klein"))
        if "maximum" in schema and wert > schema["maximum"]:
            fehler.append(_fehler("schema_violation", pointer, "Wert zu gross"))
    if isinstance(wert, list):
        if "minItems" in schema and len(wert) < schema["minItems"]:
            fehler.append(_fehler("schema_violation", pointer, "zu wenige Eintraege"))
        if "maxItems" in schema and len(wert) > schema["maxItems"]:
            fehler.append(_fehler("schema_violation", pointer, "zu viele Eintraege"))
        if "items" in schema:
            for nummer, eintrag in enumerate(wert):
                _pruefe(eintrag, schema["items"], f"{pointer}/{nummer}", fehler)
    if isinstance(wert, dict):
        for name in schema.get("required", []):
            if name not in wert:
                fehler.append(
                    _fehler("schema_violation", f"{pointer}/{name}", "Pflichtfeld fehlt")
                )
        eigenschaften = schema.get("properties", {})
        for name, inhalt in wert.items():
            if name in eigenschaften:
                _pruefe(inhalt, eigenschaften[name], f"{pointer}/{name}", fehler)
            elif schema.get("additionalProperties", True) is False:
                fehler.append(
                    _fehler("unknown_field", f"{pointer}/{name}", "Feld ist nicht erlaubt")
                )


def validiere(daten: Any, schema: dict) -> list[dict]:
    fehler: list[dict] = []
    _pruefe(daten, schema, "$", fehler)
    return fehler


def self_test() -> None:
    schema = {
        "type": "object",
        "additionalProperties": False,
        "required": ["a"],
        "properties": {"a": {"type": "integer", "minimum": 1}},
    }
    assert validiere({"a": 2}, schema) == []
    assert validiere({"a": 0}, schema)[0]["code"] == "schema_violation"
    assert validiere({"a": 1, "b": 2}, schema)[0]["code"] == "unknown_field"
    assert validiere({}, schema)[0]["pointer"] == "$/a"
    assert validiere({"a": True}, schema)[0]["code"] == "schema_violation"
    print("patch_validate: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
