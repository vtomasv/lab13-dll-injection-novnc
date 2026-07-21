/**
 * ═══════════════════════════════════════════════════════════════════════════════
 * LAB 05 — EVASIÓN DE EDR: DIRECT SYSCALLS
 * ═══════════════════════════════════════════════════════════════════════════════
 * 
 * CONCEPTO:
 *   Los EDR hookean ntdll.dll en user-mode para interceptar llamadas al kernel.
 *   Direct Syscalls bypasean estos hooks ejecutando la instrucción SYSCALL
 *   directamente, sin pasar por ntdll.dll.
 *
 * FLUJO NORMAL (con EDR):
 *   Programa → ntdll!NtAllocateVirtualMemory → [EDR HOOK] → kernel
 *
 * FLUJO CON DIRECT SYSCALLS:
 *   Programa → instrucción SYSCALL directa → kernel (bypasea EDR)
 *
 * HERRAMIENTAS DEL ATACANTE:
 *   • SysWhispers3: genera stubs en compile-time
 *   • HellsGate: resuelve SSN dinámicamente
 *   • RecycledGate: usa syscall de otra función
 *
 * DETECCIÓN:
 *   • Syscall desde región fuera de ntdll → sospechoso
 *   • ETW (Event Tracing for Windows) a nivel kernel
 *
 * NOTA: Simulación educativa en Linux usando syscall() directa vs glibc
 * ═══════════════════════════════════════════════════════════════════════════════
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <errno.h>

#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE    "\033[1;34m"
#define MAGENTA "\033[1;35m"
#define CYAN    "\033[1;36m"
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define DIM     "\033[2m"

void print_banner() {
    printf(CYAN);
    printf("╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║       DIRECT SYSCALLS — Evasión de EDR                         ║\n");
    printf("║       Bypass de hooks en ntdll.dll / libc                      ║\n");
    printf("║       MAR404 — Cacería de Amenazas (Threat Hunter)             ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    printf(RESET "\n");
}

void explain_edr_hooks() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  TEORÍA: ¿Cómo hookea un EDR?\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    printf("  " CYAN "Flujo NORMAL de una llamada al sistema (Windows):" RESET "\n\n");
    printf("  ┌──────────────┐    ┌──────────────┐    ┌──────────────┐\n");
    printf("  │  Programa    │───▶│  ntdll.dll   │───▶│   Kernel     │\n");
    printf("  │  (malware)   │    │  (user-mode) │    │   (ring 0)   │\n");
    printf("  └──────────────┘    └──────────────┘    └──────────────┘\n");
    printf("\n");
    
    printf("  " RED "Flujo CON EDR HOOKING:" RESET "\n\n");
    printf("  ┌──────────────┐    ┌──────────────┐    ┌──────────────┐    ┌──────────┐\n");
    printf("  │  Programa    │───▶│  ntdll.dll   │───▶│  " RED "EDR HOOK" RESET "   │───▶│  Kernel  │\n");
    printf("  │  (malware)   │    │  " RED "PARCHEADA" RESET "  │    │  (analiza) │    │          │\n");
    printf("  └──────────────┘    └──────────────┘    └──────────────┘    └──────────┘\n");
    printf("\n");
    printf("  " BLUE "[INFO]" RESET " El EDR reemplaza los primeros bytes de funciones en ntdll.dll:\n\n");
    
    printf("  " GREEN "ntdll!NtAllocateVirtualMemory ORIGINAL:" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ 4C 8B D1          mov r10, rcx                             │\n");
    printf("  │ B8 18 00 00 00    mov eax, 0x18    ; SSN (Syscall Number)  │\n");
    printf("  │ 0F 05             syscall                                   │\n");
    printf("  │ C3                ret                                       │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n");
    printf("\n");
    
    printf("  " RED "ntdll!NtAllocateVirtualMemory HOOKEADA por EDR:" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ " RED "E9 XX XX XX XX" RESET "    jmp EDR_hook_NtAllocateVirtualMemory  │\n");
    printf("  │ " DIM "90 90 90 90 90    nop (padding)" RESET "                          │\n");
    printf("  │ " DIM "..." RESET "                                                      │\n");
    printf("  │ ; EDR analiza parámetros, decide si permitir               │\n");
    printf("  │ ; Si OK → ejecuta syscall original                         │\n");
    printf("  │ ; Si MAL → bloquea y alerta                                │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n");
    printf("\n");
}

void demonstrate_direct_syscall() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  DEMOSTRACIÓN: Direct Syscall vs Normal Call\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    // Método 1: Llamada NORMAL (a través de glibc/ntdll)
    printf(YELLOW "  [MÉTODO 1]" RESET " Llamada NORMAL (via glibc — equivalente a ntdll)\n");
    printf("  " DIM "  → El EDR interceptaría esta llamada" RESET "\n\n");
    
    printf("  Ejecutando: mmap(NULL, 4096, PROT_RWX, MAP_ANON|MAP_PRIVATE, -1, 0)\n");
    
    void *normal_mem = mmap(NULL, 4096, 
                            PROT_READ | PROT_WRITE | PROT_EXEC,
                            MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    
    if (normal_mem != MAP_FAILED) {
        printf("  Resultado: " GREEN "Éxito" RESET " — Memoria en %p\n", normal_mem);
        printf("  " RED "⚠ EDR:" RESET " Esta llamada pasó por glibc → " RED "DETECTADA" RESET "\n");
        printf("  " BLUE "Trace:" RESET " programa → glibc:mmap() → [EDR hook] → sys_mmap\n");
        munmap(normal_mem, 4096);
    }
    
    printf("\n");
    
    // Método 2: DIRECT SYSCALL (bypasea glibc/ntdll)
    printf(YELLOW "  [MÉTODO 2]" RESET " DIRECT SYSCALL (bypasea glibc — equivalente a bypasear ntdll)\n");
    printf("  " DIM "  → El EDR NO intercepta esta llamada" RESET "\n\n");
    
    printf("  Ejecutando: syscall(SYS_mmap, NULL, 4096, RWX, MAP_ANON|MAP_PRIVATE, -1, 0)\n");
    
    // Direct syscall en Linux (equivalente conceptual a direct syscall en Windows)
    void *direct_mem = (void*)syscall(SYS_mmap, NULL, 4096,
                                       PROT_READ | PROT_WRITE | PROT_EXEC,
                                       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    
    if (direct_mem != MAP_FAILED) {
        printf("  Resultado: " GREEN "Éxito" RESET " — Memoria en %p\n", direct_mem);
        printf("  " GREEN "✓ EDR:" RESET " Esta llamada NO pasó por glibc → " GREEN "NO DETECTADA" RESET "\n");
        printf("  " BLUE "Trace:" RESET " programa → " RED "SYSCALL directa" RESET " → sys_mmap (sin intermediarios)\n");
        syscall(SYS_munmap, direct_mem, 4096);
    }
    
    printf("\n");
    
    // Mostrar la diferencia en assembly
    printf(CYAN "  ─── Comparación en Assembly (x86-64) ───\n" RESET);
    printf("\n");
    printf("  " GREEN "Windows — Direct Syscall para NtAllocateVirtualMemory:" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ ; SysWhispers3 generated stub                               │\n");
    printf("  │ NtAllocateVirtualMemory PROC                                │\n");
    printf("  │     mov r10, rcx          ; primer argumento                │\n");
    printf("  │     mov eax, 18h          ; SSN (System Service Number)     │\n");
    printf("  │     syscall               ; llamada directa al kernel       │\n");
    printf("  │     ret                                                     │\n");
    printf("  │ NtAllocateVirtualMemory ENDP                                │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n");
    printf("\n");
    printf("  " GREEN "Linux — Direct Syscall equivalente:" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ ; sys_mmap direct (syscall number 9 en x86-64 Linux)        │\n");
    printf("  │ mov rax, 9               ; __NR_mmap                        │\n");
    printf("  │ mov rdi, 0               ; addr = NULL                      │\n");
    printf("  │ mov rsi, 4096            ; length                           │\n");
    printf("  │ mov rdx, 7               ; prot = RWX                       │\n");
    printf("  │ mov r10, 0x22            ; flags = MAP_PRIVATE|MAP_ANON     │\n");
    printf("  │ mov r8, -1               ; fd = -1                          │\n");
    printf("  │ mov r9, 0                ; offset = 0                       │\n");
    printf("  │ syscall                                                     │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n");
    printf("\n");
}

void show_tools() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  HERRAMIENTAS DEL ATACANTE\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    printf("  " MAGENTA "1. SysWhispers3" RESET " (Compile-time)\n");
    printf("     ├── Genera stubs de syscall en tiempo de compilación\n");
    printf("     ├── Resuelve SSN estáticamente\n");
    printf("     ├── Soporta: Random syscall jumps, egg-hunter\n");
    printf("     └── GitHub: jthuraisamy/SysWhispers3\n\n");
    
    printf("  " MAGENTA "2. HellsGate" RESET " (Runtime)\n");
    printf("     ├── Resuelve SSN dinámicamente en runtime\n");
    printf("     ├── Lee los bytes de ntdll.dll para extraer el SSN\n");
    printf("     ├── Funciona incluso si ntdll está parcheada\n");
    printf("     └── Busca el patrón: 4C 8B D1 B8 XX 00 00 00\n\n");
    
    printf("  " MAGENTA "3. RecycledGate" RESET " (Indirect Syscall)\n");
    printf("     ├── No ejecuta SYSCALL desde su propio código\n");
    printf("     ├── Salta a la instrucción SYSCALL de OTRA función en ntdll\n");
    printf("     ├── El RIP apunta a ntdll durante el syscall\n");
    printf("     └── Evade: 'syscall desde fuera de ntdll' detection\n\n");
    
    printf("  " CYAN "Evolución de las técnicas:" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ 2020: Direct Syscalls (SysWhispers)                         │\n");
    printf("  │   └→ Detección: syscall desde fuera de ntdll               │\n");
    printf("  │ 2021: Indirect Syscalls (RecycledGate)                      │\n");
    printf("  │   └→ Detección: call stack analysis                        │\n");
    printf("  │ 2022: HellsGate + Halo's Gate (dynamic SSN)                │\n");
    printf("  │   └→ Detección: ETW + kernel callbacks                     │\n");
    printf("  │ 2023-2025: Combinación + Stack Spoofing                     │\n");
    printf("  │   └→ Detección: Hardware breakpoints + hypervisor           │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n");
    printf("\n");
}

void show_detection() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  DETECCIÓN DE DIRECT SYSCALLS\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    printf("  " GREEN "1. Verificar origen del SYSCALL:" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ Si RIP durante syscall NO está en ntdll.dll:                │\n");
    printf("  │   → SOSPECHOSO (Direct Syscall)                             │\n");
    printf("  │                                                             │\n");
    printf("  │ Implementación:                                             │\n");
    printf("  │   • InstrumentationCallback (Windows)                       │\n");
    printf("  │   • Kernel callback en syscall entry                        │\n");
    printf("  │   • Hardware breakpoint en instrucción SYSCALL              │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n\n");
    
    printf("  " GREEN "2. ETW (Event Tracing for Windows):" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ # Monitorear syscalls a nivel kernel                         │\n");
    printf("  │ Microsoft-Windows-Threat-Intelligence provider               │\n");
    printf("  │ → Reporta allocaciones de memoria RWX                       │\n");
    printf("  │ → No puede ser bypasseado desde user-mode                   │\n");
    printf("  │                                                             │\n");
    printf("  │ # Linux equivalent:                                          │\n");
    printf("  │ # eBPF tracepoint en sys_enter                              │\n");
    printf("  │ bpftrace -e 'tracepoint:raw_syscalls:sys_enter              │\n");
    printf("  │   /args->id == 9/ { printf(\"mmap from %%s\\n\", comm); }'     │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n\n");
    
    printf("  " GREEN "3. Call Stack Analysis:" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ Stack normal:                                                │\n");
    printf("  │   ntdll!NtAllocateVirtualMemory                             │\n");
    printf("  │   kernelbase!VirtualAlloc                                    │\n");
    printf("  │   programa.exe!main                                          │\n");
    printf("  │                                                             │\n");
    printf("  │ Stack con Direct Syscall:                                    │\n");
    printf("  │   " RED "programa.exe!syscall_stub" RESET "  ← SOSPECHOSO (no ntdll)       │\n");
    printf("  │   programa.exe!main                                          │\n");
    printf("  │                                                             │\n");
    printf("  │ → Si el frame más bajo NO es ntdll → Direct Syscall         │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n\n");
    
    // Demostración práctica con strace
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  DEMOSTRACIÓN: Detectar syscalls con strace/ltrace\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    printf("  " YELLOW "[HUNTER TIP]" RESET " En Linux, strace muestra TODAS las syscalls:\n\n");
    printf("  $ strace -f -e trace=mmap,mprotect ./suspicious_binary\n");
    printf("  " DIM "  mmap(NULL, 4096, PROT_READ|PROT_WRITE|PROT_EXEC, ...) = 0x7f..." RESET "\n");
    printf("  " RED "  ↑ Región RWX = sospechoso" RESET "\n\n");
    printf("  " YELLOW "[HUNTER TIP]" RESET " ltrace muestra llamadas a librería:\n\n");
    printf("  $ ltrace ./suspicious_binary\n");
    printf("  " DIM "  Si NO aparece mmap() en ltrace pero SÍ en strace:" RESET "\n");
    printf("  " RED "  → El programa usa DIRECT SYSCALL (bypasea glibc)" RESET "\n\n");
}

int main() {
    print_banner();
    explain_edr_hooks();
    demonstrate_direct_syscall();
    show_tools();
    show_detection();
    
    printf(CYAN "  ═══ CONCLUSIÓN ═══\n" RESET);
    printf("  Direct Syscalls son la base de la evasión moderna de EDR:\n");
    printf("  • Bypasean hooks en ntdll.dll/glibc completamente\n");
    printf("  • Son difíciles de detectar desde user-mode\n");
    printf("  • La defensa requiere: ETW kernel-level + call stack analysis\n");
    printf("  • Evolución: Direct → Indirect → Stack Spoofing\n\n");
    
    return 0;
}
