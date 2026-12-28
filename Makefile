SHELL := /bin/sh
GX_ROOT ?= /usr
GX_VGA ?= $(GX_ROOT)/share/seabios/vgabios-stdvga.bin
export GX_ROOT GX_VGA
PYTHON ?= python3
EFI_FLAGS = -DGNU_EFI_USE_MS_ABI -I"$(GX_ROOT)/include/efi" -I"$(GX_ROOT)/include/efi/x86_64" -fshort-wchar -maccumulate-outgoing-args
.NOTPARALLEL:
.PHONY: test config render unbound local verify serial graphics vm index
test: config
	$(PYTHON) test_config.py
	$(CC) -Wall -O2 simulate.c -o build/cold
	$(CC) -Wall -O2 test-retained.c -o build/warm
	$(CC) -Wall -O2 $(EFI_FLAGS) test_art.c -o build/art
	build/cold
	build/warm
	build/art
config:
	$(PYTHON) presets.py
render: config
	$(PYTHON) ui.py
unbound: render
	$(PYTHON) mkid.py unbound
	sh src/build.sh "$(GX_ROOT)" "$(CURDIR)/build"
local: render
	$(PYTHON) mkid.py local
	sh src/build.sh "$(GX_ROOT)" "$(CURDIR)/build/local"
serial: unbound
	$(PYTHON) -u qtest.py
graphics: unbound
	$(PYTHON) -u graphics.py
vm: serial graphics
verify:
	$(PYTHON) analysis/verify.py
index:
	$(PYTHON) analysis/index.py

.PHONY: prepare research probe
prepare:
	$(PYTHON) tools/prepare.py
research:
	$(PYTHON) tools/prepare.py --research
	$(MAKE) index verify
probe:
	sh analysis/diagnostic/build.sh "$(GX_ROOT)" "$(CURDIR)/build/probe"

.PHONY: pages
pages:
	$(PYTHON) site/build.py
