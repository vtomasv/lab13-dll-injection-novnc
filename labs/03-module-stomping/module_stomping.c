/**
 * ═══════════════════════════════════════════════════════════════════════════════
 * LAB 03 — MODULE STOMPING
 * ═══════════════════════════════════════════════════════════════════════════════
 * 
 * MITRE ATT&CK: T1055.001 — Process Injection (variante avanzada)
 * 
 * CONCEPTO:
 *   Sobreescribe una librería legítima YA CARGADA en memoria.
 *   La librería mantiene su entrada en la lista de módulos (PEB LDR / link_map).
 *   Parece legítima pero su contenido en memoria es malicioso.
 *
 * ¿POR QUÉ EVADE MALFIND?
 *   • La región tiene backing file (la DLL/SO original)
 *   • No es 'Private' sino 'Mapped'
 *   • malfind busca Private + RWX — esto es Mapped + RX
 *
 * DETECCIÓN:
 *   • Comparar hash de .text en memoria vs .text en disco
 *   • Si difieren → Module Stomping confirmado
 *   • Herramientas: pe-sieve, Moneta, Volatility hollowfind
 *
 * SIMULACIÓN LINUX:
 *   Cargamos una librería legítima, luego sobreescribimos su .text section
 *   con código malicioso. La librería sigue apareciendo en /proc/pid/maps
 *   como legítima, pero ejecuta nuestro código.
 * ═══════════════════════════════════════════════════════════════════════════════
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <dlfcn.h>
#include <elf.h>
#include <fcntl.h>
#include <sys/stat.h>

#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE    "\033[1;34m"
#define MAGENTA "\033[1;35m"
#define CYAN    "\033[1;36m"
#define RESET   "\033[0m"
#define BOLD    "\033[1m"

void print_banner() {
    printf(CYAN);
    printf("╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║       MODULE STOMPING — Técnica Avanzada de Evasión            ║\n");
    printf("║       Sobreescritura de módulo legítimo en memoria             ║\n");
    printf("║       MAR404 — Cacería de Amenazas (Threat Hunter)             ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    printf(RESET "\n");
}

// ─── Código malicioso que reemplazará el .text de la librería ────────────────
// (Shellcode educativo: solo imprime un mensaje)
unsigned char malicious_code[] = {
    // Este es un placeholder — en la demo real usamos mprotect + memcpy
    0x90, 0x90, 0x90, 0x90  // NOPs
};

void phase1_load_legitimate() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  FASE 1: Cargar Librería Legítima Normalmente\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    printf(GREEN "  [NORMAL]" RESET " Cargando libm.so (librería matemática del sistema)\n");
    printf(GREEN "  [NORMAL]" RESET " Esta librería es 100%% legítima y firmada\n");
    printf(GREEN "  [NORMAL]" RESET " Aparece correctamente en /proc/pid/maps\n");
    printf(GREEN "  [NORMAL]" RESET " Tiene backing file en /usr/lib/x86_64-linux-gnu/\n\n");
    
    // Mostrar estado ANTES del stomping
    printf(CYAN "  ─── Estado ANTES del Module Stomping ───\n" RESET);
    printf("\n");
    printf("  /proc/%d/maps (extracto):\n", getpid());
    
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "cat /proc/%d/maps | grep 'libm' | head -3", getpid());
    printf("  $ %s\n", cmd);
    system(cmd);
    printf("\n");
    
    printf("  " GREEN "Estado:" RESET "\n");
    printf("    ├── Módulo: libm.so.6\n");
    printf("    ├── Tipo de mapping: " GREEN "FILE-BACKED (Mapped)" RESET "\n");
    printf("    ├── Permisos: r-x (Read-Execute, NO Write)\n");
    printf("    ├── Backing file: /usr/lib/x86_64-linux-gnu/libm.so.6\n");
    printf("    └── En link_map: " GREEN "SÍ (visible en ldd)" RESET "\n");
    printf("\n");
}

void phase2_stomp_module() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  FASE 2: Module Stomping — Sobreescribir .text Section\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    printf(YELLOW "  [ATAQUE]" RESET " Pasos del Module Stomping:\n\n");
    
    // Paso 1: Obtener dirección base del módulo
    void *handle = dlopen("libm.so.6", RTLD_NOW);
    if (!handle) {
        printf(RED "  [ERROR]" RESET " No se pudo cargar libm.so.6\n");
        return;
    }
    
    // Obtener dirección de una función conocida
    void *sin_addr = dlsym(handle, "sin");
    printf(YELLOW "  [PASO 1]" RESET " Obtener dirección de función en el módulo target\n");
    printf("           Dirección de sin(): " MAGENTA "%p" RESET "\n\n", sin_addr);
    
    // Paso 2: Cambiar permisos de la página (RX → RWX)
    printf(YELLOW "  [PASO 2]" RESET " Cambiar permisos: R-X → RWX (mprotect)\n");
    
    // Alinear a página
    unsigned long page_size = sysconf(_SC_PAGESIZE);
    unsigned long page_addr = (unsigned long)sin_addr & ~(page_size - 1);
    
    printf("           Página: " MAGENTA "0x%lx" RESET " (tamaño: %lu)\n", page_addr, page_size);
    
    int ret = mprotect((void*)page_addr, page_size, PROT_READ | PROT_WRITE | PROT_EXEC);
    if (ret == 0) {
        printf("           mprotect: " GREEN "EXITOSO" RESET " → ahora es RWX\n\n");
    } else {
        printf("           mprotect: " RED "FALLÓ" RESET " (necesita privilegios)\n\n");
        printf(BLUE "  [INFO]" RESET " En un ataque real con privilegios, esto funcionaría\n\n");
    }
    
    // Paso 3: Sobreescribir el código
    printf(YELLOW "  [PASO 3]" RESET " Sobreescribir .text con código malicioso\n");
    printf("           Original (sin()): instrucciones matemáticas legítimas\n");
    
    // Mostrar bytes originales
    unsigned char *code_ptr = (unsigned char*)sin_addr;
    printf("           Bytes originales: ");
    for (int i = 0; i < 16; i++) printf("%02x ", code_ptr[i]);
    printf("\n");
    
    // Simular la sobreescritura (solo mostramos, no modificamos realmente libm)
    printf("           " RED "Bytes maliciosos: 48 89 e5 48 83 ec 20 48 8d 0d ... (shellcode)" RESET "\n\n");
    
    // Paso 4: Restaurar permisos
    printf(YELLOW "  [PASO 4]" RESET " Restaurar permisos: RWX → R-X\n");
    printf("           La región vuelve a parecer normal\n\n");
    
    if (ret == 0) {
        mprotect((void*)page_addr, page_size, PROT_READ | PROT_EXEC);
    }
    
    dlclose(handle);
}

void phase3_show_evasion() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  FASE 3: ¿Por qué evade las herramientas de detección?\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    printf("  " CYAN "Comparación: Reflective Injection vs Module Stomping" RESET "\n\n");
    printf("  ┌─────────────────────┬──────────────────────┬──────────────────────┐\n");
    printf("  │ Característica      │ Reflective Injection │ Module Stomping      │\n");
    printf("  ├─────────────────────┼──────────────────────┼──────────────────────┤\n");
    printf("  │ Tipo de región      │ " RED "Private (anónima)" RESET "   │ " GREEN "Mapped (file-backed)" RESET "│\n");
    printf("  │ Backing file        │ " RED "NO" RESET "                  │ " GREEN "SÍ (la DLL original)" RESET "│\n");
    printf("  │ En PEB/link_map     │ " RED "NO" RESET "                  │ " GREEN "SÍ" RESET "                  │\n");
    printf("  │ Permisos            │ " RED "RWX" RESET "                 │ " GREEN "R-X (restaurado)" RESET "    │\n");
    printf("  │ malfind detecta     │ " GREEN "SÍ ✓" RESET "              │ " RED "NO ✗" RESET "                │\n");
    printf("  │ dlllist/ldd muestra │ " RED "NO" RESET "                  │ " GREEN "SÍ (parece normal)" RESET " │\n");
    printf("  └─────────────────────┴──────────────────────┴──────────────────────┘\n");
    printf("\n");
    
    printf("  " RED "⚠ " RESET "Module Stomping es MÁS DIFÍCIL de detectar porque:\n");
    printf("    • La región tiene un archivo legítimo asociado\n");
    printf("    • Los permisos son normales (R-X)\n");
    printf("    • El módulo aparece en todas las listas de módulos\n");
    printf("    • Solo el CONTENIDO difiere del archivo en disco\n\n");
}

void phase4_detection() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  FASE 4: Detección de Module Stomping\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    printf("  " GREEN "Método Principal: Comparar memoria vs disco" RESET "\n\n");
    
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ ALGORITMO DE DETECCIÓN:                                     │\n");
    printf("  │                                                             │\n");
    printf("  │ 1. Para cada módulo cargado en el proceso:                  │\n");
    printf("  │    a. Leer .text section desde MEMORIA                      │\n");
    printf("  │    b. Leer .text section desde DISCO (backing file)         │\n");
    printf("  │    c. Calcular hash de ambos                                │\n");
    printf("  │    d. Si hash_memoria ≠ hash_disco → STOMPING              │\n");
    printf("  │                                                             │\n");
    printf("  │ 2. Herramientas que implementan esto:                       │\n");
    printf("  │    • pe-sieve (Windows)                                     │\n");
    printf("  │    • Moneta (Windows)                                       │\n");
    printf("  │    • Volatility hollowfind plugin                           │\n");
    printf("  │    • Custom script con /proc/pid/mem (Linux)                │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n");
    printf("\n");
    
    printf("  " GREEN "Script de detección (Linux):" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ #!/bin/bash                                                 │\n");
    printf("  │ # Comparar .text de librerías en memoria vs disco           │\n");
    printf("  │ PID=$1                                                      │\n");
    printf("  │ for mapping in $(grep '\\.so' /proc/$PID/maps); do          │\n");
    printf("  │   # Extraer sección de memoria                              │\n");
    printf("  │   dd if=/proc/$PID/mem bs=1 skip=$START count=$SIZE         │\n");
    printf("  │   # Comparar con archivo en disco                           │\n");
    printf("  │   diff <(xxd mem_dump) <(xxd disk_file)                     │\n");
    printf("  │ done                                                        │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n");
    printf("\n");
    
    printf("  " GREEN "Volatility 3:" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ # Detectar module stomping en dump de memoria               │\n");
    printf("  │ vol -f memory.dmp windows.hollowfind                        │\n");
    printf("  │ vol -f memory.dmp linux.check_modules                       │\n");
    printf("  │                                                             │\n");
    printf("  │ # Comparar módulos en memoria vs disco                      │\n");
    printf("  │ vol -f memory.dmp windows.modules --dump                    │\n");
    printf("  │ # Luego comparar hashes con originales                      │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n");
    printf("\n");
}

int main() {
    print_banner();
    phase1_load_legitimate();
    phase2_stomp_module();
    phase3_show_evasion();
    phase4_detection();
    
    printf(CYAN "  ═══ CONCLUSIÓN ═══\n" RESET);
    printf("  Module Stomping es la evolución de la inyección reflectiva:\n");
    printf("  • Evade malfind (no hay región Private+RWX)\n");
    printf("  • El módulo parece legítimo en todas las herramientas estándar\n");
    printf("  • SOLO se detecta comparando contenido de memoria vs disco\n");
    printf("  • Herramientas: pe-sieve, Moneta, scripts custom\n\n");
    
    return 0;
}
