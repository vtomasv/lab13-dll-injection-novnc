# ═══════════════════════════════════════════════════════════════════════════════
# LAB 06 — EDR Unhooking + Sleep Obfuscation
# ═══════════════════════════════════════════════════════════════════════════════

CC = gcc
CFLAGS = -Wall -g -O0
LDFLAGS = -ldl

all: unhooking_demo sleep_monitor

unhooking_demo: unhooking_demo.c
	@echo "  [BUILD] Compilando demostración de Unhooking + Sleep Obfuscation..."
	$(CC) -o $@ $< $(CFLAGS) $(LDFLAGS)

sleep_monitor: sleep_monitor.c
	@echo "  [BUILD] Compilando monitor de Sleep Obfuscation..."
	$(CC) -o $@ $< $(CFLAGS) -lm

clean:
	rm -f unhooking_demo sleep_monitor

demo: all
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "  Ejecutando demostración de Unhooking + Sleep Obfuscation..."
	@echo "═══════════════════════════════════════════════════════════════"
	@echo ""
	./unhooking_demo

monitor: sleep_monitor
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "  Iniciando monitor de Sleep Obfuscation..."
	@echo "═══════════════════════════════════════════════════════════════"
	@echo ""
	sudo ./sleep_monitor

.PHONY: all clean demo monitor
