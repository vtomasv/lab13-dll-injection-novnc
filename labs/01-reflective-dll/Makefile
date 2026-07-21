# ═══════════════════════════════════════════════════════════════════════════════
# LAB 01 — Reflective DLL Injection
# ═══════════════════════════════════════════════════════════════════════════════

CC = gcc
CFLAGS = -Wall -g -O0
LDFLAGS = -ldl

all: payload.so reflective_loader detector

payload.so: payload.c
	@echo "  [BUILD] Compilando payload.so (librería maliciosa simulada)..."
	$(CC) -shared -fPIC -o $@ $< $(CFLAGS)

reflective_loader: reflective_loader.c
	@echo "  [BUILD] Compilando reflective_loader (inyector)..."
	$(CC) -o $@ $< $(CFLAGS) $(LDFLAGS)

detector: detector.c
	@echo "  [BUILD] Compilando detector (herramienta de caza)..."
	$(CC) -o $@ $< $(CFLAGS)

clean:
	rm -f payload.so reflective_loader detector

demo: all
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "  Ejecutando demostración de Reflective DLL Injection..."
	@echo "═══════════════════════════════════════════════════════════════"
	@echo ""
	./reflective_loader ./payload.so

.PHONY: all clean demo
