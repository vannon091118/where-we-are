PYTHON ?= python3

.PHONY: parity parity-check parity-evidence preflight gate hooks audit core ux-playtest host-live js-kette

core:
	$(MAKE) -C cpp-core build/libsimcore.so

parity: core
	$(PYTHON) scripts/parity.py --write

parity-check: core
	$(PYTHON) scripts/parity.py --check

parity-evidence: core
	$(PYTHON) scripts/parity.py --write-evidence

golden: core
	$(PYTHON) scripts/golden.py --write

golden-check: core
	$(PYTHON) scripts/golden.py --check

redteam:
	$(PYTHON) scripts/redteam.py

redteam-part:
	$(PYTHON) scripts/redteam.py --part $(PART)

redteam-mutation:
	$(PYTHON) scripts/redteam.py --mutation-only

draw-parity:
	$(PYTHON) scripts/verify_draw_parity.py

draw-parity-tamper:
	$(PYTHON) scripts/verify_draw_parity.py --tamper

ux-playtest:
	$(PYTHON) scripts/verify_ux.py

host-live:
	$(PYTHON) scripts/verify_host_live.py

preflight:
	$(PYTHON) scripts/preflight.py

js-kette: core
	node scripts/js_kette/run.mjs

hooks:
	node .agents_factory/ci/run.mjs --init

audit:
	$(PYTHON) scripts/audit_pruefen.py

gate: core
	$(PYTHON) scripts/preflight.py
	$(PYTHON) scripts/parity.py --check
	$(PYTHON) scripts/golden.py --check
