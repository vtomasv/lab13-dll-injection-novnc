# ═══════════════════════════════════════════════════════════════════════════════
# LAB 05 — Direct Syscalls (EDR Evasion)
# ═══════════════════════════════════════════════════════════════════════════════

CC = gcc
CFLAGS = -Wall -g -O0
NASM = nasm

all: direct_syscalls syscall_stub.o

direct_syscalls: direct_syscalls.c
	@echo "  [BUILD] Compilando demostración de Direct Syscalls..."
	$(CC) -o $@ $< $(CFLAGS)

syscall_stub.o: syscall_stub.asm
	@echo "  [BUILD] Ensamblando syscall stub (NASM)..."
	$(NASM) -f elf64 -o $@ $<

clean:
	rm -f direct_syscalls syscall_stub.o

demo: all
	@echo ""
	@echo "═══════════════════════════════════════════════════════════════"
	@echo "  Ejecutando demostración de Direct Syscalls..."
	@echo "═══════════════════════════════════════════════════════════════"
	@echo ""
	./direct_syscalls

.PHONY: all clean demo
