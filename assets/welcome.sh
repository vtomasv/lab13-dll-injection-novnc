#!/bin/bash
###############################################################################
# Welcome message — Se muestra al abrir terminal en el escritorio
###############################################################################

CYAN='\033[1;36m'
RED='\033[1;31m'
GREEN='\033[1;32m'
YELLOW='\033[1;33m'
RESET='\033[0m'
BOLD='\033[1m'

echo -e "${CYAN}"
echo "╔══════════════════════════════════════════════════════════════════════╗"
echo "║                                                                      ║"
echo "║   LAB 13 — DLL INJECTION & TROJAN ANALYSIS                          ║"
echo "║   MAR404 — Cacería de Amenazas (Threat Hunter)                      ║"
echo "║   Universidad Mayor — Clase 07                                       ║"
echo "║                                                                      ║"
echo "╠══════════════════════════════════════════════════════════════════════╣"
echo "║                                                                      ║"
echo "║   Laboratorios:    /home/hunter/labs/                                ║"
echo "║   Documentación:   /home/hunter/docs/                                ║"
echo "║   Herramientas:    /home/hunter/tools/                               ║"
echo "║   Scripts:         /home/hunter/scripts/                             ║"
echo "║                                                                      ║"
echo "╠══════════════════════════════════════════════════════════════════════╣"
echo "║                                                                      ║"
echo "║   Comandos rápidos:                                                  ║"
echo "║     • ./scripts/run_all_labs.sh  → Menú interactivo                 ║"
echo "║     • ./scripts/visual_demo.sh   → Demo visual animada              ║"
echo "║                                                                      ║"
echo "╚══════════════════════════════════════════════════════════════════════╝"
echo -e "${RESET}"
echo ""
echo -e "  ${YELLOW}Técnicas cubiertas:${RESET}"
echo -e "    ${GREEN}[1]${RESET} Reflective DLL Injection (T1055.001)"
echo -e "    ${GREEN}[2]${RESET} DLL Side-Loading (T1574.002)"
echo -e "    ${GREEN}[3]${RESET} Module Stomping"
echo -e "    ${GREEN}[4]${RESET} Troyanos Modernos (Emotet, Qakbot, Raspberry Robin)"
echo -e "    ${GREEN}[5]${RESET} Direct Syscalls (EDR Evasion)"
echo -e "    ${GREEN}[6]${RESET} Unhooking + Sleep Obfuscation"
echo ""
echo -e "  ${RED}⚠ ADVERTENCIA:${RESET} Entorno exclusivamente educativo."
echo -e "  ${RED}  El uso indebido de estas técnicas puede constituir un delito.${RESET}"
echo ""
