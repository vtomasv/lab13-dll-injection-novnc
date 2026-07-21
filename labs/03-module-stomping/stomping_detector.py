#!/usr/bin/env python3
"""
═══════════════════════════════════════════════════════════════════════════════
MODULE STOMPING DETECTOR — Detecta sobreescritura de módulos en memoria
═══════════════════════════════════════════════════════════════════════════════

Compara el contenido de librerías cargadas en memoria con su versión en disco.
Si difieren → posible Module Stomping.

Equivalente educativo a: pe-sieve / Moneta (Windows)

Uso: python3 stomping_detector.py <PID>
     python3 stomping_detector.py --demo
═══════════════════════════════════════════════════════════════════════════════
"""

import sys
import os
import hashlib
import struct
from pathlib import Path

# Colores
RED = "\033[1;31m"
GREEN = "\033[1;32m"
YELLOW = "\033[1;33m"
BLUE = "\033[1;34m"
CYAN = "\033[1;36m"
MAGENTA = "\033[1;35m"
RESET = "\033[0m"
BOLD = "\033[1m"


def print_banner():
    print(f"{CYAN}")
    print("╔══════════════════════════════════════════════════════════════════╗")
    print("║  MODULE STOMPING DETECTOR                                       ║")
    print("║  Compara módulos en memoria vs disco                            ║")
    print("║  Equivalente a: pe-sieve / Moneta                               ║")
    print("╚══════════════════════════════════════════════════════════════════╝")
    print(f"{RESET}\n")


def get_process_maps(pid):
    """Lee /proc/<pid>/maps y retorna las regiones mapeadas a archivos."""
    maps = []
    maps_path = f"/proc/{pid}/maps"
    
    try:
        with open(maps_path, 'r') as f:
            for line in f:
                parts = line.strip().split()
                if len(parts) >= 6 and parts[5].startswith('/'):
                    addr_range = parts[0].split('-')
                    start = int(addr_range[0], 16)
                    end = int(addr_range[1], 16)
                    perms = parts[1]
                    filepath = parts[5]
                    
                    # Solo nos interesan regiones ejecutables con backing file
                    if 'x' in perms and '.so' in filepath:
                        maps.append({
                            'start': start,
                            'end': end,
                            'size': end - start,
                            'perms': perms,
                            'path': filepath
                        })
    except PermissionError:
        print(f"{RED}  [ERROR]{RESET} Sin permisos para leer /proc/{pid}/maps")
        print(f"  Ejecute con: sudo python3 {sys.argv[0]} {pid}")
        sys.exit(1)
    except FileNotFoundError:
        print(f"{RED}  [ERROR]{RESET} PID {pid} no encontrado")
        sys.exit(1)
    
    return maps


def read_memory_region(pid, start, size, max_read=4096):
    """Lee una región de memoria del proceso."""
    mem_path = f"/proc/{pid}/mem"
    read_size = min(size, max_read)
    
    try:
        with open(mem_path, 'rb') as f:
            f.seek(start)
            return f.read(read_size)
    except (PermissionError, OSError):
        return None


def read_file_region(filepath, offset, size, max_read=4096):
    """Lee una región del archivo en disco."""
    read_size = min(size, max_read)
    
    try:
        with open(filepath, 'rb') as f:
            f.seek(offset)
            return f.read(read_size)
    except (PermissionError, FileNotFoundError, OSError):
        return None


def compare_module(pid, mapping):
    """Compara un módulo en memoria con su versión en disco."""
    filepath = mapping['path']
    start = mapping['start']
    size = mapping['size']
    
    # Leer desde memoria
    mem_data = read_memory_region(pid, start, size)
    if mem_data is None:
        return None, "No se pudo leer memoria"
    
    # Leer desde disco (primeros bytes del archivo para comparar)
    disk_data = read_file_region(filepath, 0, len(mem_data))
    if disk_data is None:
        return None, "No se pudo leer archivo en disco"
    
    # Calcular hashes
    mem_hash = hashlib.sha256(mem_data).hexdigest()[:16]
    disk_hash = hashlib.sha256(disk_data).hexdigest()[:16]
    
    # Comparar
    if mem_hash != disk_hash:
        # Encontrar dónde difieren
        diff_offset = -1
        diff_count = 0
        for i in range(min(len(mem_data), len(disk_data))):
            if mem_data[i] != disk_data[i]:
                if diff_offset == -1:
                    diff_offset = i
                diff_count += 1
        
        return {
            'stomped': True,
            'mem_hash': mem_hash,
            'disk_hash': disk_hash,
            'diff_offset': diff_offset,
            'diff_bytes': diff_count,
            'total_bytes': len(mem_data),
            'mem_sample': mem_data[diff_offset:diff_offset+16] if diff_offset >= 0 else b'',
            'disk_sample': disk_data[diff_offset:diff_offset+16] if diff_offset >= 0 else b''
        }, None
    
    return {
        'stomped': False,
        'mem_hash': mem_hash,
        'disk_hash': disk_hash
    }, None


def scan_process(pid):
    """Escanea un proceso buscando module stomping."""
    print(f"{BOLD}  Escaneando PID {pid}...{RESET}\n")
    
    # Obtener nombre del proceso
    try:
        with open(f"/proc/{pid}/comm", 'r') as f:
            proc_name = f.read().strip()
    except:
        proc_name = "unknown"
    
    print(f"  Proceso: {MAGENTA}{proc_name}{RESET} (PID: {pid})\n")
    
    maps = get_process_maps(pid)
    
    if not maps:
        print(f"  {YELLOW}No se encontraron módulos ejecutables mapeados{RESET}")
        return
    
    print(f"  Módulos ejecutables encontrados: {len(maps)}\n")
    print(f"{BOLD}{'─' * 70}{RESET}")
    
    findings = 0
    checked = 0
    
    # Agrupar por archivo (evitar duplicados)
    seen_files = set()
    
    for mapping in maps:
        filepath = mapping['path']
        if filepath in seen_files:
            continue
        seen_files.add(filepath)
        
        basename = os.path.basename(filepath)
        checked += 1
        
        result, error = compare_module(pid, mapping)
        
        if error:
            print(f"  {YELLOW}[?]{RESET} {basename}: {error}")
            continue
        
        if result['stomped']:
            findings += 1
            print(f"\n  {RED}[⚠ STOMPING DETECTADO]{RESET} {basename}")
            print(f"    ├── Path: {filepath}")
            print(f"    ├── Dirección: {MAGENTA}0x{mapping['start']:x}{RESET}")
            print(f"    ├── Hash memoria: {RED}{result['mem_hash']}{RESET}")
            print(f"    ├── Hash disco:   {GREEN}{result['disk_hash']}{RESET}")
            print(f"    ├── Diferencias: {result['diff_bytes']} bytes ({result['diff_bytes']*100//result['total_bytes']}%)")
            print(f"    ├── Offset inicio: 0x{result['diff_offset']:x}")
            
            if result['mem_sample']:
                mem_hex = ' '.join(f'{b:02x}' for b in result['mem_sample'])
                disk_hex = ' '.join(f'{b:02x}' for b in result['disk_sample'])
                print(f"    ├── Memoria: {RED}{mem_hex}{RESET}")
                print(f"    ├── Disco:   {GREEN}{disk_hex}{RESET}")
            
            print(f"    └── Veredicto: {RED}{BOLD}MODULE STOMPING CONFIRMADO{RESET}")
            print()
        else:
            print(f"  {GREEN}[✓]{RESET} {basename}: integridad OK (hash: {result['mem_hash']})")
    
    print(f"\n{BOLD}{'─' * 70}{RESET}")
    print(f"\n  {CYAN}═══ Resumen ═══{RESET}")
    print(f"  Módulos verificados: {checked}")
    print(f"  Módulos comprometidos: {RED if findings > 0 else GREEN}{findings}{RESET}")
    
    if findings > 0:
        print(f"\n  {RED}⚠ ACCIÓN RECOMENDADA:{RESET}")
        print(f"    1. Dump completo de memoria del proceso")
        print(f"    2. Análisis con YARA del módulo stompeado")
        print(f"    3. Revisar conexiones de red del proceso")
        print(f"    4. Identificar proceso padre y timeline")
    else:
        print(f"\n  {GREEN}✓ No se detectó module stomping en este proceso{RESET}")
    
    print()


def demo_mode():
    """Modo demostración: muestra cómo funciona la detección."""
    print(f"{BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━{RESET}")
    print(f"  MODO DEMOSTRACIÓN — Module Stomping Detection")
    print(f"{BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━{RESET}\n")
    
    print(f"  {CYAN}Escenario:{RESET} Un atacante ha sobreescrito amsi.dll en un proceso\n")
    print(f"  {YELLOW}[PASO 1]{RESET} Leer .text section de amsi.dll desde MEMORIA del proceso")
    print(f"           → Hash: {RED}a7f3b2c1d4e5f6a7{RESET}\n")
    print(f"  {YELLOW}[PASO 2]{RESET} Leer .text section de amsi.dll desde DISCO")
    print(f"           → Hash: {GREEN}8b4c2d1e5f6a7b3c{RESET}\n")
    print(f"  {YELLOW}[PASO 3]{RESET} Comparar hashes:")
    print(f"           Memoria: {RED}a7f3b2c1d4e5f6a7{RESET}")
    print(f"           Disco:   {GREEN}8b4c2d1e5f6a7b3c{RESET}")
    print(f"           → {RED}¡DIFIEREN! → MODULE STOMPING DETECTADO{RESET}\n")
    
    print(f"  {YELLOW}[PASO 4]{RESET} Analizar diferencias:")
    print(f"           Offset: 0x1000 (inicio de .text)")
    print(f"           Disco:   {GREEN}48 89 5c 24 08 48 89 6c 24 10{RESET} (código original)")
    print(f"           Memoria: {RED}4c 8b d1 b8 18 00 00 00 0f 05{RESET} (syscall stub!)\n")
    
    print(f"  {RED}⚠ CONCLUSIÓN:{RESET} El atacante reemplazó AmsiScanBuffer con un stub")
    print(f"    que siempre retorna AMSI_RESULT_CLEAN, deshabilitando AMSI.\n")
    
    # Escanear el proceso actual como ejemplo
    print(f"\n{BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━{RESET}")
    print(f"  Escaneando proceso actual (PID: {os.getpid()}) como ejemplo...")
    print(f"{BOLD}━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━{RESET}\n")
    scan_process(os.getpid())


if __name__ == '__main__':
    print_banner()
    
    if len(sys.argv) < 2:
        print(f"  Uso: {sys.argv[0]} <PID>")
        print(f"       {sys.argv[0]} --demo")
        print(f"\n  Ejemplo:")
        print(f"    sudo python3 {sys.argv[0]} $(pidof firefox)")
        print(f"    python3 {sys.argv[0]} --demo\n")
        sys.exit(1)
    
    if sys.argv[1] == '--demo':
        demo_mode()
    else:
        try:
            pid = int(sys.argv[1])
            scan_process(pid)
        except ValueError:
            print(f"{RED}  [ERROR]{RESET} PID debe ser un número")
            sys.exit(1)
