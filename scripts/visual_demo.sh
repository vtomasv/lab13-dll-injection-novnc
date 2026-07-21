#!/bin/bash
###############################################################################
# VISUAL DEMO — Demostración visual de todas las técnicas
# Muestra diagramas ASCII animados del flujo de cada ataque
###############################################################################

CYAN='\033[1;36m'
RED='\033[1;31m'
GREEN='\033[1;32m'
YELLOW='\033[1;33m'
BLUE='\033[1;34m'
MAGENTA='\033[1;35m'
RESET='\033[0m'
BOLD='\033[1m'
DIM='\033[2m'

slow_echo() {
    echo -e "$1"
    sleep 0.5
}

animate_flow() {
    local steps=("$@")
    for step in "${steps[@]}"; do
        echo -e "  $step"
        sleep 0.8
    done
}

clear
echo -e "${CYAN}"
cat << 'EOF'
╔══════════════════════════════════════════════════════════════════════════════╗
║                                                                              ║
║   ██████╗ ██╗     ██╗          ██╗███╗   ██╗     ██╗███████╗ ██████╗████████╗║
║   ██╔══██╗██║     ██║          ██║████╗  ██║     ██║██╔════╝██╔════╝╚══██╔══╝║
║   ██║  ██║██║     ██║          ██║██╔██╗ ██║     ██║█████╗  ██║        ██║   ║
║   ██║  ██║██║     ██║          ██║██║╚██╗██║██   ██║██╔══╝  ██║        ██║   ║
║   ██████╔╝███████╗███████╗     ██║██║ ╚████║╚█████╔╝███████╗╚██████╗   ██║   ║
║   ╚═════╝ ╚══════╝╚══════╝     ╚═╝╚═╝  ╚═══╝ ╚════╝ ╚══════╝ ╚═════╝   ╚═╝   ║
║                                                                              ║
║   & TROJAN ANALYSIS — Visual Demonstration                                   ║
║   MAR404 — Cacería de Amenazas (Threat Hunter)                               ║
║                                                                              ║
╚══════════════════════════════════════════════════════════════════════════════╝
EOF
echo -e "${RESET}"
sleep 2

# ═══════════════════════════════════════════════════════════════════════════════
# DEMO 1: DLL SIDE-LOADING ATTACK FLOW
# ═══════════════════════════════════════════════════════════════════════════════

clear
echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo -e "  ${RED}ATAQUE: DLL SIDE-LOADING (T1574.002)${RESET}"
echo -e "  ${DIM}Escenario: APT29 usando OneDriveUpdater.exe${RESET}"
echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo ""
sleep 1

echo -e "  ${YELLOW}[FASE 1]${RESET} Atacante prepara el payload:"
echo ""
sleep 0.5

echo -e "  ┌─────────────────────────────────────────────────────────────────────┐"
echo -e "  │  ${RED}ATACANTE${RESET}                                                          │"
echo -e "  │                                                                     │"
echo -e "  │  1. Identifica: OneDriveUpdater.exe importa version.dll             │"
echo -e "  │  2. Crea: version.dll maliciosa que proxea funciones reales         │"
echo -e "  │  3. Empaqueta: OneDriveUpdater.exe + version.dll en ZIP             │"
echo -e "  │  4. Entrega: Spear-phishing con adjunto                            │"
echo -e "  └─────────────────────────────────────────────────────────────────────┘"
echo ""
sleep 2

echo -e "  ${YELLOW}[FASE 2]${RESET} Víctima ejecuta el binario legítimo:"
echo ""
sleep 0.5

slow_echo "  ┌──────────────────┐"
slow_echo "  │ OneDriveUpdater  │ ← Firmado por Microsoft (legítimo)"
slow_echo "  │    .exe          │"
slow_echo "  └────────┬─────────┘"
slow_echo "           │"
slow_echo "           │ LoadLibrary(\"version.dll\")"
slow_echo "           │"
slow_echo "           │ ${RED}Busca primero en el directorio actual${RESET}"
slow_echo "           ▼"
slow_echo "  ┌──────────────────┐"
slow_echo "  │ ${RED}version.dll${RESET}      │ ← ${RED}MALICIOSA (mismo directorio)${RESET}"
slow_echo "  │ ${RED}(proxy DLL)${RESET}      │"
slow_echo "  └────────┬─────────┘"
slow_echo "           │"
slow_echo "           ├──────────────────────────────────────┐"
slow_echo "           │                                      │"
slow_echo "           ▼                                      ▼"
slow_echo "  ┌──────────────────┐               ┌──────────────────┐"
slow_echo "  │ ${GREEN}Funciones reales${RESET} │               │ ${RED}PAYLOAD MALICIOSO${RESET} │"
slow_echo "  │ (forward a       │               │ • C2 beacon      │"
slow_echo "  │  System32\\       │               │ • Keylogger      │"
slow_echo "  │  version.dll)    │               │ • Credential     │"
slow_echo "  │                  │               │   dumping        │"
slow_echo "  └──────────────────┘               └──────────────────┘"
echo ""
echo -e "  ${RED}RESULTADO:${RESET} El malware se ejecuta en contexto de un proceso legítimo"
echo -e "  ${RED}         ${RESET} firmado por Microsoft → EDR confía en él"
echo ""
sleep 2

echo -e "  ${GREEN}[DETECCIÓN]${RESET} ¿Cómo lo cazamos?"
echo ""
echo -e "  ┌─────────────────────────────────────────────────────────────────────┐"
echo -e "  │ 1. version.dll en directorio de usuario (no System32)              │"
echo -e "  │ 2. version.dll sin firma digital válida                            │"
echo -e "  │ 3. OneDriveUpdater.exe fuera de su directorio normal               │"
echo -e "  │ 4. Conexiones de red desde OneDriveUpdater a IPs desconocidas      │"
echo -e "  └─────────────────────────────────────────────────────────────────────┘"
echo ""

echo -e "${YELLOW}  Presione ENTER para continuar...${RESET}"
read

# ═══════════════════════════════════════════════════════════════════════════════
# DEMO 2: DIRECT SYSCALL vs HOOKED CALL
# ═══════════════════════════════════════════════════════════════════════════════

clear
echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo -e "  ${RED}EVASIÓN: DIRECT SYSCALLS${RESET}"
echo -e "  ${DIM}Bypass de hooks EDR en ntdll.dll${RESET}"
echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo ""
sleep 1

echo -e "  ${CYAN}Flujo NORMAL (EDR puede ver):${RESET}"
echo ""
slow_echo "  ┌──────────┐    ┌──────────────┐    ┌──────────┐    ┌──────────┐"
slow_echo "  │ Malware  │───▶│  ntdll.dll   │───▶│ ${RED}EDR HOOK${RESET} │───▶│  Kernel  │"
slow_echo "  │          │    │  (hookeada)  │    │ (analiza)│    │          │"
slow_echo "  └──────────┘    └──────────────┘    └──────────┘    └──────────┘"
echo ""
echo -e "  ${RED}  ↑ El EDR intercepta y analiza cada llamada${RESET}"
echo ""
sleep 2

echo -e "  ${CYAN}Flujo con DIRECT SYSCALL (EDR NO puede ver):${RESET}"
echo ""
slow_echo "  ┌──────────┐                                       ┌──────────┐"
slow_echo "  │ Malware  │──────────── ${RED}SYSCALL directa${RESET} ─────────▶│  Kernel  │"
slow_echo "  │          │     (bypasea ntdll completamente)      │          │"
slow_echo "  └──────────┘                                       └──────────┘"
echo ""
echo -e "  ${GREEN}  ↑ El EDR NO ve esta llamada (no pasa por sus hooks)${RESET}"
echo ""
sleep 2

echo -e "  ${YELLOW}Assembly del bypass:${RESET}"
echo ""
echo -e "  ┌─────────────────────────────────────────────────────────────────────┐"
echo -e "  │ ; En lugar de llamar ntdll!NtAllocateVirtualMemory:                 │"
echo -e "  │ ;   call [ntdll+0x1234]  ← esto sería interceptado                │"
echo -e "  │ ;                                                                   │"
echo -e "  │ ; El atacante ejecuta directamente:                                 │"
echo -e "  │ mov r10, rcx            ; primer argumento                          │"
echo -e "  │ mov eax, ${RED}0x18${RESET}            ; SSN (System Service Number)             │"
echo -e "  │ ${RED}syscall${RESET}                   ; ← instrucción directa al kernel         │"
echo -e "  │ ret                                                                 │"
echo -e "  └─────────────────────────────────────────────────────────────────────┘"
echo ""
sleep 2

echo -e "  ${GREEN}[CAZA]${RESET} ¿Cómo detectar Direct Syscalls?"
echo ""
echo -e "  ┌─────────────────────────────────────────────────────────────────────┐"
echo -e "  │ 1. ${BOLD}RIP Check:${RESET} Si SYSCALL ejecuta desde fuera de ntdll → sospechoso│"
echo -e "  │ 2. ${BOLD}ETW:${RESET} Microsoft-Windows-Threat-Intelligence (kernel-level)      │"
echo -e "  │ 3. ${BOLD}Call Stack:${RESET} Frame más bajo NO es ntdll → Direct Syscall        │"
echo -e "  │ 4. ${BOLD}strace/ltrace:${RESET} Si ltrace no ve la call pero strace sí         │"
echo -e "  └─────────────────────────────────────────────────────────────────────┘"
echo ""

echo -e "${YELLOW}  Presione ENTER para continuar...${RESET}"
read

# ═══════════════════════════════════════════════════════════════════════════════
# DEMO 3: SLEEP OBFUSCATION TIMELINE
# ═══════════════════════════════════════════════════════════════════════════════

clear
echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo -e "  ${RED}EVASIÓN: SLEEP OBFUSCATION${RESET}"
echo -e "  ${DIM}Cifrar beacon en memoria durante el sleep${RESET}"
echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo ""
sleep 1

echo -e "  ${CYAN}Timeline de un beacon con Sleep Obfuscation:${RESET}"
echo ""
echo -e "  Tiempo ──────────────────────────────────────────────────────────────▶"
echo ""

# Fase activa
echo -ne "  "
echo -ne "${RED}█${RESET}"
sleep 0.1
echo -ne "${RED}█${RESET}"
sleep 0.1
echo -ne "${RED}█${RESET}"
echo -ne "  "

# Fase sleep (cifrado)
for i in $(seq 1 20); do
    echo -ne "${GREEN}░${RESET}"
    sleep 0.1
done
echo -ne "  "

# Fase activa
echo -ne "${RED}█${RESET}"
sleep 0.1
echo -ne "${RED}█${RESET}"
sleep 0.1
echo -ne "${RED}█${RESET}"
echo -ne "  "

# Fase sleep
for i in $(seq 1 20); do
    echo -ne "${GREEN}░${RESET}"
    sleep 0.1
done
echo -ne "  "

# Fase activa
echo -ne "${RED}█${RESET}"
sleep 0.1
echo -ne "${RED}█${RESET}"
sleep 0.1
echo -ne "${RED}█${RESET}"
echo ""
echo ""

echo -e "  ${RED}███${RESET} = Beacon ACTIVO (descifrado, ejecutando C2 callback) ~2-5 seg"
echo -e "  ${GREEN}░░░${RESET} = Beacon DORMIDO (cifrado en memoria) ~60 seg"
echo ""
sleep 1

echo -e "  ${YELLOW}Detalle del ciclo:${RESET}"
echo ""
slow_echo "  ┌─── ACTIVO ───┐     ┌─── DORMIDO ───────────────────────────────┐"
slow_echo "  │              │     │                                            │"
slow_echo "  │ 1. Descifrar │     │ 1. Cifrar beacon (AES/XOR/RC4)            │"
slow_echo "  │ 2. RW → RX   │     │ 2. Cambiar permisos: RX → RW             │"
slow_echo "  │ 3. Callback  │     │ 3. Sleep(60000)                           │"
slow_echo "  │ 4. Ejecutar  │     │ 4. Esperar timer                          │"
slow_echo "  │              │     │                                            │"
slow_echo "  │ ${RED}DETECTABLE${RESET}   │     │ ${GREEN}INDETECTABLE${RESET} (solo bytes random)        │"
slow_echo "  └──────────────┘     └────────────────────────────────────────────┘"
echo ""
sleep 2

echo -e "  ${RED}⚠ Implicación para el Threat Hunter:${RESET}"
echo ""
echo -e "  El beacon solo es detectable durante el ${RED}~5%${RESET} del tiempo."
echo -e "  Si tu scan de memoria ocurre durante el sleep → ${GREEN}NO lo encontrarás.${RESET}"
echo ""
echo -e "  ${GREEN}Estrategia de caza:${RESET}"
echo -e "    1. Buscar cambios cíclicos de permisos de memoria (RX↔RW)"
echo -e "    2. Buscar regiones con entropía alta (cifrado)"
echo -e "    3. Monitorear con ETW: NtProtectVirtualMemory repetido"
echo -e "    4. Usar hardware breakpoints en las regiones sospechosas"
echo ""

echo -e "${YELLOW}  Presione ENTER para continuar...${RESET}"
read

# ═══════════════════════════════════════════════════════════════════════════════
# RESUMEN FINAL
# ═══════════════════════════════════════════════════════════════════════════════

clear
echo -e "${CYAN}"
echo "╔══════════════════════════════════════════════════════════════════════════════╗"
echo "║                     RESUMEN — TÉCNICAS CUBIERTAS                            ║"
echo "╠══════════════════════════════════════════════════════════════════════════════╣"
echo "║                                                                              ║"
echo "║  INYECCIÓN:                                                                  ║"
echo "║  ┌────────────────────────┬────────────────────────────────────────────┐    ║"
echo "║  │ Reflective DLL         │ Carga sin LoadLibrary, invisible en PEB    │    ║"
echo "║  │ DLL Side-Loading       │ Proxy DLL en directorio de app legítima    │    ║"
echo "║  │ Module Stomping        │ Sobreescribe .text de DLL legítima         │    ║"
echo "║  └────────────────────────┴────────────────────────────────────────────┘    ║"
echo "║                                                                              ║"
echo "║  EVASIÓN DE EDR:                                                             ║"
echo "║  ┌────────────────────────┬────────────────────────────────────────────┐    ║"
echo "║  │ Direct Syscalls        │ Bypasea hooks ejecutando SYSCALL directa   │    ║"
echo "║  │ Unhooking              │ Restaura ntdll.dll original desde disco    │    ║"
echo "║  │ Sleep Obfuscation      │ Cifra beacon durante sleep (99% del tiempo)│    ║"
echo "║  └────────────────────────┴────────────────────────────────────────────┘    ║"
echo "║                                                                              ║"
echo "║  TROYANOS MODERNOS:                                                          ║"
echo "║  ┌────────────────────────┬────────────────────────────────────────────┐    ║"
echo "║  │ Emotet                 │ Loader → Ransomware (Process Hollowing)    │    ║"
echo "║  │ Qakbot                 │ HTML Smuggling → ISO → DLL Side-Loading    │    ║"
echo "║  │ Raspberry Robin        │ USB worm → msiexec abuse → Multi-loader   │    ║"
echo "║  └────────────────────────┴────────────────────────────────────────────┘    ║"
echo "║                                                                              ║"
echo "╚══════════════════════════════════════════════════════════════════════════════╝"
echo -e "${RESET}"
echo ""
echo -e "  ${BOLD}Para ejecutar los laboratorios prácticos:${RESET}"
echo -e "    ${GREEN}\$ ./scripts/run_all_labs.sh${RESET}"
echo ""
echo -e "  ${BOLD}Documentación completa:${RESET}"
echo -e "    ${GREEN}\$ cat docs/GUIA_LABORATORIO.md${RESET}"
echo ""
