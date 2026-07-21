#!/bin/bash
###############################################################################
# Entrypoint — Inicia VNC + noVNC + XFCE Desktop
###############################################################################

echo "╔══════════════════════════════════════════════════════════════════╗"
echo "║  LAB 13 — DLL Injection & Trojan Analysis                       ║"
echo "║  MAR404 — Cacería de Amenazas (Threat Hunter)                   ║"
echo "║  Universidad Mayor — Clase 07                                    ║"
echo "╠══════════════════════════════════════════════════════════════════╣"
echo "║  noVNC: http://localhost:6080/vnc.html                          ║"
echo "║  VNC:   localhost:5900                                           ║"
echo "║  Password: hunter20                                              ║"
echo "╚══════════════════════════════════════════════════════════════════╝"

# Limpiar locks previos
rm -f /tmp/.X1-lock /tmp/.X11-unix/X1

# Generar password VNC usando Python (portable, no depende de vncpasswd)
mkdir -p /home/hunter/.vnc
python3 -c "
pw = b'hunter20'
key = (pw + b'\x00' * 8)[:8]
out = bytes([int('{:08b}'.format(b)[::-1], 2) for b in key])
with open('/home/hunter/.vnc/passwd', 'wb') as f:
    f.write(out)
"
chmod 600 /home/hunter/.vnc/passwd

# Iniciar VNC Server (TigerVNC)
vncserver :1 \
    -geometry ${VNC_RESOLUTION:-1920x1080} \
    -depth 24 \
    -SecurityTypes VncAuth \
    -PasswordFile /home/hunter/.vnc/passwd \
    -xstartup /home/hunter/.vnc/xstartup &

sleep 3

# Iniciar noVNC (websockify proxy)
websockify --web=/usr/share/novnc/ ${NOVNC_PORT:-6080} localhost:${VNC_PORT:-5900} &

echo ""
echo "═══════════════════════════════════════════════════════════════════"
echo "  ✓ Entorno listo. Accede via navegador:"
echo "    → http://localhost:6080/vnc.html"
echo "    → Password VNC: hunter20"
echo "═══════════════════════════════════════════════════════════════════"
echo ""
echo "  Laboratorios disponibles en: /home/hunter/labs/"
echo "  Documentación en: /home/hunter/docs/"
echo "  Menú interactivo: ./scripts/run_all_labs.sh"
echo ""

# Mantener contenedor vivo
tail -f /dev/null
