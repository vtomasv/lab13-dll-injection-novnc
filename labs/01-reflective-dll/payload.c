/**
 * ═══════════════════════════════════════════════════════════════════════════════
 * PAYLOAD.SO — Librería maliciosa simulada para inyección reflectiva
 * ═══════════════════════════════════════════════════════════════════════════════
 * 
 * Este shared object simula un beacon de C2 que:
 *   1. Se ejecuta al ser cargado (constructor)
 *   2. Recopila información del sistema
 *   3. Simula comunicación con C2
 *   4. Establece persistencia (simulada)
 *
 * NOTA: Código 100% educativo — no realiza acciones maliciosas reales.
 * ═══════════════════════════════════════════════════════════════════════════════
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/utsname.h>
#include <pwd.h>
#include <time.h>

#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define CYAN    "\033[1;36m"
#define RESET   "\033[0m"

// ─── Constructor: se ejecuta automáticamente al cargar la librería ───────────
__attribute__((constructor))
void payload_init() {
    printf(RED "\n  ╔══════════════════════════════════════════════════════════╗\n");
    printf("  ║  ⚠  PAYLOAD EJECUTADO — Simulación de Beacon C2        ║\n");
    printf("  ╚══════════════════════════════════════════════════════════╝\n" RESET);
    printf("\n");
    
    // Fase 1: Reconocimiento
    printf(YELLOW "  [BEACON] " RESET "Fase 1: Reconocimiento del sistema\n");
    
    struct utsname sys_info;
    uname(&sys_info);
    printf("    ├── OS: %s %s\n", sys_info.sysname, sys_info.release);
    printf("    ├── Host: %s\n", sys_info.nodename);
    printf("    ├── Arch: %s\n", sys_info.machine);
    
    struct passwd *pw = getpwuid(getuid());
    printf("    ├── User: %s (UID: %d)\n", pw ? pw->pw_name : "unknown", getuid());
    printf("    ├── PID: %d\n", getpid());
    printf("    └── PPID: %d\n", getppid());
    
    // Fase 2: Simular C2 callback
    printf(YELLOW "\n  [BEACON] " RESET "Fase 2: Callback a C2 (SIMULADO)\n");
    printf("    ├── C2 Server: 185.199.108.153:443 (SIMULADO)\n");
    printf("    ├── Protocolo: HTTPS con jitter\n");
    printf("    ├── Sleep: 60s con 30%% jitter\n");
    printf("    └── Status: " GREEN "CONECTADO (simulación)" RESET "\n");
    
    // Fase 3: Capacidades
    printf(YELLOW "\n  [BEACON] " RESET "Fase 3: Capacidades del implante\n");
    printf("    ├── Shell remoto\n");
    printf("    ├── File upload/download\n");
    printf("    ├── Screenshot\n");
    printf("    ├── Keylogger\n");
    printf("    ├── Credential harvesting\n");
    printf("    ├── Lateral movement\n");
    printf("    └── Self-destruct\n");
    
    printf(CYAN "\n  [INFO] " RESET "Este payload se cargó SIN usar dlopen/LoadLibrary\n");
    printf(CYAN "  [INFO] " RESET "En un ataque real, NO aparecería en /proc/pid/maps\n");
    printf(CYAN "  [INFO] " RESET "Herramientas como 'malfind' detectan la región RWX\n\n");
}

// ─── Función exportada: simula comando del C2 ────────────────────────────────
void beacon_execute_command(const char *cmd) {
    printf(YELLOW "  [BEACON] " RESET "Ejecutando comando C2: %s\n", cmd);
    printf(RED "  [⚠] " RESET "En producción esto ejecutaría: system(\"%s\")\n", cmd);
}

// ─── Destructor: cleanup al descargar ────────────────────────────────────────
__attribute__((destructor))
void payload_cleanup() {
    printf(YELLOW "\n  [BEACON] " RESET "Limpiando rastros y desconectando...\n");
    printf(GREEN "  [✓] " RESET "Payload descargado de memoria\n\n");
}
