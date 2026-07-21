/**
 * ═══════════════════════════════════════════════════════════════════════════════
 * libversion_malicious.so — Simulación de version.dll maliciosa (Side-Loading)
 * ═══════════════════════════════════════════════════════════════════════════════
 * 
 * Simula una DLL que:
 *   1. Exporta las mismas funciones que la DLL legítima (proxy)
 *   2. Ejecuta payload malicioso en DllMain (constructor)
 *   3. Redirige llamadas legítimas a la DLL original
 * ═══════════════════════════════════════════════════════════════════════════════
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <time.h>

#define RED     "\033[1;31m"
#define GREEN   "\033[1;32m"
#define YELLOW  "\033[1;33m"
#define CYAN    "\033[1;36m"
#define RESET   "\033[0m"

// ─── Constructor: Equivalente a DllMain(DLL_PROCESS_ATTACH) ──────────────────
__attribute__((constructor))
void dll_main_attach() {
    printf(RED "\n  ╔══════════════════════════════════════════════════════════╗\n");
    printf("  ║  ⚠  version.dll MALICIOSA — Side-Load Exitoso!         ║\n");
    printf("  ╚══════════════════════════════════════════════════════════╝\n" RESET);
    printf("\n");
    printf(RED "  [SIDE-LOAD]" RESET " DllMain ejecutado en contexto de proceso legítimo\n");
    printf(RED "  [SIDE-LOAD]" RESET " PID: %d | PPID: %d\n", getpid(), getppid());
    printf(RED "  [SIDE-LOAD]" RESET " El EDR ve: 'OneDriveUpdater.exe cargó version.dll'\n");
    printf(RED "  [SIDE-LOAD]" RESET " Realidad: version.dll es MALICIOSA\n\n");
    
    // Simular actividad maliciosa
    printf(YELLOW "  [STAGE 1]" RESET " Descifrar configuración C2...\n");
    usleep(500000);
    printf(YELLOW "  [STAGE 2]" RESET " Crear thread para beacon...\n");
    usleep(300000);
    printf(YELLOW "  [STAGE 3]" RESET " Establecer persistencia (HKCU\\Run)...\n");
    usleep(200000);
    printf(GREEN "  [STAGE 4]" RESET " Beacon activo — esperando comandos del C2\n\n");
}

// ─── Funciones proxy (simulan exports legítimos de version.dll) ──────────────

// En Windows real, estas funciones redirigirían a la version.dll original
void GetFileVersionInfoA(const char *filename, int handle, int len, void *data) {
    printf(CYAN "  [PROXY]" RESET " GetFileVersionInfoA('%s') → redirigido a DLL original\n", filename);
    // En ataque real: LoadLibrary("version_orig.dll") y llamar la función real
}

void GetFileVersionInfoW(const void *filename, int handle, int len, void *data) {
    printf(CYAN "  [PROXY]" RESET " GetFileVersionInfoW() → redirigido a DLL original\n");
}

int VerQueryValueA(const void *block, const char *sub_block, void **buffer, unsigned int *len) {
    printf(CYAN "  [PROXY]" RESET " VerQueryValueA('%s') → redirigido a DLL original\n", sub_block);
    return 1;
}

int GetFileVersionInfoSizeA(const char *filename, int *handle) {
    printf(CYAN "  [PROXY]" RESET " GetFileVersionInfoSizeA('%s') → redirigido\n", filename);
    return 256;
}

// ─── Payload malicioso exportado ─────────────────────────────────────────────
void malicious_payload() {
    printf(RED "\n  [PAYLOAD]" RESET " Ejecutando payload malicioso...\n");
    printf("    ├── Recopilando credenciales (LSASS dump simulado)\n");
    printf("    ├── Escaneando red interna (10.0.0.0/24)\n");
    printf("    ├── Exfiltrando datos via HTTPS\n");
    printf("    └── Instalando backdoor persistente\n\n");
}

// ─── Destructor ──────────────────────────────────────────────────────────────
__attribute__((destructor))
void dll_main_detach() {
    printf(YELLOW "  [SIDE-LOAD]" RESET " version.dll descargada — limpiando rastros\n\n");
}
