###############################################################################
# LAB 13 — DLL Injection & Trojan Analysis Lab
# Ubuntu 22.04 + XFCE + noVNC + Herramientas de Análisis
# Curso: MAR404 — Cacería de Amenazas (Threat Hunter)
# Universidad Mayor — Clase 07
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
    # Escritorio XFCE
    xfce4 \
    xfce4-terminal \
    xfce4-goodies \
    dbus-x11 \
    # VNC + noVNC
    tigervnc-standalone-server \
    tigervnc-common \
    novnc \
    websockify \
    # Herramientas de desarrollo C/C++
    build-essential \
    gcc \
    g++ \
    nasm \
    make \
    cmake \
    gdb \
    ltrace \
    strace \
    # Python + herramientas de análisis
    python3 \
    python3-pip \
    python3-dev \
    python3-venv \
    # Herramientas de red y forense
    net-tools \
    iproute2 \
    tcpdump \
    hexdump \
    xxd \
    binutils \
    file \
    # Herramientas de análisis de binarios
    radare2 \
    # Utilidades
    tmux \
    htop \
    tree \
    vim \
    nano \
    less \
    jq \
    bat \
    # Librerías necesarias
    libssl-dev \
    libcapstone-dev \
    libelf-dev \
    # Tema y fuentes
    fonts-dejavu-core \
    fonts-liberation \
    adwaita-icon-theme \
    && locale-gen en_US.UTF-8 \
    && apt-get clean \
    && rm -rf /var/lib/apt/lists/*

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
    psutil \
    hexdump

# ─── Usuario del laboratorio ─────────────────────────────────────────────────
RUN useradd -m -s /bin/bash -G sudo hunter && \
    echo "hunter:hunter2025" | chpasswd && \
    echo "hunter ALL=(ALL) NOPASSWD:ALL" >> /etc/sudoers

# ─── Configuración VNC ────────────────────────────────────────────────────────
RUN mkdir -p /home/hunter/.vnc && \
    echo "$VNC_PASSWORD" | vncpasswd -f > /home/hunter/.vnc/passwd && \
    chmod 600 /home/hunter/.vnc/passwd && \
    chown -R hunter:hunter /home/hunter/.vnc

# ─── Configuración XFCE para VNC ─────────────────────────────────────────────
RUN mkdir -p /home/hunter/.config/xfce4 && \
    echo '#!/bin/bash\nstartxfce4 &' > /home/hunter/.vnc/xstartup && \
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
    echo '[Desktop Entry]\nVersion=1.0\nType=Application\nName=Lab Terminal\nExec=xfce4-terminal --working-directory=/home/hunter/labs\nIcon=utilities-terminal\nTerminal=false' > /home/hunter/Desktop/terminal.desktop && \
    echo '[Desktop Entry]\nVersion=1.0\nType=Application\nName=Guia del Lab\nExec=xdg-open /home/hunter/docs/GUIA_LABORATORIO.md\nIcon=text-x-generic\nTerminal=false' > /home/hunter/Desktop/guia.desktop && \
    chmod +x /home/hunter/Desktop/*.desktop && \
    chown -R hunter:hunter /home/hunter/Desktop

EXPOSE 6080 5900

WORKDIR /home/hunter
USER hunter

ENTRYPOINT ["/entrypoint.sh"]
