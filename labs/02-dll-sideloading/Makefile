# ═══════════════════════════════════════════════════════════════════════════════
# LAB 02 — DLL Side-Loading (T1574.002)
# ═══════════════════════════════════════════════════════════════════════════════

CC = gcc
CFLAGS = -Wall -g -O0
LDFLAGS = -ldl

all: libversion_malicious.so sideload_demo

libversion_malicious.so: libversion_malicious.c
	@echo "  [BUILD] Compilando version.dll maliciosa (libversion_malicious.so)..."
	$(CC) -shared -fPIC -o $@ $< $(CFLAGS)

sideload_demo: sideload_demo.c
	@echo "  [BUILD] Compilando simulador de OneDriveUpdater..."
	$(CC) -o $@ $< $(CFLAGS) $(LDFLAGS)

clean:
	rm -f libversion_malicious.so sideload_demo

demo: all
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "  Ejecutando demostración de DLL Side-Loading..."
	@echo "═══════════════════════════════════════════════════════════════"
	@echo ""
	./sideload_demo

detect: all
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "  Ejecutando detector de Side-Loading..."
	@echo "═══════════════════════════════════════════════════════════════"
	@echo ""
	bash sideload_detector.sh

.PHONY: all clean demo detect
