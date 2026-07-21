#!/bin/bash
###############################################################################
# SIDELOAD DETECTOR — Herramienta de Caza para DLL Side-Loading
# Equivalente Linux: detecta librerías cargadas desde paths sospechosos
###############################################################################

CYAN='\033[1;36m'
RED='\033[1;31m'
GREEN='\033[1;32m'
YELLOW='\033[1;33m'
BLUE='\033[1;34m'
RESET='\033[0m'
BOLD='\033[1m'

echo -e "${CYAN}"
echo "╔══════════════════════════════════════════════════════════════════╗"
echo "║  SIDELOAD DETECTOR — Busca librerías en paths sospechosos      ║"
echo "║  Equivalente a: Sysmon Event ID 7 + Sigma Rule                 ║"
echo "╚══════════════════════════════════════════════════════════════════╝"
echo -e "${RESET}"

echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo -e "  CHECK 1: Librerías .so en directorios de usuario"
echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo ""

# Buscar .so en directorios de usuario (sospechoso)
SUSPICIOUS_PATHS=$(find /home -name "*.so" -type f 2>/dev/null)
if [ -n "$SUSPICIOUS_PATHS" ]; then
    echo -e "  ${RED}⚠ HALLAZGOS SOSPECHOSOS:${RESET}"
    while IFS= read -r lib; do
        echo -e "    ${RED}├──${RESET} $lib"
        echo -e "    │   Tamaño: $(stat -c%s "$lib" 2>/dev/null || echo "N/A") bytes"
        echo -e "    │   Modificado: $(stat -c%y "$lib" 2>/dev/null | cut -d. -f1)"
        echo -e "    │   MD5: $(md5sum "$lib" 2>/dev/null | cut -d' ' -f1)"
        # Check if it has suspicious exports
        EXPORTS=$(nm -D "$lib" 2>/dev/null | grep -c " T ")
        echo -e "    │   Exports: $EXPORTS funciones"
        echo ""
    done <<< "$SUSPICIOUS_PATHS"
else
    echo -e "  ${GREEN}✓ No se encontraron librerías en paths de usuario${RESET}"
fi

echo ""
echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo -e "  CHECK 2: LD_PRELOAD en procesos activos"
echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo ""

# Buscar LD_PRELOAD en entornos de procesos
PRELOAD_FOUND=0
for pid_dir in /proc/[0-9]*; do
    pid=$(basename "$pid_dir")
    if [ -r "$pid_dir/environ" ]; then
        PRELOAD=$(tr '\0' '\n' < "$pid_dir/environ" 2>/dev/null | grep "LD_PRELOAD")
        if [ -n "$PRELOAD" ]; then
            COMM=$(cat "$pid_dir/comm" 2>/dev/null)
            echo -e "  ${RED}⚠ PID $pid ($COMM): $PRELOAD${RESET}"
            PRELOAD_FOUND=1
        fi
    fi
done

if [ $PRELOAD_FOUND -eq 0 ]; then
    echo -e "  ${GREEN}✓ No se encontró LD_PRELOAD en procesos activos${RESET}"
fi

echo ""
echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo -e "  CHECK 3: Librerías cargadas desde paths no estándar"
echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo ""

# Revisar /proc/*/maps para librerías fuera de /usr/lib y /lib
for pid_dir in /proc/[0-9]*; do
    pid=$(basename "$pid_dir")
    if [ -r "$pid_dir/maps" ]; then
        UNUSUAL=$(grep '\.so' "$pid_dir/maps" 2>/dev/null | grep -v '/usr/lib\|/lib/\|/usr/local/lib\|\[vdso\]\|\[vvar\]' | grep -v '^\s*$')
        if [ -n "$UNUSUAL" ]; then
            COMM=$(cat "$pid_dir/comm" 2>/dev/null)
            echo -e "  ${YELLOW}⚠ PID $pid ($COMM) — Librerías en paths no estándar:${RESET}"
            echo "$UNUSUAL" | head -5 | while read -r line; do
                echo -e "    ${YELLOW}├──${RESET} $line"
            done
            echo ""
        fi
    fi
done

echo ""
echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo -e "  CHECK 4: Archivos .so modificados recientemente"
echo -e "${BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━${RESET}"
echo ""

RECENT=$(find / -name "*.so" -mmin -60 -type f 2>/dev/null | grep -v '/proc\|/sys')
if [ -n "$RECENT" ]; then
    echo -e "  ${YELLOW}⚠ Librerías modificadas en la última hora:${RESET}"
    echo "$RECENT" | while read -r lib; do
        echo -e "    ${YELLOW}├──${RESET} $lib ($(stat -c%y "$lib" 2>/dev/null | cut -d. -f1))"
    done
else
    echo -e "  ${GREEN}✓ No hay librerías modificadas recientemente${RESET}"
fi

echo ""
echo -e "${CYAN}═══ Escaneo completado ═══${RESET}"
echo ""
