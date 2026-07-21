/**
 * ═══════════════════════════════════════════════════════════════════════════════
 * LAB 02 — DLL SIDE-LOADING (T1574.002)
 * ═══════════════════════════════════════════════════════════════════════════════
 * 
 * MITRE ATT&CK: T1574.002 — Hijack Execution Flow: DLL Side-Loading
 * 
 * CONCEPTO:
 *   Abusa del DLL Search Order de Windows/Linux:
 *   1. Directorio de la aplicación ← AQUÍ se coloca la librería maliciosa
 *   2. System directory (/usr/lib, C:\Windows\System32)
 *   3. PATH directories
 *
 * ESCENARIO SIMULADO:
 *   - "OneDriveUpdater" (ejecutable legítimo firmado por Microsoft)
 *   - Carga "libversion.so" (equivalente a version.dll)
 *   - Atacante coloca libversion.so maliciosa en el mismo directorio
 *   - Resultado: proceso legítimo ejecuta código malicioso
 *
 * VENTAJAS PARA EL ATACANTE:
 *   • El proceso padre es legítimo y firmado
 *   • Bypasea application whitelisting
 *   • Difícil de detectar con EDR basado en process reputation
 * ═══════════════════════════════════════════════════════════════════════════════
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <dlfcn.h>
#include <sys/stat.h>
#include <time.h>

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
    printf("║       DLL SIDE-LOADING — T1574.002                             ║\n");
    printf("║       Simulación: OneDriveUpdater.exe + version.dll            ║\n");
    printf("║       MAR404 — Cacería de Amenazas (Threat Hunter)             ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    printf(RESET "\n");
}

void show_search_order() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  DLL/SO SEARCH ORDER (Orden de búsqueda)\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    printf("  " RED "1. " RESET "Directorio de la aplicación  ← " RED "AQUÍ SE PLANTA LA DLL MALICIOSA" RESET "\n");
    printf("  " YELLOW "2. " RESET "System directory (System32 / /usr/lib)\n");
    printf("  " YELLOW "3. " RESET "Windows directory (C:\\Windows / /lib)\n");
    printf("  " YELLOW "4. " RESET "Current directory\n");
    printf("  " YELLOW "5. " RESET "PATH directories\n");
    printf("\n");
    printf("  " BLUE "[INFO]" RESET " Windows busca DLLs en este orden.\n");
    printf("  " BLUE "[INFO]" RESET " Si encuentra la DLL en el paso 1, NO sigue buscando.\n");
    printf("  " BLUE "[INFO]" RESET " El atacante coloca su DLL maliciosa junto al .exe legítimo.\n");
    printf("\n");
}

void simulate_legitimate_app() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  FASE 1: Aplicación Legítima Inicia\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    printf(GREEN "  [OneDriveUpdater.exe]" RESET " Iniciando actualización de OneDrive...\n");
    printf(GREEN "  [OneDriveUpdater.exe]" RESET " PID: %d\n", getpid());
    printf(GREEN "  [OneDriveUpdater.exe]" RESET " Firmado por: Microsoft Corporation\n");
    printf(GREEN "  [OneDriveUpdater.exe]" RESET " Certificado: Válido ✓\n");
    printf(GREEN "  [OneDriveUpdater.exe]" RESET " Cargando dependencias...\n");
    printf("\n");
    
    // Simular carga de DLLs
    printf("  Cargando: kernel32.dll  → " GREEN "OK (System32)" RESET "\n");
    printf("  Cargando: ntdll.dll     → " GREEN "OK (System32)" RESET "\n");
    printf("  Cargando: user32.dll    → " GREEN "OK (System32)" RESET "\n");
    printf("  Cargando: " RED "version.dll" RESET "  → " RED "CARGADA DESDE DIRECTORIO LOCAL!" RESET "\n");
    printf("\n");
}

void simulate_malicious_dll() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  FASE 2: DLL Maliciosa Ejecuta (Side-Loaded)\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    printf(RED "  [version.dll MALICIOSA]" RESET " ¡DllMain ejecutado!\n");
    printf(RED "  [version.dll MALICIOSA]" RESET " Proceso host: OneDriveUpdater.exe (PID: %d)\n", getpid());
    printf(RED "  [version.dll MALICIOSA]" RESET " Contexto: Ejecutando como proceso legítimo de Microsoft\n");
    printf("\n");
    
    printf(YELLOW "  [PAYLOAD]" RESET " Acciones del atacante:\n");
    printf("    ├── Descifrar shellcode embebido\n");
    printf("    ├── Inyectar en proceso hijo (svchost.exe)\n");
    printf("    ├── Establecer C2 beacon (HTTPS)\n");
    printf("    ├── Registrar persistencia (Run key)\n");
    printf("    └── Proxy exports originales de version.dll real\n");
    printf("\n");
    
    printf(BLUE "  [PROXY]" RESET " Redirigiendo funciones legítimas a version.dll real:\n");
    printf("    ├── GetFileVersionInfoA → version_orig.dll\n");
    printf("    ├── GetFileVersionInfoW → version_orig.dll\n");
    printf("    ├── VerQueryValueA      → version_orig.dll\n");
    printf("    └── VerQueryValueW      → version_orig.dll\n");
    printf("\n");
    printf(BLUE "  [INFO]" RESET " La app funciona normalmente — el usuario no nota nada\n");
    printf("\n");
}

void show_file_comparison() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  FASE 3: Comparación Forense\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    printf("  " CYAN "Directorio del ataque:" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ C:\\Users\\victim\\AppData\\Local\\Microsoft\\OneDrive\\          │\n");
    printf("  │                                                             │\n");
    printf("  │  " GREEN "OneDriveUpdater.exe" RESET "  — Legítimo, firmado por Microsoft   │\n");
    printf("  │  " RED "version.dll" RESET "          — " RED "MALICIOSA" RESET " (plantada por atacante) │\n");
    printf("  │  version_orig.dll    — DLL original renombrada (proxy)    │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n");
    printf("\n");
    
    printf("  " CYAN "Comparación de firmas:" RESET "\n");
    printf("  ┌──────────────────────┬────────────────────┬────────────────┐\n");
    printf("  │ Archivo              │ Firma Digital      │ Tamaño         │\n");
    printf("  ├──────────────────────┼────────────────────┼────────────────┤\n");
    printf("  │ OneDriveUpdater.exe  │ " GREEN "Microsoft ✓" RESET "       │ 2.4 MB         │\n");
    printf("  │ version.dll (real)   │ " GREEN "Microsoft ✓" RESET "       │ 45 KB          │\n");
    printf("  │ version.dll (mal)    │ " RED "SIN FIRMA ✗" RESET "       │ 128 KB         │\n");
    printf("  └──────────────────────┴────────────────────┴────────────────┘\n");
    printf("\n");
    printf("  " RED "⚠ IOCs:" RESET "\n");
    printf("    • DLL sin firma junto a ejecutable firmado\n");
    printf("    • Tamaño diferente al esperado (128KB vs 45KB)\n");
    printf("    • Exports adicionales no presentes en la DLL original\n");
    printf("    • Timestamp de compilación reciente vs DLL del sistema\n");
    printf("\n");
}

void show_detection_methods() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  FASE 4: Métodos de Detección (Threat Hunting)\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    printf("  " GREEN "1. Sigma Rule:" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ title: DLL Side-Loading via Unsigned DLL                    │\n");
    printf("  │ status: experimental                                        │\n");
    printf("  │ logsource:                                                  │\n");
    printf("  │   category: image_load                                      │\n");
    printf("  │   product: windows                                          │\n");
    printf("  │ detection:                                                  │\n");
    printf("  │   selection:                                                │\n");
    printf("  │     ImageLoaded|endswith: '\\\\version.dll'                   │\n");
    printf("  │     Signed: 'false'                                         │\n");
    printf("  │   filter:                                                   │\n");
    printf("  │     ImageLoaded|startswith: 'C:\\\\Windows\\\\'                 │\n");
    printf("  │   condition: selection and not filter                       │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n");
    printf("\n");
    
    printf("  " GREEN "2. Osquery:" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ SELECT p.name, p.path, pm.path as dll_path                 │\n");
    printf("  │ FROM processes p                                            │\n");
    printf("  │ JOIN process_memory_map pm ON p.pid = pm.pid               │\n");
    printf("  │ WHERE pm.path LIKE '%%version.dll'                           │\n");
    printf("  │   AND pm.path NOT LIKE 'C:\\\\Windows\\\\%%';                    │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n");
    printf("\n");
    
    printf("  " GREEN "3. YARA Rule:" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ rule SideLoading_VersionDLL {                               │\n");
    printf("  │   meta:                                                     │\n");
    printf("  │     description = \"Detect malicious version.dll\"            │\n");
    printf("  │   condition:                                                │\n");
    printf("  │     uint16(0) == 0x5A4D and                                 │\n");
    printf("  │     filesize < 500KB and                                    │\n");
    printf("  │     pe.exports(\"GetFileVersionInfoA\") and                   │\n");
    printf("  │     not pe.signatures[0].valid                              │\n");
    printf("  │ }                                                           │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n");
    printf("\n");
    
    printf("  " GREEN "4. Linux Equivalent (LD_PRELOAD hunting):" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ # Buscar librerías en paths inusuales                       │\n");
    printf("  │ find / -name '*.so' -newer /etc/passwd 2>/dev/null          │\n");
    printf("  │                                                             │\n");
    printf("  │ # Verificar LD_PRELOAD en procesos                          │\n");
    printf("  │ for pid in /proc/[0-9]*; do                                 │\n");
    printf("  │   grep -l LD_PRELOAD $pid/environ 2>/dev/null               │\n");
    printf("  │ done                                                        │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n");
    printf("\n");
}

void run_live_demo() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  FASE 5: Demostración en Vivo (Linux Equivalent)\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    printf(YELLOW "  [DEMO]" RESET " Cargando libversion_malicious.so via LD_PRELOAD...\n\n");
    
    // Check if our malicious .so exists
    if (access("./libversion_malicious.so", F_OK) == 0) {
        printf("  $ LD_PRELOAD=./libversion_malicious.so /bin/ls\n\n");
        
        // Actually load it to show the effect
        void *handle = dlopen("./libversion_malicious.so", RTLD_NOW);
        if (handle) {
            printf(GREEN "  [✓]" RESET " Librería cargada exitosamente en el proceso\n");
            
            // Call the malicious function if it exists
            void (*payload)() = dlsym(handle, "malicious_payload");
            if (payload) {
                payload();
            }
            dlclose(handle);
        }
    } else {
        printf(YELLOW "  [INFO]" RESET " Compile primero: make\n");
        printf("  La librería maliciosa se creará como libversion_malicious.so\n");
    }
    printf("\n");
}

int main(int argc, char *argv[]) {
    print_banner();
    show_search_order();
    simulate_legitimate_app();
    simulate_malicious_dll();
    show_file_comparison();
    show_detection_methods();
    run_live_demo();
    
    printf(CYAN "  ═══ CONCLUSIÓN ═══\n" RESET);
    printf("  DLL Side-Loading es efectivo porque:\n");
    printf("  • El proceso host es legítimo y firmado → bypasea EDR\n");
    printf("  • La DLL proxea funciones reales → la app funciona normal\n");
    printf("  • No requiere privilegios elevados\n");
    printf("  DETECCIÓN: Buscar DLLs sin firma en directorios de apps firmadas\n\n");
    
    return 0;
}
