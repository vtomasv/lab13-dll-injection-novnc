/**
 * ═══════════════════════════════════════════════════════════════════════════════
 * LAB 01 — REFLECTIVE DLL INJECTION (Simulación Educativa)
 * ═══════════════════════════════════════════════════════════════════════════════
 * 
 * MITRE ATT&CK: T1055.001 — Process Injection: Dynamic-link Library Injection
 * 
 * CONCEPTO:
 *   Una DLL reflectiva se carga a sí misma en memoria sin usar LoadLibrary().
 *   No aparece en la lista de módulos cargados del proceso (PEB LDR).
 *   Es completamente residente en memoria — no toca disco.
 *
 * FLUJO TÉCNICO:
 *   1. Shellcode inyectado en proceso target (mmap + memcpy en Linux)
 *   2. Shellcode contiene un loader personalizado
 *   3. Loader parsea ELF/PE headers de la librería en memoria
 *   4. Resuelve símbolos manualmente (equivalente a GetProcAddress)
 *   5. Ejecuta el entry point sin registro en /proc/pid/maps (idealmente)
 *
 * USADO POR: Cobalt Strike, Metasploit, Brute Ratel, Sliver, Havoc
 *
 * NOTA: Este es código EDUCATIVO. Simula el concepto en Linux usando
 *       shared objects (.so) y técnicas equivalentes.
 * ═══════════════════════════════════════════════════════════════════════════════
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <dlfcn.h>
#include <elf.h>
#include <fcntl.h>

// ─── Colores para output visual ─────────────────────────────────────────────
#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE    "\033[1;34m"
#define MAGENTA "\033[1;35m"
#define CYAN    "\033[1;36m"
#define RESET   "\033[0m"
#define BOLD    "\033[1m"

// ─── Banner ──────────────────────────────────────────────────────────────────
void print_banner() {
    printf(CYAN);
    printf("╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║       REFLECTIVE DLL INJECTION — Simulación Educativa          ║\n");
    printf("║       MITRE ATT&CK: T1055.001                                  ║\n");
    printf("║       MAR404 — Cacería de Amenazas (Threat Hunter)             ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    printf(RESET "\n");
}

// ─── Estructura para simular PE/ELF en memoria ──────────────────────────────
typedef struct {
    void *base_address;
    size_t size;
    int is_loaded;
    char name[256];
} ReflectiveModule;

// ─── Paso 1: Leer la librería compartida desde disco ─────────────────────────
unsigned char* read_library(const char *path, size_t *size) {
    printf(YELLOW "  [PASO 1] " RESET "Leyendo librería desde disco: %s\n", path);
    
    FILE *f = fopen(path, "rb");
    if (!f) {
        printf(RED "  [ERROR] " RESET "No se pudo abrir: %s\n", path);
        return NULL;
    }
    
    fseek(f, 0, SEEK_END);
    *size = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    unsigned char *buffer = malloc(*size);
    fread(buffer, 1, *size, f);
    fclose(f);
    
    printf(GREEN "  [✓] " RESET "Librería leída: %zu bytes\n", *size);
    printf(BLUE "  [INFO] " RESET "Magic bytes: %02x %02x %02x %02x",
           buffer[0], buffer[1], buffer[2], buffer[3]);
    
    if (buffer[0] == 0x7f && buffer[1] == 'E' && buffer[2] == 'L' && buffer[3] == 'F') {
        printf(" → " GREEN "ELF válido ✓\n" RESET);
    } else {
        printf(" → " RED "No es ELF\n" RESET);
    }
    
    return buffer;
}

// ─── Paso 2: Asignar memoria ejecutable (simula VirtualAllocEx) ──────────────
void* allocate_rwx_memory(size_t size) {
    printf(YELLOW "\n  [PASO 2] " RESET "Asignando memoria RWX (simula VirtualAllocEx)\n");
    
    void *mem = mmap(NULL, size, 
                     PROT_READ | PROT_WRITE | PROT_EXEC,
                     MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    
    if (mem == MAP_FAILED) {
        printf(RED "  [ERROR] " RESET "mmap falló\n");
        return NULL;
    }
    
    printf(GREEN "  [✓] " RESET "Memoria asignada en: " MAGENTA "%p" RESET "\n", mem);
    printf(BLUE "  [INFO] " RESET "Permisos: RWX (Read-Write-Execute)\n");
    printf(RED "  [⚠ DETECCIÓN] " RESET "Región RWX anónima → " BOLD "malfind la detectaría\n" RESET);
    
    return mem;
}

// ─── Paso 3: Copiar librería a memoria (simula WriteProcessMemory) ───────────
void copy_to_memory(void *dest, unsigned char *src, size_t size) {
    printf(YELLOW "\n  [PASO 3] " RESET "Copiando librería a memoria RWX (simula WriteProcessMemory)\n");
    
    memcpy(dest, src, size);
    
    printf(GREEN "  [✓] " RESET "Copiados %zu bytes a %p\n", size, dest);
    printf(BLUE "  [INFO] " RESET "La librería ahora reside SOLO en memoria\n");
    printf(BLUE "  [INFO] " RESET "No hay archivo en disco asociado a esta región\n");
}

// ─── Paso 4: Parsear ELF headers manualmente ────────────────────────────────
void parse_elf_headers(void *base) {
    printf(YELLOW "\n  [PASO 4] " RESET "Parseando ELF headers manualmente (simula resolver imports)\n");
    
    Elf64_Ehdr *ehdr = (Elf64_Ehdr *)base;
    
    printf(BLUE "  [INFO] " RESET "ELF Header:\n");
    printf("         ├── Tipo: %s\n", 
           ehdr->e_type == ET_DYN ? "Shared Object (DYN)" : "Otro");
    printf("         ├── Máquina: %s\n",
           ehdr->e_machine == EM_X86_64 ? "x86-64" : "Otra");
    printf("         ├── Entry point: " MAGENTA "0x%lx" RESET "\n", ehdr->e_entry);
    printf("         ├── Program headers: %d\n", ehdr->e_phnum);
    printf("         └── Section headers: %d\n", ehdr->e_shnum);
    
    printf(GREEN "  [✓] " RESET "Headers parseados — loader reflectivo resolvería imports aquí\n");
    printf(BLUE "  [INFO] " RESET "En un ataque real: GetProcAddress manual para cada import\n");
}

// ─── Paso 5: Simular ejecución del payload ───────────────────────────────────
void simulate_execution(void *base, const char *lib_path) {
    printf(YELLOW "\n  [PASO 5] " RESET "Ejecutando payload reflectivo\n");
    printf(BLUE "  [INFO] " RESET "En ataque real: saltar al entry point de la DLL en memoria\n");
    printf(BLUE "  [INFO] " RESET "La DLL ejecuta DllMain() sin estar registrada en PEB\n\n");
    
    // Usamos dlopen para demostrar la diferencia
    printf(CYAN "  ─── Comparación: Carga NORMAL vs REFLECTIVA ───\n" RESET);
    printf("\n");
    printf("  " BOLD "Carga Normal (LoadLibrary/dlopen):" RESET "\n");
    printf("    • Aparece en /proc/pid/maps ← " RED "VISIBLE" RESET "\n");
    printf("    • Registrada en link_map   ← " RED "VISIBLE" RESET "\n");
    printf("    • Tiene backing file       ← " RED "RASTREABLE" RESET "\n");
    printf("\n");
    printf("  " BOLD "Carga Reflectiva:" RESET "\n");
    printf("    • NO aparece en /proc/pid/maps (región anónima) ← " GREEN "OCULTA" RESET "\n");
    printf("    • NO registrada en link_map                     ← " GREEN "OCULTA" RESET "\n");
    printf("    • NO tiene backing file                         ← " GREEN "SIN RASTRO EN DISCO" RESET "\n");
    printf("    • Región RWX anónima con MZ/ELF header          ← " YELLOW "DETECTABLE con malfind" RESET "\n");
}

// ─── Paso 6: Mostrar evidencia forense ───────────────────────────────────────
void show_forensic_evidence(void *base, size_t size) {
    printf(YELLOW "\n  [PASO 6] " RESET "Evidencia forense — Qué vería un Threat Hunter\n\n");
    
    printf(CYAN "  ─── Indicadores de Compromiso (IOCs) ───\n" RESET);
    printf("\n");
    printf("  " RED "⚠ " RESET "Región de memoria RWX sin backing file\n");
    printf("  " RED "⚠ " RESET "ELF/MZ magic bytes en región anónima\n");
    printf("  " RED "⚠ " RESET "Proceso con más regiones ejecutables de lo normal\n");
    printf("  " RED "⚠ " RESET "Librería no aparece en ldd/link_map pero código ejecuta\n");
    printf("\n");
    
    printf(CYAN "  ─── Comandos de Detección ───\n" RESET);
    printf("\n");
    printf("  " GREEN "Volatility 3:" RESET "\n");
    printf("    vol -f memory.dmp linux.malfind\n");
    printf("    → Busca regiones RWX con headers ejecutables\n\n");
    printf("  " GREEN "Análisis en vivo:" RESET "\n");
    printf("    cat /proc/<PID>/maps | grep 'rwx'\n");
    printf("    → Regiones RWX anónimas son sospechosas\n\n");
    printf("  " GREEN "GDB:" RESET "\n");
    printf("    gdb -p <PID> -ex 'info proc mappings'\n");
    printf("    → Comparar con módulos esperados del proceso\n\n");
    
    // Mostrar el mapa de memoria actual del proceso
    printf(CYAN "  ─── Mapa de Memoria Actual (este proceso) ───\n" RESET);
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "cat /proc/%d/maps | grep -E 'rwx|%lx' | head -10",
             getpid(), (unsigned long)base);
    printf("  $ %s\n", cmd);
    system(cmd);
}

// ─── MAIN ────────────────────────────────────────────────────────────────────
int main(int argc, char *argv[]) {
    print_banner();
    
    const char *lib_path = "./payload.so";
    
    if (argc > 1) {
        lib_path = argv[1];
    }
    
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  DEMOSTRACIÓN: Reflective DLL/SO Injection\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    // Paso 1: Leer librería
    size_t lib_size;
    unsigned char *lib_data = read_library(lib_path, &lib_size);
    if (!lib_data) {
        printf(YELLOW "\n  [INFO] " RESET "Usando payload de demostración integrado\n");
        // Crear un mini-ELF en memoria para demostración
        lib_size = 4096;
        lib_data = malloc(lib_size);
        memset(lib_data, 0x90, lib_size); // NOP sled
        // ELF magic
        lib_data[0] = 0x7f; lib_data[1] = 'E'; lib_data[2] = 'L'; lib_data[3] = 'F';
        lib_data[4] = 2;    // 64-bit
        lib_data[5] = 1;    // Little endian
        // Simular headers mínimos
        Elf64_Ehdr *fake_ehdr = (Elf64_Ehdr *)lib_data;
        fake_ehdr->e_type = ET_DYN;
        fake_ehdr->e_machine = EM_X86_64;
        fake_ehdr->e_entry = 0x1000;
        fake_ehdr->e_phnum = 2;
        fake_ehdr->e_shnum = 5;
    }
    
    // Paso 2: Asignar memoria RWX
    void *rwx_mem = allocate_rwx_memory(lib_size);
    if (!rwx_mem) {
        free(lib_data);
        return 1;
    }
    
    // Paso 3: Copiar a memoria
    copy_to_memory(rwx_mem, lib_data, lib_size);
    
    // Paso 4: Parsear headers
    parse_elf_headers(rwx_mem);
    
    // Paso 5: Simular ejecución
    simulate_execution(rwx_mem, lib_path);
    
    // Paso 6: Evidencia forense
    show_forensic_evidence(rwx_mem, lib_size);
    
    // Cleanup
    printf(YELLOW "\n  [CLEANUP] " RESET "Liberando memoria RWX...\n");
    munmap(rwx_mem, lib_size);
    free(lib_data);
    
    printf(GREEN "\n  [✓] " RESET "Demostración completada.\n");
    printf(CYAN "\n  ═══ CONCLUSIÓN ═══\n" RESET);
    printf("  La inyección reflectiva es poderosa porque:\n");
    printf("  • No deja archivos en disco\n");
    printf("  • No usa APIs monitoreadas (LoadLibrary)\n");
    printf("  • El código vive solo en memoria\n");
    printf("  PERO: deja regiones RWX anónimas detectables con malfind\n\n");
    
    return 0;
}
