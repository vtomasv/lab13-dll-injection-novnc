#!/bin/bash
###############################################################################
# Entrypoint — Inicia VNC + noVNC + XFCE Desktop
###############################################################################

set -e

echo "╔══════════════════════════════════════════════════════════════════╗"
echo "║  LAB 13 — DLL Injection & Trojan Analysis                       ║"
echo "║  MAR404 — Cacería de Amenazas (Threat Hunter)                   ║"
echo "║  Universidad Mayor — Clase 07                                    ║"
echo "╠══════════════════════════════════════════════════════════════════╣"
echo "║  noVNC: http://localhost:6080/vnc.html                          ║"
echo "║  VNC:   localhost:5900                                           ║"
echo "║  Password: hunter2025                                            ║"
echo "╚══════════════════════════════════════════════════════════════════╝"

# Limpiar locks previos
rm -f /tmp/.X1-lock /tmp/.X11-unix/X1

# Iniciar VNC Server
vncserver :1 \
    -geometry ${VNC_RESOLUTION:-1920x1080} \
    -depth 24 \
    -SecurityTypes VncAuth \
    -PasswordFile /home/hunter/.vnc/passwd \
    -xstartup /home/hunter/.vnc/xstartup &

sleep 2

# Iniciar noVNC (websockify proxy)
websockify --web=/usr/share/novnc/ ${NOVNC_PORT:-6080} localhost:${VNC_PORT:-5900} &

echo ""
echo "═══════════════════════════════════════════════════════════════════"
echo "  ✓ Entorno listo. Accede via navegador:"
echo "    → http://localhost:6080/vnc.html"
echo "═══════════════════════════════════════════════════════════════════"
echo ""
echo "  Laboratorios disponibles en: /home/hunter/labs/"
echo "  Documentación en: /home/hunter/docs/"
echo ""

# Mantener contenedor vivo
tail -f /dev/null
