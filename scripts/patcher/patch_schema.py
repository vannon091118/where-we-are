#!/usr/bin/env python3
"""JSON-Schema des Patch-Formats `where-we-are.patch`, Fassung 1.

Das Dokument ist vollstaendig hier definiert und wird von `als_text()`
ausgegeben; es gibt keine externe Schema-Abhaengigkeit.
"""
from __future__ import annotations

import json

MAX_BINARY = 8 * 1024 * 1024
MAX_BASE64 = 4 * ((MAX_BINARY + 2) // 3) + 8
HASH = {"type": "string", "pattern": "^[0-9a-f]{64}$"}
PFAD = {"type": "string", "minLength": 1, "maxLength": 300}
TEXT = {"type": "string", "minLength": 1, "maxLength": 400000}


def _text_op(name: str, mit_diff: bool) -> dict:
    eigenschaften = {
        "op": {"const": name},
        "path": PFAD,
        "base_sha256": HASH,
    }
    pflicht = ["op", "path", "base_sha256"]
    if mit_diff:
        eigenschaften["diff"] = TEXT
        pflicht.append("diff")
    return {
        "type": "object",
        "additionalProperties": False,
        "required": pflicht,
        "properties": eigenschaften,
    }


def _bin_op(name: str) -> dict:
    eigenschaften = {"op": {"const": name}, "path": PFAD, "base_sha256": HASH}
    pflicht = ["op", "path", "base_sha256"]
    if name != "BINARY_DELETE":
        eigenschaften.update(
            {
                "content_base64": {
                    "type": "string",
                    "minLength": 4,
                    "maxLength": MAX_BASE64,
                },
                "content_sha256": HASH,
                "max_bytes": {"type": "integer", "minimum": 1, "maximum": MAX_BINARY},
            }
        )
        pflicht.extend(["content_base64", "content_sha256", "max_bytes"])
    return {
        "type": "object",
        "additionalProperties": False,
        "required": pflicht,
        "properties": eigenschaften,
    }


SCHEMA = {
    "$schema": "https://json-schema.org/draft-07/schema#",
    "$id": "where-we-are.patch/1",
    "title": "where-we-are Patch",
    "type": "object",
    "additionalProperties": False,
    "required": [
        "format",
        "schema_version",
        "id",
        "task",
        "base_revision",
        "created",
        "contracts",
        "checks",
        "operations",
    ],
    "properties": {
        "format": {"const": "where-we-are.patch"},
        "schema_version": {"const": 1},
        "id": {
            "type": "string",
            "pattern": "^[a-z0-9][a-z0-9._-]{2,63}$",
        },
        "task": {"type": "string", "minLength": 8, "maxLength": 500},
        "base_revision": {"type": "string", "pattern": "^[0-9a-f]{40}$"},
        "created": {
            "type": "object",
            "additionalProperties": False,
            "required": ["at", "by"],
            "properties": {
                "at": {
                    "type": "string",
                    "pattern": "^[0-9]{4}-[0-9]{2}-[0-9]{2}T[0-9]{2}:[0-9]{2}:[0-9]{2}Z$",
                },
                "by": {"type": "string", "minLength": 1, "maxLength": 120},
                "tool": {"type": "string", "minLength": 1, "maxLength": 120},
            },
        },
        "contracts": {
            "type": "array",
            "maxItems": 100,
            "items": {"type": "string", "minLength": 1, "maxLength": 300},
        },
        "checks": {
            "type": "array",
            "maxItems": 100,
            "items": {"type": "string", "minLength": 1, "maxLength": 200},
        },
        "operations": {
            "type": "array",
            "minItems": 1,
            "maxItems": 500,
            "items": {
                "oneOf": [
                    _text_op("CREATE", True),
                    _text_op("MODIFY", True),
                    _text_op("DELETE", False),
                    _bin_op("BINARY_ADD"),
                    _bin_op("BINARY_REPLACE"),
                    _bin_op("BINARY_DELETE"),
                ]
            },
        },
    },
}


def dokument() -> dict:
    return SCHEMA


def als_text() -> str:
    return json.dumps(SCHEMA, ensure_ascii=False, indent=2, sort_keys=False) + "\n"


def self_test() -> None:
    text = als_text()
    assert json.loads(text)["properties"]["format"]["const"] == "where-we-are.patch"
    assert len(SCHEMA["properties"]["operations"]["items"]["oneOf"]) == 6
    print("patch_schema: Selbsttest bestanden")


if __name__ == "__main__":
    self_test()
