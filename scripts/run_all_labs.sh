#!/bin/bash
###############################################################################
# RUN ALL LABS — Script maestro para ejecutar todas las demostraciones
# MAR404 — Cacería de Amenazas (Threat Hunter) — Clase 07
###############################################################################

CYAN='\033[1;36m'
RED='\033[1;31m'
GREEN='\033[1;32m'
YELLOW='\033[1;33m'
BLUE='\033[1;34m'
RESET='\033[0m'
BOLD='\033[1m'

LAB_DIR="/home/hunter/labs"

print_header() {
    clear
    echo -e "${CYAN}"
    echo "╔══════════════════════════════════════════════════════════════════════╗"
    echo "║                                                                      ║"
    echo "║   LAB 13 — DLL INJECTION & TROJAN ANALYSIS                          ║"
    echo "║   MAR404 — Cacería de Amenazas (Threat Hunter)                      ║"
    echo "║   Universidad Mayor — Clase 07                                       ║"
    echo "║                                                                      ║"
    echo "╚══════════════════════════════════════════════════════════════════════╝"
    echo -e "${RESET}"
    echo ""
}

print_menu() {
    echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
    echo -e "  ${BOLD}LABORATORIOS DISPONIBLES${RESET}"
    echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
    echo ""
    echo -e "  ${GREEN}[1]${RESET} Reflective DLL Injection (T1055.001)"
    echo -e "      └── Inyección de librería sin LoadLibrary/dlopen"
    echo ""
    echo -e "  ${GREEN}[2]${RESET} DLL Side-Loading (T1574.002)"
    echo -e "      └── Escenario: OneDriveUpdater.exe + version.dll maliciosa"
    echo ""
    echo -e "  ${GREEN}[3]${RESET} Module Stomping"
    echo -e "      └── Sobreescritura de módulo legítimo en memoria"
    echo ""
    echo -e "  ${GREEN}[4]${RESET} Troyanos Modernos en Memoria (2024-2025)"
    echo -e "      └── Emotet, Qakbot, Raspberry Robin — perfilado completo"
    echo ""
    echo -e "  ${GREEN}[5]${RESET} Evasión EDR: Direct Syscalls"
    echo -e "      └── Bypass de hooks en ntdll.dll mediante syscalls directas"
    echo ""
    echo -e "  ${GREEN}[6]${RESET} Evasión EDR: Unhooking + Sleep Obfuscation"
    echo -e "      └── Restaurar ntdll + cifrar beacon durante sleep"
    echo ""
    echo -e "  ${YELLOW}[7]${RESET} Compilar TODOS los laboratorios"
    echo -e "  ${YELLOW}[8]${RESET} Ejecutar TODOS en secuencia"
    echo -e "  ${RED}[0]${RESET} Salir"
    echo ""
    echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
}

wait_for_key() {
    echo ""
    echo -e "${YELLOW}  Presione ENTER para continuar...${RESET}"
    read
}

run_lab() {
    local lab_num=$1
    local lab_dir=""
    local lab_name=""
    
    case $lab_num in
        1) lab_dir="01-reflective-dll"; lab_name="Reflective DLL Injection" ;;
        2) lab_dir="02-dll-sideloading"; lab_name="DLL Side-Loading" ;;
        3) lab_dir="03-module-stomping"; lab_name="Module Stomping" ;;
        4) lab_dir="04-trojans-memory"; lab_name="Troyanos Modernos" ;;
        5) lab_dir="05-edr-direct-syscalls"; lab_name="Direct Syscalls" ;;
        6) lab_dir="06-edr-unhooking-sleep"; lab_name="Unhooking + Sleep Obfuscation" ;;
    esac
    
    echo ""
    echo -e "${CYAN}═══════════════════════════════════════════════════════════════${RESET}"
    echo -e "  Ejecutando: ${BOLD}$lab_name${RESET}"
    echo -e "${CYAN}═══════════════════════════════════════════════════════════════${RESET}"
    echo ""
    
    cd "$LAB_DIR/$lab_dir"
    
    if [ $lab_num -eq 4 ]; then
        python3 trojan_profiler.py all
    else
        make -s demo 2>/dev/null || make -s all && make -s demo
    fi
    
    cd "$LAB_DIR"
}

compile_all() {
    echo -e "\n${YELLOW}  Compilando todos los laboratorios...${RESET}\n"
    
    for dir in "$LAB_DIR"/*/; do
        if [ -f "$dir/Makefile" ]; then
            echo -e "  ${BLUE}[BUILD]${RESET} $(basename $dir)..."
            make -C "$dir" -s all 2>/dev/null
            if [ $? -eq 0 ]; then
                echo -e "  ${GREEN}[✓]${RESET} $(basename $dir) compilado exitosamente"
            else
                echo -e "  ${RED}[✗]${RESET} $(basename $dir) — error de compilación"
            fi
        fi
    done
    
    echo -e "\n${GREEN}  Compilación completada.${RESET}"
}

# ─── Main Loop ────────────────────────────────────────────────────────────────
while true; do
    print_header
    print_menu
    
    echo -ne "\n  ${BOLD}Seleccione laboratorio [0-8]: ${RESET}"
    read choice
    
    case $choice in
        1|2|3|4|5|6)
            run_lab $choice
            wait_for_key
            ;;
        7)
            compile_all
            wait_for_key
            ;;
        8)
            echo -e "\n${BOLD}  Ejecutando todos los laboratorios en secuencia...${RESET}\n"
            for i in 1 2 3 4 5 6; do
                run_lab $i
                echo ""
                echo -e "${YELLOW}  ─── Siguiente laboratorio en 3 segundos ───${RESET}"
                sleep 3
            done
            wait_for_key
            ;;
        0)
            echo -e "\n${GREEN}  ¡Hasta la próxima, Threat Hunter!${RESET}\n"
            exit 0
            ;;
        *)
            echo -e "\n${RED}  Opción inválida. Intente de nuevo.${RESET}"
            sleep 1
            ;;
    esac
done
