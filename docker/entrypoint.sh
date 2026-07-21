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
echo "║  VNC:   localhost:5900 (sin password)                            ║"
echo "╚══════════════════════════════════════════════════════════════════╝"

# Limpiar locks previos
rm -f /tmp/.X1-lock /tmp/.X11-unix/X1 2>/dev/null
mkdir -p /tmp/.X11-unix

# Iniciar Xvnc SIN autenticación (entorno de laboratorio local)
Xvnc :1 \
    -geometry ${VNC_RESOLUTION:-1920x1080} \
    -depth 24 \
    -rfbport 5900 \
    -SecurityTypes None \
    -AlwaysShared \
    -AcceptKeyEvents \
    -AcceptPointerEvents \
    -AcceptSetDesktopSize \
    -SendCutText \
    -AcceptCutText &

XVNC_PID=$!
echo "[INFO] Xvnc iniciado con PID: $XVNC_PID (sin autenticación)"

# Esperar a que X11 esté listo
for i in $(seq 1 15); do
    if [ -e /tmp/.X11-unix/X1 ]; then
        echo "[INFO] X11 display :1 está listo"
        break
    fi
    echo "[INFO] Esperando X11 display :1... (intento $i)"
    sleep 1
done

# Verificar que Xvnc sigue corriendo
if ! kill -0 $XVNC_PID 2>/dev/null; then
    echo "[ERROR] Xvnc falló. Revisando logs..."
    cat /home/hunter/.vnc/*.log 2>/dev/null
    echo "[ERROR] Intentando con parámetros mínimos..."
    Xvnc :1 -geometry 1920x1080 -depth 24 -rfbport 5900 -SecurityTypes None &
    sleep 3
fi

export DISPLAY=:1

# Iniciar dbus (necesario para XFCE)
if [ -z "$DBUS_SESSION_BUS_ADDRESS" ]; then
    eval $(dbus-launch --sh-syntax)
    echo "[INFO] D-Bus iniciado: $DBUS_SESSION_BUS_ADDRESS"
fi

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
echo "    → Sin contraseña (entorno de laboratorio local)"
echo "═══════════════════════════════════════════════════════════════════"
echo ""
echo "  Laboratorios disponibles en: /home/hunter/labs/"
echo "  Documentación en: /home/hunter/docs/"
echo "  Menú interactivo: ./scripts/run_all_labs.sh"
echo ""

# Mantener contenedor vivo
tail -f /dev/null
