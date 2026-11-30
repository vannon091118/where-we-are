PYTHON ?= python3

.PHONY: parity parity-check parity-evidence preflight core

core:
	$(MAKE) -C cpp-core build/libsimcore.so

parity: core
	$(PYTHON) scripts/parity.py --write

parity-check: core
	$(PYTHON) scripts/parity.py --check

parity-evidence: core
	$(PYTHON) scripts/parity.py --write-evidence

preflight:
	$(PYTHON) scripts/preflight.py
