###############################################################################
# LAB 13 — DLL Injection & Trojan Analysis Lab
# Ubuntu 22.04 + XFCE + noVNC + Herramientas de Análisis
# Curso: MAR404 — Cacería de Amenazas (Threat Hunter)
# Universidad Mayor — Clase 07
#
# Compatible con: amd64 y arm64 (Apple Silicon)
###############################################################################
FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive \
    LANG=en_US.UTF-8 \
    LANGUAGE=en_US:en \
    LC_ALL=en_US.UTF-8 \
    TZ=America/Santiago \
    VNC_PORT=5900 \
    NOVNC_PORT=6080 \
    DISPLAY=:1 \
    VNC_RESOLUTION=1920x1080 \
    VNC_PASSWORD=hunter2025

# ─── Paquetes base + escritorio XFCE ─────────────────────────────────────────
RUN apt-get update && apt-get install -y --no-install-recommends \
    locales \
    sudo \
    wget \
    curl \
    git \
    ca-certificates \
    gnupg \
    software-properties-common \
    xfce4 \
    xfce4-terminal \
    xfce4-goodies \
    dbus-x11 \
    tigervnc-standalone-server \
    tigervnc-common \
    novnc \
    websockify \
    build-essential \
    gcc \
    g++ \
    nasm \
    make \
    cmake \
    gdb \
    ltrace \
    strace \
    python3 \
    python3-pip \
    python3-dev \
    python3-venv \
    net-tools \
    iproute2 \
    tcpdump \
    bsdmainutils \
    xxd \
    binutils \
    file \
    tmux \
    htop \
    tree \
    vim \
    nano \
    less \
    jq \
    libssl-dev \
    libcapstone-dev \
    libelf-dev \
    fonts-dejavu-core \
    fonts-liberation \
    adwaita-icon-theme \
    && locale-gen en_US.UTF-8 \
    && apt-get clean \
    && rm -rf /var/lib/apt/lists/*

# ─── Instalar radare2 desde GitHub (compatible arm64/amd64) ──────────────────
RUN git clone --depth=1 https://github.com/radareorg/radare2.git /tmp/radare2 && \
    cd /tmp/radare2 && \
    sys/install.sh && \
    rm -rf /tmp/radare2

# ─── Python packages para análisis ───────────────────────────────────────────
RUN pip3 install --no-cache-dir \
    yara-python \
    volatility3 \
    pefile \
    capstone \
    keystone-engine \
    unicorn \
    rich \
    colorama \
    tabulate \
    psutil

# ─── Usuario del laboratorio ─────────────────────────────────────────────────
RUN useradd -m -s /bin/bash -G sudo hunter && \
    echo "hunter:hunter2025" | chpasswd && \
    echo "hunter ALL=(ALL) NOPASSWD:ALL" >> /etc/sudoers

# ─── Configuración VNC ────────────────────────────────────────────────────────
# Generar password file usando Python (portable, no depende de vncpasswd en PATH)
RUN mkdir -p /home/hunter/.vnc && \
    python3 -c "
import struct, hashlib
# VNC password: DES-encrypt a fixed challenge with the password as key
# For TigerVNC, the passwd file is simply the DES-obfuscated 8-byte key
password = b'hunter20'  # VNC truncates to 8 chars
# VNC reverses bits in each byte of the key
def vnc_des_key(pw):
    key = (pw + b'\x00' * 8)[:8]
    return bytes([int('{:08b}'.format(b)[::-1], 2) for b in key])
with open('/home/hunter/.vnc/passwd', 'wb') as f:
    f.write(vnc_des_key(password))
" && \
    chmod 600 /home/hunter/.vnc/passwd && \
    chown -R hunter:hunter /home/hunter/.vnc

# ─── Configuración XFCE para VNC ─────────────────────────────────────────────
RUN mkdir -p /home/hunter/.config/xfce4 && \
    printf '#!/bin/bash\nstartxfce4 &\n' > /home/hunter/.vnc/xstartup && \
    chmod +x /home/hunter/.vnc/xstartup && \
    chown -R hunter:hunter /home/hunter/.config

# ─── Copiar laboratorios y herramientas ───────────────────────────────────────
COPY --chown=hunter:hunter labs/ /home/hunter/labs/
COPY --chown=hunter:hunter tools/ /home/hunter/tools/
COPY --chown=hunter:hunter scripts/ /home/hunter/scripts/
COPY --chown=hunter:hunter docs/ /home/hunter/docs/
COPY --chown=hunter:hunter assets/ /home/hunter/assets/
COPY --chown=hunter:hunter assets/.bashrc /home/hunter/.bashrc

# ─── Script de inicio ─────────────────────────────────────────────────────────
COPY docker/entrypoint.sh /entrypoint.sh
RUN chmod +x /entrypoint.sh

# ─── Compilar los laboratorios ────────────────────────────────────────────────
RUN cd /home/hunter/labs && \
    for dir in */; do \
        if [ -f "$dir/Makefile" ]; then \
            make -C "$dir" 2>/dev/null || true; \
        fi; \
    done && \
    chown -R hunter:hunter /home/hunter/labs

# ─── Desktop shortcuts ───────────────────────────────────────────────────────
RUN mkdir -p /home/hunter/Desktop && \
    printf '[Desktop Entry]\nVersion=1.0\nType=Application\nName=Lab Terminal\nExec=xfce4-terminal --working-directory=/home/hunter/labs\nIcon=utilities-terminal\nTerminal=false\n' > /home/hunter/Desktop/terminal.desktop && \
    printf '[Desktop Entry]\nVersion=1.0\nType=Application\nName=Guia del Lab\nExec=xdg-open /home/hunter/docs/GUIA_LABORATORIO.md\nIcon=text-x-generic\nTerminal=false\n' > /home/hunter/Desktop/guia.desktop && \
    chmod +x /home/hunter/Desktop/*.desktop && \
    chown -R hunter:hunter /home/hunter/Desktop

EXPOSE 6080 5900

WORKDIR /home/hunter
USER hunter

ENTRYPOINT ["/entrypoint.sh"]
