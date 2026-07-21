/**
 * ═══════════════════════════════════════════════════════════════════════════════
 * LAB 06 — EVASIÓN DE EDR: UNHOOKING + SLEEP OBFUSCATION
 * ═══════════════════════════════════════════════════════════════════════════════
 * 
 * PARTE 1: UNHOOKING DE NTDLL.DLL
 *   Restaurar ntdll.dll original eliminando los hooks del EDR.
 *   Métodos:
 *     1. Fresh copy from disk (leer ntdll.dll de System32)
 *     2. From KnownDlls (sección compartida del kernel)
 *     3. From suspended process (crear proceso, copiar su ntdll)
 *
 * PARTE 2: SLEEP OBFUSCATION
 *   Cifrar el beacon en memoria durante el sleep para evitar escaneos.
 *   Técnicas:
 *     • Ekko: usa timers para cifrar/descifrar automáticamente
 *     • Foliage: cambia protección RX→RW, cifra, duerme, descifra
 *     • Stack Spoofing: oculta el call stack durante el sleep
 *
 * NOTA: Simulación educativa en Linux.
 * ═══════════════════════════════════════════════════════════════════════════════
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/mman.h>
#include <dlfcn.h>
#include <fcntl.h>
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
#define DIM     "\033[2m"

void print_banner() {
    printf(CYAN);
    printf("╔══════════════════════════════════════════════════════════════════╗\n");
    printf("║       EDR EVASION: UNHOOKING + SLEEP OBFUSCATION               ║\n");
    printf("║       Técnicas avanzadas de evasión 2024-2025                  ║\n");
    printf("║       MAR404 — Cacería de Amenazas (Threat Hunter)             ║\n");
    printf("╚══════════════════════════════════════════════════════════════════╝\n");
    printf(RESET "\n");
}

// ═══════════════════════════════════════════════════════════════════════════════
// PARTE 1: UNHOOKING
// ═══════════════════════════════════════════════════════════════════════════════

void demonstrate_unhooking() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  PARTE 1: UNHOOKING DE NTDLL.DLL\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    printf("  " CYAN "Concepto:" RESET " Restaurar la versión original de ntdll.dll\n");
    printf("  eliminando todos los hooks que el EDR instaló.\n\n");
    
    // Método 1: Fresh copy from disk
    printf(YELLOW "  ═══ MÉTODO 1: Fresh Copy from Disk ═══\n" RESET);
    printf("\n");
    printf("  " BLUE "[CONCEPTO]" RESET " Leer ntdll.dll limpia desde disco y mapearla\n");
    printf("  sobre la versión hookeada en memoria.\n\n");
    
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ // Pseudocódigo (Windows)                                   │\n");
    printf("  │ HANDLE hFile = CreateFile(\"C:\\\\Windows\\\\System32\\\\ntdll.dll\",│\n");
    printf("  │                           GENERIC_READ, ...);               │\n");
    printf("  │ HANDLE hMap = CreateFileMapping(hFile, ...);                │\n");
    printf("  │ void *clean = MapViewOfFile(hMap, ...);                     │\n");
    printf("  │                                                             │\n");
    printf("  │ // Obtener .text section de la copia limpia                 │\n");
    printf("  │ PIMAGE_NT_HEADERS nt = ...;                                 │\n");
    printf("  │ PIMAGE_SECTION_HEADER text = FindSection(\".text\");          │\n");
    printf("  │                                                             │\n");
    printf("  │ // Sobreescribir .text hookeada con la limpia               │\n");
    printf("  │ VirtualProtect(ntdll_text, size, PAGE_RW, &old);            │\n");
    printf("  │ memcpy(ntdll_text, clean_text, text->SizeOfRawData);        │\n");
    printf("  │ VirtualProtect(ntdll_text, size, PAGE_RX, &old);            │\n");
    printf("  │                                                             │\n");
    printf("  │ // ¡ntdll.dll restaurada! Hooks del EDR eliminados          │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n\n");
    
    // Demostración en Linux
    printf("  " GREEN "[DEMO LINUX]" RESET " Equivalente: restaurar libc desde disco\n\n");
    
    // Leer libc desde disco
    const char *libc_path = "/usr/lib/x86_64-linux-gnu/libc.so.6";
    struct stat st;
    if (stat(libc_path, &st) == 0) {
        printf("  Leyendo libc limpia desde: %s\n", libc_path);
        printf("  Tamaño: %ld bytes\n", st.st_size);
        
        int fd = open(libc_path, O_RDONLY);
        if (fd >= 0) {
            unsigned char header[16];
            read(fd, header, 16);
            printf("  Header (disco): ");
            for (int i = 0; i < 16; i++) printf("%02x ", header[i]);
            printf("\n");
            printf("  " GREEN "✓" RESET " Copia limpia leída exitosamente\n");
            printf("  " BLUE "[INFO]" RESET " En un ataque real, esta copia se mapearía sobre la hookeada\n");
            close(fd);
        }
    }
    
    printf("\n");
    
    // Método 2: From KnownDlls
    printf(YELLOW "  ═══ MÉTODO 2: From KnownDlls ═══\n" RESET);
    printf("\n");
    printf("  " BLUE "[CONCEPTO]" RESET " Abrir \\KnownDlls\\ntdll.dll (sección del kernel)\n");
    printf("  que contiene una copia limpia pre-cacheada.\n\n");
    
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ // Windows — abrir sección KnownDlls                        │\n");
    printf("  │ HANDLE hSection;                                            │\n");
    printf("  │ UNICODE_STRING name = RTL_CONSTANT_STRING(L\"\\KnownDlls\\\\ntdll.dll\");\n");
    printf("  │ OBJECT_ATTRIBUTES oa = { sizeof(oa), NULL, &name };         │\n");
    printf("  │                                                             │\n");
    printf("  │ NtOpenSection(&hSection, SECTION_MAP_READ, &oa);            │\n");
    printf("  │ void *clean = NtMapViewOfSection(hSection, ...);            │\n");
    printf("  │                                                             │\n");
    printf("  │ // Copiar .text limpia sobre la hookeada                    │\n");
    printf("  │ memcpy(hooked_text, clean_text, text_size);                 │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n\n");
    
    printf("  " RED "⚠ Ventaja:" RESET " KnownDlls es más sigiloso que leer del disco\n");
    printf("  (no genera evento de I/O en el filesystem)\n\n");
    
    // Método 3: From suspended process
    printf(YELLOW "  ═══ MÉTODO 3: From Suspended Process ═══\n" RESET);
    printf("\n");
    printf("  " BLUE "[CONCEPTO]" RESET " Crear un proceso suspendido y copiar su ntdll\n");
    printf("  (aún no ha sido hookeada por el EDR).\n\n");
    
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ // Crear proceso suspendido                                  │\n");
    printf("  │ CreateProcess(\"notepad.exe\", ..., CREATE_SUSPENDED, ...);   │\n");
    printf("  │                                                             │\n");
    printf("  │ // El EDR aún NO ha hookeado ntdll en este proceso          │\n");
    printf("  │ // (los hooks se instalan después de la inicialización)     │\n");
    printf("  │                                                             │\n");
    printf("  │ // Leer ntdll limpia del proceso suspendido                 │\n");
    printf("  │ ReadProcessMemory(hProcess, ntdll_base, buffer, size, ...); │\n");
    printf("  │                                                             │\n");
    printf("  │ // Copiar sobre nuestra ntdll hookeada                      │\n");
    printf("  │ memcpy(our_ntdll_text, clean_buffer, text_size);            │\n");
    printf("  │                                                             │\n");
    printf("  │ // Terminar el proceso señuelo                              │\n");
    printf("  │ TerminateProcess(hProcess, 0);                              │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n\n");
    
    // Tabla comparativa
    printf("  " CYAN "Comparación de métodos:" RESET "\n");
    printf("  ┌──────────────────────┬────────────┬────────────┬────────────────┐\n");
    printf("  │ Método               │ Sigiloso   │ Fiable     │ Detección      │\n");
    printf("  ├──────────────────────┼────────────┼────────────┼────────────────┤\n");
    printf("  │ Fresh from disk      │ " YELLOW "Medio" RESET "     │ " GREEN "Alto" RESET "      │ File I/O event │\n");
    printf("  │ KnownDlls section    │ " GREEN "Alto" RESET "      │ " GREEN "Alto" RESET "      │ Section open   │\n");
    printf("  │ Suspended process    │ " GREEN "Alto" RESET "      │ " YELLOW "Medio" RESET "     │ Process create │\n");
    printf("  └──────────────────────┴────────────┴────────────┴────────────────┘\n\n");
}

// ═══════════════════════════════════════════════════════════════════════════════
// PARTE 2: SLEEP OBFUSCATION
// ═══════════════════════════════════════════════════════════════════════════════

void demonstrate_sleep_obfuscation() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  PARTE 2: SLEEP OBFUSCATION\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    printf("  " CYAN "Problema del atacante:" RESET "\n");
    printf("  Los EDR escanean memoria periódicamente buscando beacons C2.\n");
    printf("  Un beacon duerme 60s entre callbacks → durante ese tiempo\n");
    printf("  su código está expuesto en memoria como texto plano.\n\n");
    
    printf("  " CYAN "Solución:" RESET " Cifrar el beacon durante el sleep.\n");
    printf("  Cuando despierta, se descifra, ejecuta, y se vuelve a cifrar.\n\n");
    
    // Simular beacon en memoria
    printf(YELLOW "  ═══ DEMOSTRACIÓN: Sleep Obfuscation ═══\n" RESET);
    printf("\n");
    
    // Crear región de memoria simulando un beacon
    size_t beacon_size = 256;
    unsigned char *beacon = mmap(NULL, beacon_size,
                                  PROT_READ | PROT_WRITE,
                                  MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    
    if (beacon == MAP_FAILED) {
        printf(RED "  [ERROR]" RESET " No se pudo asignar memoria\n");
        return;
    }
    
    // Simular contenido del beacon (strings reconocibles)
    const char *beacon_content = "BEACON_CONFIG{server=185.199.108.153,port=443,sleep=60,jitter=30,pipe=\\\\.\\pipe\\msagent}";
    memcpy(beacon, beacon_content, strlen(beacon_content));
    
    printf("  " GREEN "[ESTADO 1]" RESET " Beacon ACTIVO (ejecutando callback C2)\n");
    printf("  Contenido en memoria (texto plano):\n");
    printf("  " RED "  → ");
    for (int i = 0; i < 60 && i < (int)strlen(beacon_content); i++) {
        printf("%c", beacon[i]);
    }
    printf("..." RESET "\n\n");
    
    printf("  " RED "⚠ EDR SCAN:" RESET " Strings del beacon visibles → " RED "DETECTADO" RESET "\n\n");
    
    // Cifrar el beacon (XOR simple para demostración)
    printf("  " YELLOW "[SLEEP]" RESET " Beacon entrando en sleep → cifrando memoria...\n");
    unsigned char key = 0x41; // Clave XOR (en real sería AES-256)
    for (size_t i = 0; i < strlen(beacon_content); i++) {
        beacon[i] ^= key;
    }
    
    // Cambiar permisos a NO-EXECUTE
    mprotect(beacon, beacon_size, PROT_READ | PROT_WRITE); // Quitar EXEC
    
    printf("  " GREEN "[ESTADO 2]" RESET " Beacon DORMIDO (cifrado en memoria)\n");
    printf("  Contenido en memoria (cifrado):\n");
    printf("  " GREEN "  → ");
    for (int i = 0; i < 60 && i < (int)strlen(beacon_content); i++) {
        printf("%02x ", beacon[i]);
    }
    printf("..." RESET "\n\n");
    
    printf("  " GREEN "✓ EDR SCAN:" RESET " Solo bytes aleatorios → " GREEN "NO DETECTADO" RESET "\n\n");
    
    // Simular despertar
    printf("  " YELLOW "[WAKE]" RESET " Timer expira → descifrando beacon...\n");
    for (size_t i = 0; i < strlen(beacon_content); i++) {
        beacon[i] ^= key;
    }
    mprotect(beacon, beacon_size, PROT_READ | PROT_EXEC);
    
    printf("  " GREEN "[ESTADO 3]" RESET " Beacon ACTIVO nuevamente\n");
    printf("  Contenido restaurado: ");
    for (int i = 0; i < 40; i++) printf("%c", beacon[i]);
    printf("...\n\n");
    
    munmap(beacon, beacon_size);
    
    // Técnicas específicas
    printf(YELLOW "  ═══ TÉCNICAS DE SLEEP OBFUSCATION ═══\n" RESET);
    printf("\n");
    
    printf("  " MAGENTA "1. Ekko" RESET " (Timer-based)\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ Flujo:                                                      │\n");
    printf("  │ 1. Crear timer con CreateTimerQueueTimer                    │\n");
    printf("  │ 2. Timer callback: cifra beacon con SystemFunction032       │\n");
    printf("  │ 3. Segundo timer: descifra después de sleep_time            │\n");
    printf("  │ 4. Todo automático — no requiere thread dedicado            │\n");
    printf("  │                                                             │\n");
    printf("  │ Ventaja: El cifrado/descifrado ocurre en contexto de        │\n");
    printf("  │ ntdll (timer callback) → stack limpio                       │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n\n");
    
    printf("  " MAGENTA "2. Foliage" RESET " (Permission-based)\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ Flujo:                                                      │\n");
    printf("  │ 1. Cambiar permisos: RX → RW (quitar Execute)              │\n");
    printf("  │ 2. Cifrar todo el contenido del beacon                      │\n");
    printf("  │ 3. Sleep(interval)                                          │\n");
    printf("  │ 4. Descifrar contenido                                      │\n");
    printf("  │ 5. Cambiar permisos: RW → RX (restaurar Execute)           │\n");
    printf("  │ 6. Ejecutar callback C2                                     │\n");
    printf("  │ 7. Volver al paso 1                                         │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n\n");
    
    printf("  " MAGENTA "3. Stack Spoofing" RESET " (Call stack manipulation)\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ Problema: EDR analiza call stacks de threads dormidos       │\n");
    printf("  │ Stack sospechoso:                                           │\n");
    printf("  │   ntdll!NtWaitForSingleObject                              │\n");
    printf("  │   " RED "beacon.dll!sleep_func" RESET "  ← SOSPECHOSO                    │\n");
    printf("  │                                                             │\n");
    printf("  │ Solución: Falsificar el stack antes de dormir               │\n");
    printf("  │ Stack falsificado:                                          │\n");
    printf("  │   ntdll!NtWaitForSingleObject                              │\n");
    printf("  │   " GREEN "kernel32!BaseThreadInitThunk" RESET "  ← Parece normal          │\n");
    printf("  │   " GREEN "ntdll!RtlUserThreadStart" RESET "      ← Parece normal          │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n\n");
}

void show_detection_methods() {
    printf(BOLD "━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n");
    printf("  DETECCIÓN DE UNHOOKING + SLEEP OBFUSCATION\n");
    printf("━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━\n" RESET);
    printf("\n");
    
    printf("  " GREEN "Detectar Unhooking:" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ 1. Monitorear integridad de hooks periódicamente            │\n");
    printf("  │    → Si un hook desaparece → unhooking detectado            │\n");
    printf("  │                                                             │\n");
    printf("  │ 2. ETW: Microsoft-Windows-Threat-Intelligence               │\n");
    printf("  │    → Evento cuando se modifica ntdll.dll en memoria         │\n");
    printf("  │                                                             │\n");
    printf("  │ 3. Kernel callbacks (ObRegisterCallbacks)                    │\n");
    printf("  │    → Detectar acceso a \\KnownDlls\\ntdll.dll                │\n");
    printf("  │    → Detectar CreateProcess con CREATE_SUSPENDED            │\n");
    printf("  │                                                             │\n");
    printf("  │ 4. Minifilter driver                                        │\n");
    printf("  │    → Detectar lectura de ntdll.dll desde disco              │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n\n");
    
    printf("  " GREEN "Detectar Sleep Obfuscation:" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ 1. Monitorear cambios frecuentes de permisos de memoria     │\n");
    printf("  │    → RX → RW → RX en ciclos = Sleep Obfuscation            │\n");
    printf("  │                                                             │\n");
    printf("  │ 2. Escanear threads con stacks sospechosos                  │\n");
    printf("  │    → Frames que no coinciden con módulos cargados           │\n");
    printf("  │                                                             │\n");
    printf("  │ 3. Timing analysis                                          │\n");
    printf("  │    → Regiones que aparecen/desaparecen periódicamente       │\n");
    printf("  │                                                             │\n");
    printf("  │ 4. Entropy analysis durante sleep                           │\n");
    printf("  │    → Alta entropía en región que antes tenía código         │\n");
    printf("  │    → Indica cifrado del contenido                           │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n\n");
    
    printf("  " GREEN "Hunting Queries:" RESET "\n\n");
    printf("  " BLUE "KQL (Elastic):" RESET "\n");
    printf("  ┌─────────────────────────────────────────────────────────────┐\n");
    printf("  │ // Detectar unhooking: lectura de ntdll desde disco          │\n");
    printf("  │ file where file.name == \"ntdll.dll\"                         │\n");
    printf("  │   and event.action == \"open\"                                │\n");
    printf("  │   and process.name != \"smss.exe\"                            │\n");
    printf("  │   and process.name != \"csrss.exe\"                           │\n");
    printf("  │                                                             │\n");
    printf("  │ // Detectar sleep obfuscation: cambios de permisos          │\n");
    printf("  │ process where event.action == \"memory_protection_change\"    │\n");
    printf("  │   and memory.protection : \"RWX\"                             │\n");
    printf("  │   | stats count by process.pid, process.name                │\n");
    printf("  │   | where count > 10                                        │\n");
    printf("  └─────────────────────────────────────────────────────────────┘\n\n");
}

int main() {
    print_banner();
    demonstrate_unhooking();
    demonstrate_sleep_obfuscation();
    show_detection_methods();
    
    printf(CYAN "  ═══ CONCLUSIÓN ═══\n" RESET);
    printf("  Unhooking + Sleep Obfuscation representan el estado del arte\n");
    printf("  en evasión de EDR (2024-2025):\n\n");
    printf("  • Unhooking elimina la visibilidad del EDR en user-mode\n");
    printf("  • Sleep Obfuscation oculta el beacon durante el 99%% del tiempo\n");
    printf("  • Combinados: el EDR no puede ver NI interceptar NI escanear\n\n");
    printf("  " RED "Defensa:" RESET " Requiere telemetría a nivel KERNEL:\n");
    printf("  • ETW providers (no bypasseables desde user-mode)\n");
    printf("  • Kernel callbacks\n");
    printf("  • Hardware-assisted monitoring (Intel PT, VBS)\n\n");
    
    return 0;
}
