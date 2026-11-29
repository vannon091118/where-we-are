"""Weltalter: die Jahresrechnung des C-Kerns als Lesart für die Seite.

Die Seite rechnet keine Bevölkerung, keine Kriege und keine Gründungen nach.
Sie fragt `simcore_cli` nach einer Spur und zeigt nur, was dort steht.
"""
from __future__ import annotations

from seed import seed_script
from snapshot import run_script

# Alle vier Langzeitmodule: Umwelt, Fraktionen, NSCs und Karawanen.
ALL_MODULES = 15
MAX_YEARS = 1000


def _state(seed: int) -> tuple[dict, str | None]:
    answers, problem = run_script(seed_script(seed) + ["state"])
    if problem:
        return {}, problem
    state = next((item for item in reversed(answers) if "tick" in item), {})
    return state, None


def world_age(seed: int, years: int) -> dict:
    """Eine Spur vom Beginn der Vorgeschichte bis zum gewählten Jahr.

    `years` ist die Zahl der zusätzlichen Jahre. Die Spur beginnt hinter der
    Vorgeschichte, weil der Kern dort den bereits ausgespielten Weltzustand
    weiterrechnet. `traceDigest` ist die Prüfsumme des Kerns, keine Seitenzahl.
    """
    state, problem = _state(seed)
    if problem:
        return {"error": problem}
    world = state.get("world") or {}
    start = int(world.get("year") or 0)
    if not start:
        return {"error": "Der Kern liefert kein Startjahr."}

    limit = min(max(1, years), MAX_YEARS)
    answers, problem = run_script(
        seed_script(seed)
        + [f"longterm_trace {start} {years} {ALL_MODULES} 0 {limit}"]
    )
    if problem:
        return {"error": problem}
    answer = next((item for item in reversed(answers) if "longterm" in item), {})
    if not answer:
        return {"error": "Der Kern liefert keine Langzeitbilanz."}

    summary = answer["longterm"]
    trace = answer.get("trace") or {}
    records = trace.get("records") or []
    return {
        "seed": seed,
        "startYear": int(summary.get("startYear") or start),
        "endYear": int(summary.get("endYear") or start),
        "yearsRun": int(summary.get("yearsRun") or 0),
        "modules": int(summary.get("modules") or ALL_MODULES),
        "summary": summary,
        "records": records,
        "written": int(trace.get("written") or 0),
        "traceDigest": summary.get("traceDigest") or "",
        "prelude": world.get("history") or [],
    }
