# ═══════════════════════════════════════════════════════════════════════════════
# LAB 03 — Module Stomping
# ═══════════════════════════════════════════════════════════════════════════════

CC = gcc
CFLAGS = -Wall -g -O0
LDFLAGS = -ldl -lm

all: module_stomping

module_stomping: module_stomping.c
	@echo "  [BUILD] Compilando demostración de Module Stomping..."
	$(CC) -o $@ $< $(CFLAGS) $(LDFLAGS)

clean:
	rm -f module_stomping

demo: all
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "  Ejecutando demostración de Module Stomping..."
	@echo "═══════════════════════════════════════════════════════════════"
	@echo ""
	./module_stomping

detect:
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "  Ejecutando detector de Module Stomping..."
	@echo "═══════════════════════════════════════════════════════════════"
	@echo ""
	python3 stomping_detector.py --demo

.PHONY: all clean demo detect
