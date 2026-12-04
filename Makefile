PYTHON ?= python3

.PHONY: parity parity-check parity-evidence preflight gate hooks audit core ux-playtest host-live js-kette patch-search patch-index patch-check patch-check-vm patch-check-native patch-apply patch-doctor board board-check linie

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

board-check:
	node .agents_factory/ci/board.mjs --pruefen

board:
	node .agents_factory/ci/board.mjs --liste

patch-search:
	$(PYTHON) scripts/patcher/search_cli.py --query "$(QUERY)"

patch-index:
	$(PYTHON) scripts/patcher/search_cli.py --index

stempel:
	git add -A
	$(PYTHON) scripts/preflight_run_evidence.py --stempel
	git add -A
	$(PYTHON) scripts/patcher/bundle_bauen.py
	git add -A

gate: core
	bash scripts/ci_lokal.sh

# Eine Linie: Gate fahren und danach die Abnahme gegen die echte Note. Kein
# zweiter Weg, keine Auswahl.
linie:
	bash scripts/ci_lokal.sh
	$(PYTHON) scripts/audit_abnahme.py --abnahme pr

patch-check:
	$(PYTHON) scripts/patcher/patch_check.py --mode static --patch "$(PATCH)"

patch-check-vm:
	$(PYTHON) scripts/patcher/patch_check.py --mode vm --patch "$(PATCH)"

patch-check-native:
	$(PYTHON) scripts/patcher/patch_check.py --mode native --patch "$(PATCH)"

patch-apply:
	$(PYTHON) scripts/patcher/patch_apply.py --patch "$(PATCH)"

patch-doctor:
	$(PYTHON) scripts/patcher/patch_doctor.py
