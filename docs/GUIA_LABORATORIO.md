# LAB 13 — DLL Injection & Trojan Analysis

## Guía Completa del Laboratorio

**Curso:** MAR404 — Cacería de Amenazas (Threat Hunter)  
**Clase:** 07 — Análisis Forense de Memoria (Avanzado)  
**Universidad Mayor — Formación Avanzada en Ciberdefensa**

---

## Tabla de Contenidos

1. [Introducción](#introducción)
2. [Arquitectura del Laboratorio](#arquitectura)
3. [Lab 01: Reflective DLL Injection](#lab-01)
4. [Lab 02: DLL Side-Loading (T1574.002)](#lab-02)
5. [Lab 03: Module Stomping](#lab-03)
6. [Lab 04: Troyanos Modernos en Memoria](#lab-04)
7. [Lab 05: Evasión EDR — Direct Syscalls](#lab-05)
8. [Lab 06: Evasión EDR — Unhooking + Sleep Obfuscation](#lab-06)
9. [Ejercicios de Caza](#ejercicios)
10. [Referencias](#referencias)

---

## Introducción

Este laboratorio proporciona un entorno seguro y controlado para estudiar las técnicas más avanzadas de inyección en memoria y evasión de EDR utilizadas por actores de amenazas en 2024-2025. Cada módulo incluye:

- **Explicación teórica** del concepto y su relevancia
- **Código fuente comentado** que implementa la técnica
- **Demostración visual** del impacto
- **Herramientas de detección** para practicar la caza
- **Reglas de detección** (YARA, Sigma, KQL)

### Prerrequisitos

- Conocimientos de C/C++ y ensamblador x86-64
- Familiaridad con Linux internals (/proc filesystem)
- Conceptos básicos de análisis de malware
- Experiencia con Volatility 3 (Clase 05-06)

---

## Arquitectura del Laboratorio {#arquitectura}

```
┌─────────────────────────────────────────────────────────────┐
│                    DOCKER CONTAINER                           │
│  ┌─────────────────────────────────────────────────────────┐│
│  │              XFCE Desktop (noVNC)                        ││
│  │  ┌──────────┐  ┌──────────┐  ┌──────────┐             ││
│  │  │ Terminal │  │   GDB    │  │  Radare2 │             ││
│  │  └──────────┘  └──────────┘  └──────────┘             ││
│  │                                                         ││
│  │  /home/hunter/labs/                                     ││
│  │  ├── 01-reflective-dll/                                 ││
│  │  ├── 02-dll-sideloading/                                ││
│  │  ├── 03-module-stomping/                                ││
│  │  ├── 04-trojans-memory/                                 ││
│  │  ├── 05-edr-direct-syscalls/                            ││
│  │  └── 06-edr-unhooking-sleep/                            ││
│  └─────────────────────────────────────────────────────────┘│
│                                                              │
│  Herramientas: gcc, gdb, nasm, strace, ltrace, radare2,    │
│  python3, yara, volatility3, pefile                          │
└─────────────────────────────────────────────────────────────┘
     │
     ├── Puerto 6080: noVNC (acceso web)
     └── Puerto 5900: VNC directo
```

---

## Lab 01: Reflective DLL Injection {#lab-01}

### MITRE ATT&CK: T1055.001

### Concepto

Una DLL reflectiva se carga a sí misma en memoria sin usar `LoadLibrary()`. No aparece en la lista de módulos cargados del proceso (PEB LDR en Windows, link_map en Linux). Es completamente residente en memoria.

### Flujo Técnico

```
1. Shellcode inyectado en proceso target (VirtualAllocEx / mmap)
2. Shellcode contiene un loader personalizado
3. Loader parsea PE/ELF headers de la DLL en memoria
4. Resuelve imports manualmente (GetProcAddress)
5. Ejecuta DllMain/constructor sin registro en PEB/link_map
```

### Ejecución Paso a Paso

```bash
cd /home/hunter/labs/01-reflective-dll

# Paso 1: Compilar
make

# Paso 2: Ejecutar la demostración
make demo

# Paso 3: En otra terminal, ejecutar el detector
./detector $(pidof reflective_loader)

# Paso 4: Escanear todos los procesos
sudo ./detector --scan-all
```

### Qué Observar

1. **Región RWX anónima** en `/proc/pid/maps`
2. **ELF header** dentro de la región anónima
3. **Ausencia** de la librería en `ldd` o `/proc/pid/maps` como file-backed

### Detección con Volatility

```bash
vol -f memory.dmp linux.malfind
# Busca: regiones Private + RWX + headers ejecutables
```

---

## Lab 02: DLL Side-Loading (T1574.002) {#lab-02}

### MITRE ATT&CK: T1574.002

### Escenario

Un atacante coloca una `version.dll` maliciosa junto a `OneDriveUpdater.exe` (firmado por Microsoft). Cuando el ejecutable legítimo inicia, carga la DLL maliciosa en lugar de la legítima de System32.

### Ejecución Paso a Paso

```bash
cd /home/hunter/labs/02-dll-sideloading

# Paso 1: Compilar
make

# Paso 2: Ejecutar la demostración completa
make demo

# Paso 3: Ejecutar el detector de side-loading
make detect
# o directamente:
bash sideload_detector.sh

# Paso 4: Demostrar LD_PRELOAD (equivalente Linux)
LD_PRELOAD=./libversion_malicious.so /bin/ls
```

### Qué Observar

1. El proceso legítimo carga la DLL maliciosa
2. La DLL proxea funciones reales (la app funciona normal)
3. El payload se ejecuta en contexto del proceso legítimo
4. El detector encuentra la librería en path inusual

### Indicadores de Compromiso

| IOC | Descripción |
|-----|-------------|
| DLL sin firma en directorio de app firmada | Alta confianza |
| Tamaño de DLL diferente al esperado | Media confianza |
| Exports adicionales no estándar | Alta confianza |
| Timestamp de compilación reciente | Baja confianza |

---

## Lab 03: Module Stomping {#lab-03}

### Concepto

Sobreescribe el contenido (.text section) de una DLL legítima ya cargada en memoria. La DLL mantiene su entrada en PEB LDR — parece legítima pero ejecuta código malicioso.

### ¿Por qué evade malfind?

| Propiedad | Reflective | Module Stomping |
|-----------|-----------|-----------------|
| Tipo de región | Private (anónima) | Mapped (file-backed) |
| Backing file | NO | SÍ (DLL original) |
| En PEB/link_map | NO | SÍ |
| Permisos | RWX | R-X (restaurado) |
| malfind detecta | SÍ | NO |

### Ejecución Paso a Paso

```bash
cd /home/hunter/labs/03-module-stomping

# Paso 1: Compilar
make

# Paso 2: Ejecutar demostración
make demo

# Paso 3: Ejecutar detector de stomping
make detect
# o:
python3 stomping_detector.py --demo

# Paso 4: Escanear un proceso real
sudo python3 stomping_detector.py $(pidof firefox)
```

### Detección

La ÚNICA forma de detectar Module Stomping es comparar el contenido de la DLL en memoria con su versión en disco. Si los hashes difieren → stomping confirmado.

---

## Lab 04: Troyanos Modernos en Memoria {#lab-04}

### Familias Analizadas

1. **Emotet** — Loader → Ransomware delivery
2. **Qakbot/QBot** — Banking trojan → Universal loader
3. **Raspberry Robin** — USB worm → Loader

### Ejecución

```bash
cd /home/hunter/labs/04-trojans-memory

# Perfilar todos los troyanos
python3 trojan_profiler.py all

# Perfilar uno específico
python3 trojan_profiler.py emotet
python3 trojan_profiler.py qakbot
python3 trojan_profiler.py raspberry
```

### Puntos Clave de Aprendizaje

- Cadenas de infección multi-etapa
- Técnicas de inyección específicas de cada familia
- IOCs de red y host
- Reglas de detección (Sigma, KQL)

---

## Lab 05: Evasión EDR — Direct Syscalls {#lab-05}

### Concepto

Los EDR hookean `ntdll.dll` para interceptar llamadas al kernel. Direct Syscalls ejecutan la instrucción `SYSCALL` directamente, sin pasar por ntdll.

### Ejecución Paso a Paso

```bash
cd /home/hunter/labs/05-edr-direct-syscalls

# Paso 1: Compilar
make

# Paso 2: Ejecutar demostración
make demo

# Paso 3: Comparar con strace
strace -e trace=mmap ./direct_syscalls 2>&1 | grep mmap

# Paso 4: Comparar con ltrace
ltrace ./direct_syscalls 2>&1 | grep mmap
# Si mmap NO aparece en ltrace pero SÍ en strace → Direct Syscall
```

### Assembly de un Direct Syscall (Windows x64)

```nasm
; NtAllocateVirtualMemory via Direct Syscall
mov r10, rcx          ; primer argumento
mov eax, 0x18         ; SSN (System Service Number)
syscall               ; llamada directa al kernel
ret
```

### Herramientas del Atacante

| Herramienta | Tipo | Descripción |
|-------------|------|-------------|
| SysWhispers3 | Compile-time | Genera stubs estáticos |
| HellsGate | Runtime | Resuelve SSN dinámicamente |
| RecycledGate | Indirect | Usa syscall de otra función |

---

## Lab 06: Evasión EDR — Unhooking + Sleep Obfuscation {#lab-06}

### Parte 1: Unhooking

Restaurar `ntdll.dll` original eliminando hooks del EDR.

**Métodos:**
1. Fresh copy from disk (leer de System32)
2. From KnownDlls (sección del kernel)
3. From suspended process (crear proceso, copiar ntdll limpia)

### Parte 2: Sleep Obfuscation

Cifrar el beacon durante el sleep para evitar escaneos de memoria.

**Técnicas:**
- **Ekko**: Timers cifran/descifran automáticamente
- **Foliage**: Cambio de permisos + cifrado
- **Stack Spoofing**: Falsificar call stack durante sleep

### Ejecución

```bash
cd /home/hunter/labs/06-edr-unhooking-sleep

# Paso 1: Compilar
make

# Paso 2: Ejecutar demostración completa
make demo

# Paso 3: Ejecutar monitor de sleep obfuscation
sudo make monitor
```

---

## Ejercicios de Caza {#ejercicios}

### Ejercicio 1: Detectar Inyección Reflectiva

1. Ejecutar `reflective_loader` en background
2. Usar `detector --scan-all` para encontrarlo
3. Verificar con `/proc/pid/maps`
4. Escribir regla YARA que lo detecte

### Ejercicio 2: Hunting de Side-Loading

1. Ejecutar `sideload_detector.sh`
2. Identificar todas las librerías en paths inusuales
3. Verificar firmas digitales
4. Crear query de Osquery equivalente

### Ejercicio 3: Detectar Module Stomping

1. Ejecutar `stomping_detector.py` contra procesos del sistema
2. Identificar discrepancias memoria vs disco
3. Determinar si son falsos positivos o compromisos reales

### Ejercicio 4: Análisis de Troyano

1. Elegir una familia (Emotet/Qakbot/Raspberry Robin)
2. Documentar la cadena de infección completa
3. Crear reglas Sigma para cada etapa
4. Mapear a MITRE ATT&CK Navigator

### Ejercicio 5: Detección de Direct Syscalls

1. Ejecutar `direct_syscalls` con strace y ltrace
2. Identificar la diferencia en output
3. Explicar por qué ltrace no ve la syscall directa
4. Proponer método de detección a nivel kernel

---

## Referencias {#referencias}

### Papers y Artículos

- [Reflective DLL Injection (Stephen Fewer, 2008)](https://github.com/stephenfewer/ReflectiveDLLInjection)
- [Module Stomping (Forrest Orr, 2019)](https://www.forrest-orr.net/post/malicious-memory-artifacts-part-i)
- [SysWhispers3 (klezVirus)](https://github.com/klezVirus/SysWhispers3)
- [Ekko Sleep Obfuscation (C5pider)](https://github.com/Cracked5pider/Ekko)

### MITRE ATT&CK

- [T1055.001 — Process Injection: DLL Injection](https://attack.mitre.org/techniques/T1055/001/)
- [T1574.002 — Hijack Execution Flow: DLL Side-Loading](https://attack.mitre.org/techniques/T1574/002/)
- [T1106 — Native API](https://attack.mitre.org/techniques/T1106/)

### Herramientas de Detección

- [pe-sieve (hasherezade)](https://github.com/hasherezade/pe-sieve)
- [Moneta (forrest-orr)](https://github.com/forrest-orr/moneta)
- [Volatility 3](https://github.com/volatilityfoundation/volatility3)
- [YARA](https://github.com/VirusTotal/yara)

---

*Documento generado para MAR404 — Universidad Mayor*  
*Última actualización: 2025*
