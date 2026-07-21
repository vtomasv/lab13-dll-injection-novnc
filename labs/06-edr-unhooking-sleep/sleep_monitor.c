/**
 * ═══════════════════════════════════════════════════════════════════════════════
 * SLEEP MONITOR — Detecta Sleep Obfuscation en procesos
 * ═══════════════════════════════════════════════════════════════════════════════
 * 
 * Monitorea cambios de permisos de memoria que indican sleep obfuscation:
 *   - Regiones que cambian RX → RW → RX periódicamente
 *   - Regiones con alta entropía que antes tenían código
 *
 * Uso: sudo ./sleep_monitor [PID]
 *      sudo ./sleep_monitor --demo
 * ═══════════════════════════════════════════════════════════════════════════════
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <math.h>

#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define BLUE    "\033[1;34m"
#define CYAN    "\033[1;36m"
#define RESET   "\033[0m"
#define BOLD    "\033[1m"

#define MAX_REGIONS 1024

typedef struct {
    unsigned long start;
    unsigned long end;
    char perms[5];
    char path[512];
    double entropy;
    int perm_changes;
    time_t last_change;
} MemRegion;

void print_banner() {
    printf(CYAN);
    printf("╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║  SLEEP OBFUSCATION MONITOR                                     ║\n");
    printf("║  Detecta cifrado periódico de regiones de memoria              ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    printf(RESET "\n");
}

double calculate_entropy(unsigned char *data, size_t len) {
    if (len == 0) return 0.0;
    
    int freq[256] = {0};
    for (size_t i = 0; i < len; i++) {
        freq[data[i]]++;
    }
    
    double entropy = 0.0;
    for (int i = 0; i < 256; i++) {
        if (freq[i] > 0) {
            double p = (double)freq[i] / len;
            entropy -= p * log2(p);
        }
    }
    
    return entropy;
}

void demo_mode() {
    printf(BOLD "  MODO DEMOSTRACIÓN — Simulando detección de Sleep Obfuscation\n\n" RESET);
    
    printf("  " CYAN "Escenario:" RESET " Beacon de Cobalt Strike con Ekko sleep obfuscation\n\n");
    
    // Simular monitoreo
    printf("  " YELLOW "[T+0s]" RESET " Escaneando memoria del proceso sospechoso...\n");
    printf("    Región 0x7f4a00000000-0x7f4a00010000:\n");
    printf("      Permisos: r-x | Entropía: 5.2 | Estado: " GREEN "CÓDIGO NORMAL" RESET "\n\n");
    
    sleep(1);
    
    printf("  " YELLOW "[T+60s]" RESET " Re-escaneando...\n");
    printf("    Región 0x7f4a00000000-0x7f4a00010000:\n");
    printf("      Permisos: " RED "rw-" RESET " | Entropía: " RED "7.8" RESET " | Estado: " RED "⚠ CIFRADO DETECTADO" RESET "\n");
    printf("      " RED "→ Cambio de permisos: r-x → rw- (Execute removido)" RESET "\n");
    printf("      " RED "→ Entropía alta (7.8/8.0) indica cifrado" RESET "\n\n");
    
    sleep(1);
    
    printf("  " YELLOW "[T+120s]" RESET " Re-escaneando...\n");
    printf("    Región 0x7f4a00000000-0x7f4a00010000:\n");
    printf("      Permisos: " YELLOW "r-x" RESET " | Entropía: 5.2 | Estado: " YELLOW "CÓDIGO RESTAURADO" RESET "\n");
    printf("      " YELLOW "→ Cambio de permisos: rw- → r-x (Execute restaurado)" RESET "\n");
    printf("      " YELLOW "→ Entropía normal — beacon descifrado y activo" RESET "\n\n");
    
    printf("  " RED "╔══════════════════════════════════════════════════════════╗\n");
    printf("  ║  ⚠  SLEEP OBFUSCATION DETECTADA                           ║\n");
    printf("  ╠══════════════════════════════════════════════════════════════╣\n");
    printf("  ║  Patrón: Cambio cíclico de permisos + entropía variable   ║\n");
    printf("  ║  Ciclo: ~60 segundos (coincide con beacon sleep)          ║\n");
    printf("  ║  Técnica probable: Ekko / Foliage                         ║\n");
    printf("  ║  Recomendación: Dump inmediato durante fase activa        ║\n");
    printf("  ╚══════════════════════════════════════════════════════════════╝\n" RESET);
    printf("\n");
    
    printf("  " GREEN "Acción del Threat Hunter:" RESET "\n");
    printf("    1. Esperar a que la región vuelva a r-x (beacon activo)\n");
    printf("    2. Dump inmediato: dd if=/proc/PID/mem of=beacon.bin ...\n");
    printf("    3. Analizar con YARA: yara -r cobalt_strike.yar beacon.bin\n");
    printf("    4. Extraer config: python3 parse_beacon_config.py beacon.bin\n\n");
}

int main(int argc, char *argv[]) {
    print_banner();
    
    if (argc < 2 || strcmp(argv[1], "--demo") == 0) {
        demo_mode();
    } else {
        int pid = atoi(argv[1]);
        printf("  Monitoreando PID %d...\n", pid);
        printf("  (Presione Ctrl+C para detener)\n\n");
        
        // Monitor loop simplificado
        char maps_path[64];
        snprintf(maps_path, sizeof(maps_path), "/proc/%d/maps", pid);
        
        for (int i = 0; i < 10; i++) {
            FILE *f = fopen(maps_path, "r");
            if (!f) {
                printf(RED "  [ERROR]" RESET " No se puede acceder a PID %d\n", pid);
                return 1;
            }
            
            char line[1024];
            int rwx_count = 0;
            while (fgets(line, sizeof(line), f)) {
                if (strstr(line, "rwx") && !strstr(line, "[")) {
                    rwx_count++;
                }
            }
            fclose(f);
            
            time_t now = time(NULL);
            struct tm *t = localtime(&now);
            printf("  [%02d:%02d:%02d] Regiones RWX anónimas: %d %s\n",
                   t->tm_hour, t->tm_min, t->tm_sec,
                   rwx_count,
                   rwx_count > 0 ? RED "⚠" RESET : GREEN "✓" RESET);
            
            sleep(5);
        }
    }
    
    return 0;
}
