#!/usr/bin/env python3
"""Browser-Smoke-Test für die echte Atlas-Galerie inklusive Framewechsel."""
from __future__ import annotations

import argparse
import time
from pathlib import Path

from playwright.sync_api import TimeoutError as PlaywrightTimeoutError
from playwright.sync_api import sync_playwright


REQUIRED = {
    "grass-wildflower",
    "forest-floor-roots",
    "sand-pebbles",
    "grass-wind",
    "water-glint",
}


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--url", default="http://127.0.0.1:3000/asset-lab")
    parser.add_argument("--output", default="artifacts/visual-asset-lab.png")
    args = parser.parse_args()
    output = Path(args.output)
    output.parent.mkdir(parents=True, exist_ok=True)

    with sync_playwright() as playwright:
        browser = playwright.chromium.launch()
        page = browser.new_page(viewport={"width": 1440, "height": 1000}, device_scale_factor=1)
        try:
            page.goto(args.url, wait_until="networkidle", timeout=30000)
            page.locator(".card").first.wait_for(timeout=15000)
            page.locator("#group").select_option("gelaende")
            ids = set(page.locator(".card .id").all_text_contents())
            missing = REQUIRED - ids
            if missing:
                raise RuntimeError(f"Browser-Galerie zeigt Assets nicht: {', '.join(sorted(missing))}")

            snapshots = {}
            for asset_id in ("grass-wind", "water-glint"):
                card = page.locator(".card").filter(
                    has=page.locator(".id", has_text=asset_id)
                )
                canvas = card.locator("canvas")
                if canvas.count() != 1:
                    raise RuntimeError(f"{asset_id}: animiertes Canvas fehlt")
                first = canvas.evaluate("(node) => node.toDataURL('image/png')")
                time.sleep(0.28)
                deadline = time.monotonic() + 1.2
                second = first
                while time.monotonic() < deadline and second == first:
                    time.sleep(0.025)
                    second = canvas.evaluate("(node) => node.toDataURL('image/png')")
                if first == second:
                    raise RuntimeError(f"{asset_id}: Browser-Frame hat sich nicht geändert")
                snapshots[asset_id] = "animated"

            page.screenshot(path=str(output), full_page=True)
            print(
                "Browser Asset Lab: PASS | "
                f"{len(ids)} Geländezeichnungen | "
                f"{len(snapshots)} Animationen wechseln Frames | {output}"
            )
            return 0
        except (RuntimeError, PlaywrightTimeoutError) as exc:
            print(f"BLOCK: {exc}")
            return 1
        finally:
            browser.close()


if __name__ == "__main__":
    raise SystemExit(main())
