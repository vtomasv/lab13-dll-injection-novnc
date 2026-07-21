# 🔬 LAB 13 — DLL Injection & Trojan Analysis (noVNC)

**MAR404 — Cacería de Amenazas (Threat Hunter)**  
**Universidad Mayor — Formación Avanzada en Ciberdefensa**  
**Clase 07 — Análisis Forense de Memoria (Avanzado)**

---

## Descripción

Entorno de laboratorio completo basado en Docker con escritorio gráfico XFCE accesible vía **noVNC** (navegador web). Diseñado para estudiar y practicar las técnicas más avanzadas de inyección en memoria y evasión de EDR utilizadas por actores de amenazas en 2024-2025.

### Técnicas Cubiertas

| # | Técnica | MITRE ATT&CK | Descripción |
|---|---------|--------------|-------------|
| 1 | Reflective DLL Injection | T1055.001 | Carga de librería sin LoadLibrary/dlopen |
| 2 | DLL Side-Loading | T1574.002 | OneDriveUpdater.exe + version.dll maliciosa |
| 3 | Module Stomping | T1055 | Sobreescritura de módulo legítimo en memoria |
| 4 | Troyanos Modernos | T1055.012 | Emotet, Qakbot, Raspberry Robin |
| 5 | Direct Syscalls | T1106 | Bypass de hooks EDR via syscalls directas |
| 6 | Unhooking + Sleep Obfuscation | T1027 | Restaurar ntdll + cifrar beacon en sleep |

---

## Requisitos

- **Docker** >= 20.10
- **Docker Compose** >= 2.0
- **4 GB RAM** mínimo disponible
- **Puerto 6080** libre (noVNC)
- Navegador web moderno (Chrome, Firefox, Edge)

---

## Inicio Rápido

```bash
# 1. Clonar el repositorio
git clone https://github.com/YOUR_USER/lab13-dll-injection-novnc.git
cd lab13-dll-injection-novnc

# 2. Construir y levantar el contenedor
docker-compose up -d --build

# 3. Acceder al escritorio vía navegador
# Abrir: http://localhost:6080

# 4. Contraseña VNC: hunter2025
```

### Acceso Alternativo (VNC directo)

```bash
# Si prefieres un cliente VNC nativo:
vncviewer localhost:5900
# Password: hunter2025
```

---

## Estructura del Repositorio

```
lab13-dll-injection-novnc/
├── README.md                          # Este archivo
├── docker-compose.yml                 # Orquestación del contenedor
├── docker/
│   ├── Dockerfile                     # Imagen base (Ubuntu + XFCE + noVNC)
│   └── entrypoint.sh                  # Script de inicio (VNC + noVNC)
├── labs/
│   ├── 01-reflective-dll/             # Lab 1: Reflective DLL Injection
│   │   ├── reflective_loader.c        # Loader que inyecta SO reflectivamente
│   │   ├── payload.c                  # Payload (shared object malicioso)
│   │   ├── detector.c                 # Herramienta de detección
│   │   └── Makefile
│   ├── 02-dll-sideloading/            # Lab 2: DLL Side-Loading
│   │   ├── sideload_demo.c            # Simulación de OneDriveUpdater.exe
│   │   ├── libversion_malicious.c     # version.dll maliciosa (proxy DLL)
│   │   ├── sideload_detector.sh       # Script de detección
│   │   └── Makefile
│   ├── 03-module-stomping/            # Lab 3: Module Stomping
│   │   ├── module_stomping.c          # Demostración de stomping
│   │   ├── stomping_detector.py       # Detector (compara mem vs disco)
│   │   └── Makefile
│   ├── 04-trojans-memory/             # Lab 4: Troyanos Modernos
│   │   └── trojan_profiler.py         # Perfilador interactivo
│   ├── 05-edr-direct-syscalls/        # Lab 5: Direct Syscalls
│   │   ├── direct_syscalls.c          # Demo de syscalls directas vs glibc
│   │   ├── syscall_stub.asm           # Stub en NASM (x86-64)
│   │   └── Makefile
│   └── 06-edr-unhooking-sleep/        # Lab 6: Unhooking + Sleep Obfuscation
│       ├── unhooking_demo.c           # Demo completa
│       ├── sleep_monitor.c            # Monitor de sleep obfuscation
│       └── Makefile
├── scripts/
│   └── run_all_labs.sh                # Menú interactivo para ejecutar labs
├── tools/
│   └── yara_rules/
│       └── dll_injection.yar          # Reglas YARA de detección
└── docs/
    └── GUIA_LABORATORIO.md            # Guía didáctica completa
```

---

## Uso del Laboratorio

### Opción 1: Menú Interactivo

Una vez dentro del contenedor (vía noVNC o terminal):

```bash
cd /home/hunter
./scripts/run_all_labs.sh
```

Esto abre un menú interactivo donde puedes seleccionar cada laboratorio individualmente.

### Opción 2: Ejecución Manual

```bash
# Entrar al contenedor
docker exec -it dll-analyst bash

# Navegar al laboratorio deseado
cd /home/hunter/labs/01-reflective-dll

# Compilar
make

# Ejecutar demostración
make demo
```

### Opción 3: Compilar Todo

```bash
docker exec -it dll-analyst bash -c "cd /home/hunter/labs && for d in */; do make -C \$d all 2>/dev/null; done"
```

---

## Laboratorios en Detalle

### Lab 01: Reflective DLL Injection (T1055.001)

**Objetivo:** Comprender cómo una DLL se carga a sí misma en memoria sin usar las APIs estándar del sistema operativo.

```bash
cd /home/hunter/labs/01-reflective-dll
make demo

# Verificar con el detector:
./detector $(pidof reflective_loader)

# Verificar manualmente:
cat /proc/$(pidof reflective_loader)/maps | grep rwx
```

**Qué observar:**
- Región de memoria RWX anónima (sin backing file)
- ELF header dentro de la región
- La librería NO aparece en `ldd` ni en `/proc/pid/maps` como archivo

---

### Lab 02: DLL Side-Loading (T1574.002)

**Objetivo:** Simular el escenario real de OneDriveUpdater.exe cargando una version.dll maliciosa.

```bash
cd /home/hunter/labs/02-dll-sideloading
make demo

# Ejecutar detector:
make detect

# Demostrar LD_PRELOAD (equivalente Linux):
LD_PRELOAD=./libversion_malicious.so /bin/ls
```

**Qué observar:**
- El ejecutable legítimo carga la DLL del directorio local
- La DLL proxea funciones reales (la app funciona normalmente)
- El payload se ejecuta en contexto del proceso legítimo

---

### Lab 03: Module Stomping

**Objetivo:** Demostrar cómo sobreescribir el código de un módulo legítimo en memoria.

```bash
cd /home/hunter/labs/03-module-stomping
make demo

# Ejecutar detector:
python3 stomping_detector.py --demo
```

**Qué observar:**
- La librería mantiene su entrada en la lista de módulos
- El contenido en memoria difiere del archivo en disco
- `malfind` de Volatility NO lo detecta (es file-backed)

---

### Lab 04: Troyanos Modernos en Memoria (2024-2025)

**Objetivo:** Estudiar las cadenas de infección completas de las familias de malware más activas.

```bash
cd /home/hunter/labs/04-trojans-memory

# Todos los troyanos:
python3 trojan_profiler.py all

# Individual:
python3 trojan_profiler.py emotet
python3 trojan_profiler.py qakbot
python3 trojan_profiler.py raspberry
```

**Qué observar:**
- Cadenas de infección multi-etapa
- Técnicas de inyección específicas de cada familia
- IOCs de red y host
- Reglas de detección (Sigma, KQL)

---

### Lab 05: Evasión EDR — Direct Syscalls

**Objetivo:** Entender cómo los atacantes bypasean hooks de EDR ejecutando syscalls directamente.

```bash
cd /home/hunter/labs/05-edr-direct-syscalls
make demo

# Comparar strace vs ltrace:
strace -e trace=mmap ./direct_syscalls 2>&1 | grep -c mmap
ltrace ./direct_syscalls 2>&1 | grep -c mmap
# Si ltrace muestra MENOS → hay direct syscalls
```

**Qué observar:**
- La diferencia entre llamada normal (via glibc) y directa
- El assembly de un syscall stub
- Cómo strace detecta TODAS las syscalls (kernel-level)

---

### Lab 06: Evasión EDR — Unhooking + Sleep Obfuscation

**Objetivo:** Estudiar las técnicas más avanzadas de evasión de EDR en 2024-2025.

```bash
cd /home/hunter/labs/06-edr-unhooking-sleep
make demo

# Monitor de sleep obfuscation:
sudo ./sleep_monitor --demo
```

**Qué observar:**
- Cómo se restaura ntdll.dll eliminando hooks
- El beacon cifrado durante sleep (solo bytes aleatorios)
- El ciclo: cifrar → dormir → descifrar → ejecutar → repetir

---

## Herramientas de Detección Incluidas

| Herramienta | Ubicación | Propósito |
|-------------|-----------|-----------|
| `detector` | labs/01-reflective-dll/ | Detecta inyección reflectiva |
| `sideload_detector.sh` | labs/02-dll-sideloading/ | Detecta side-loading |
| `stomping_detector.py` | labs/03-module-stomping/ | Detecta module stomping |
| `trojan_profiler.py` | labs/04-trojans-memory/ | Perfila troyanos modernos |
| `sleep_monitor` | labs/06-edr-unhooking-sleep/ | Detecta sleep obfuscation |
| `dll_injection.yar` | tools/yara_rules/ | Reglas YARA completas |

---

## Reglas YARA

Escanear con las reglas incluidas:

```bash
# Escanear un binario específico
yara tools/yara_rules/dll_injection.yar /path/to/suspicious.bin

# Escanear un directorio completo
yara -r tools/yara_rules/dll_injection.yar /tmp/samples/

# Escanear memoria de un proceso
yara tools/yara_rules/dll_injection.yar /proc/PID/mem
```

---

## Detener el Laboratorio

```bash
# Detener contenedor
docker-compose down

# Detener y eliminar volúmenes
docker-compose down -v

# Eliminar imagen
docker rmi lab13-dll-injection
```

---

## Troubleshooting

| Problema | Solución |
|----------|----------|
| Puerto 6080 en uso | Cambiar en docker-compose.yml: `"6081:6080"` |
| noVNC no carga | Esperar 30s después de `docker-compose up` |
| Compilación falla | Ejecutar `apt update && apt install -y build-essential nasm` |
| Permisos denegados | Usar `sudo` o verificar que el usuario es `hunter` |

---

## Créditos y Licencia

- **Curso:** MAR404 — Cacería de Amenazas (Threat Hunter)
- **Institución:** Universidad Mayor
- **Propósito:** Exclusivamente educativo
- **Licencia:** MIT (código de demostración)

> **ADVERTENCIA:** Este laboratorio contiene código que simula técnicas de ataque reales. Su uso está restringido exclusivamente a fines educativos dentro del contexto del curso MAR404. El uso indebido de estas técnicas puede constituir un delito.

---

## Referencias

- MITRE ATT&CK: https://attack.mitre.org/
- Volatility 3: https://github.com/volatilityfoundation/volatility3
- YARA: https://github.com/VirusTotal/yara
- SysWhispers3: https://github.com/klezVirus/SysWhispers3
- pe-sieve: https://github.com/hasherezade/pe-sieve
