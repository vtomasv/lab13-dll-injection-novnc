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
rm -f /tmp/.X1-lock /tmp/.X11-unix/X1 2>/dev/null
mkdir -p /tmp/.X11-unix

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

# Iniciar Xvnc directamente (más confiable que el wrapper vncserver)
Xvnc :1 \
    -geometry ${VNC_RESOLUTION:-1920x1080} \
    -depth 24 \
    -rfbport 5900 \
    -SecurityTypes VncAuth \
    -PasswordFile /home/hunter/.vnc/passwd \
    -AlwaysShared \
    -AcceptKeyEvents \
    -AcceptPointerEvents \
    -AcceptSetDesktopSize \
    -SendCutText \
    -AcceptCutText &

XVNC_PID=$!
echo "[INFO] Xvnc iniciado con PID: $XVNC_PID"

# Esperar a que X11 esté listo
sleep 2
for i in $(seq 1 10); do
    if [ -e /tmp/.X11-unix/X1 ]; then
        echo "[INFO] X11 display :1 está listo"
        break
    fi
    echo "[INFO] Esperando X11 display :1... (intento $i)"
    sleep 1
done

# Verificar que Xvnc sigue corriendo
if ! kill -0 $XVNC_PID 2>/dev/null; then
    echo "[ERROR] Xvnc no pudo iniciar. Intentando sin autenticación..."
    Xvnc :1 \
        -geometry ${VNC_RESOLUTION:-1920x1080} \
        -depth 24 \
        -rfbport 5900 \
        -SecurityTypes None \
        -AlwaysShared &
    XVNC_PID=$!
    sleep 2
fi

export DISPLAY=:1

# Iniciar XFCE desktop
startxfce4 &
XFCE_PID=$!
echo "[INFO] XFCE iniciado con PID: $XFCE_PID"

sleep 2

# Iniciar noVNC (websockify proxy)
websockify --web=/usr/share/novnc/ ${NOVNC_PORT:-6080} localhost:5900 &
NOVNC_PID=$!
echo "[INFO] noVNC/websockify iniciado con PID: $NOVNC_PID"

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
