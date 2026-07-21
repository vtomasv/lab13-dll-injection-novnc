/**
 * ═══════════════════════════════════════════════════════════════════════════════
 * DETECTOR — Herramienta de Caza para Reflective DLL Injection
 * ═══════════════════════════════════════════════════════════════════════════════
 * 
 * Simula lo que hace Volatility malfind:
 *   - Escanea /proc/<pid>/maps buscando regiones RWX anónimas
 *   - Verifica si contienen headers ejecutables (ELF/MZ)
 *   - Reporta hallazgos sospechosos
 *
 * Uso: ./detector <PID>
 *      ./detector --scan-all
 * ═══════════════════════════════════════════════════════════════════════════════
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <unistd.h>
#include <fcntl.h>
#include <ctype.h>

#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE    "\033[1;34m"
#define CYAN    "\033[1;36m"
#define RESET   "\033[0m"
#define BOLD    "\033[1m"

typedef struct {
    unsigned long start;
    unsigned long end;
    char perms[5];
    char pathname[512];
    int suspicious;
    char reason[256];
} MemRegion;

void print_banner() {
    printf(CYAN);
    printf("╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║  MALFIND SIMULATOR — Detector de Inyección Reflectiva          ║\n");
    printf("║  Equivalente educativo a: vol -f dump linux.malfind            ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    printf(RESET "\n");
}

int check_elf_header(pid_t pid, unsigned long addr) {
    char path[64];
    snprintf(path, sizeof(path), "/proc/%d/mem", pid);
    
    int fd = open(path, O_RDONLY);
    if (fd < 0) return 0;
    
    unsigned char buf[4];
    if (pread(fd, buf, 4, addr) == 4) {
        close(fd);
        // Check ELF magic
        if (buf[0] == 0x7f && buf[1] == 'E' && buf[2] == 'L' && buf[3] == 'F')
            return 1;
        // Check MZ magic (PE)
        if (buf[0] == 'M' && buf[1] == 'Z')
            return 2;
    }
    close(fd);
    return 0;
}

int scan_process(pid_t pid) {
    char maps_path[64];
    snprintf(maps_path, sizeof(maps_path), "/proc/%d/maps", pid);
    
    FILE *f = fopen(maps_path, "r");
    if (!f) return -1;
    
    char line[1024];
    int findings = 0;
    
    // Get process name
    char comm_path[64], comm[256] = "unknown";
    snprintf(comm_path, sizeof(comm_path), "/proc/%d/comm", pid);
    FILE *cf = fopen(comm_path, "r");
    if (cf) {
        fgets(comm, sizeof(comm), cf);
        comm[strcspn(comm, "\n")] = 0;
        fclose(cf);
    }
    
    while (fgets(line, sizeof(line), f)) {
        unsigned long start, end;
        char perms[5], pathname[512] = "";
        
        int n = sscanf(line, "%lx-%lx %4s %*s %*s %*s %511[^\n]",
                       &start, &end, perms, pathname);
        
        // Buscar regiones RWX (sospechosas)
        if (perms[0] == 'r' && perms[1] == 'w' && perms[2] == 'x') {
            int has_header = check_elf_header(pid, start);
            
            if (strlen(pathname) == 0 || strcmp(pathname, "") == 0) {
                // Región anónima RWX
                findings++;
                printf(RED "  [⚠ SOSPECHOSO] " RESET "PID %d (%s)\n", pid, comm);
                printf("    ├── Dirección: " YELLOW "0x%lx-0x%lx" RESET "\n", start, end);
                printf("    ├── Permisos: " RED "%s" RESET " (Read-Write-Execute)\n", perms);
                printf("    ├── Tamaño: %lu bytes\n", end - start);
                printf("    ├── Backing: " RED "ANÓNIMA (sin archivo)" RESET "\n");
                
                if (has_header == 1) {
                    printf("    ├── Header: " RED "ELF DETECTADO ← REFLECTIVE INJECTION!" RESET "\n");
                    printf("    └── Veredicto: " RED BOLD "MALICIOSO — Inyección Reflectiva Confirmada" RESET "\n");
                } else if (has_header == 2) {
                    printf("    ├── Header: " RED "MZ (PE) DETECTADO ← REFLECTIVE INJECTION!" RESET "\n");
                    printf("    └── Veredicto: " RED BOLD "MALICIOSO — PE en memoria sin backing file" RESET "\n");
                } else {
                    printf("    ├── Header: No ejecutable detectado\n");
                    printf("    └── Veredicto: " YELLOW "SOSPECHOSO — RWX anónima (posible shellcode/JIT)" RESET "\n");
                }
                printf("\n");
            }
        }
    }
    
    fclose(f);
    return findings;
}

int main(int argc, char *argv[]) {
    print_banner();
    
    if (argc < 2) {
        printf("  Uso: %s <PID>          Escanear un proceso específico\n", argv[0]);
        printf("       %s --scan-all     Escanear todos los procesos\n\n", argv[0]);
        printf("  Ejemplo:\n");
        printf("    # Mientras reflective_loader está corriendo:\n");
        printf("    $ ./detector $(pidof reflective_loader)\n\n");
        return 1;
    }
    
    if (strcmp(argv[1], "--scan-all") == 0) {
        printf(BOLD "  Escaneando todos los procesos accesibles...\n\n" RESET);
        
        DIR *proc = opendir("/proc");
        struct dirent *entry;
        int total_findings = 0;
        
        while ((entry = readdir(proc)) != NULL) {
            if (!isdigit(entry->d_name[0])) continue;
            pid_t pid = atoi(entry->d_name);
            int f = scan_process(pid);
            if (f > 0) total_findings += f;
        }
        closedir(proc);
        
        printf(CYAN "  ═══ Resumen ═══\n" RESET);
        printf("  Total de hallazgos sospechosos: %d\n\n", total_findings);
    } else {
        pid_t pid = atoi(argv[1]);
        printf(BOLD "  Escaneando PID %d...\n\n" RESET, pid);
        int f = scan_process(pid);
        
        if (f == 0) {
            printf(GREEN "  [✓] " RESET "No se encontraron regiones sospechosas en PID %d\n\n", pid);
        } else {
            printf(CYAN "\n  ═══ Resumen ═══\n" RESET);
            printf("  Hallazgos sospechosos: %d\n", f);
            printf("  Acción recomendada: Dump de memoria + análisis con YARA\n\n");
        }
    }
    
    return 0;
}
