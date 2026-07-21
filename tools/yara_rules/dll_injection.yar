/*
 * ═══════════════════════════════════════════════════════════════════════════════
 * YARA RULES — Detección de DLL Injection & Evasión
 * MAR404 — Cacería de Amenazas (Threat Hunter)
 * ═══════════════════════════════════════════════════════════════════════════════
 */

rule Reflective_DLL_Injection_Indicators
{
    meta:
        description = "Detecta indicadores de Reflective DLL Injection"
        author = "MAR404 Threat Hunting Lab"
        date = "2025-01-01"
        mitre_attack = "T1055.001"
        severity = "high"
    
    strings:
        // Patrón de loader reflectivo (resolución manual de imports)
        $reflective_loader_1 = "ReflectiveLoader" ascii
        $reflective_loader_2 = "GetProcAddress" ascii
        $reflective_loader_3 = "LoadLibraryA" ascii
        $reflective_loader_4 = "VirtualAlloc" ascii
        
        // Headers PE en memoria
        $mz_header = { 4D 5A 90 00 }
        $pe_sig = "PE\x00\x00"
        
        // Syscall patterns (direct syscall stubs)
        $syscall_stub_1 = { 4C 8B D1 B8 ?? 00 00 00 0F 05 C3 }
        $syscall_stub_2 = { 49 89 CA B8 ?? 00 00 00 0F 05 C3 }
        
        // ELF magic en regiones inesperadas
        $elf_magic = { 7F 45 4C 46 }
    
    condition:
        ($mz_header at 0 or $elf_magic at 0) and
        (2 of ($reflective_loader_*) or any of ($syscall_stub_*))
}

rule DLL_SideLoading_Proxy
{
    meta:
        description = "Detecta DLL maliciosa que proxea funciones legítimas"
        author = "MAR404 Threat Hunting Lab"
        date = "2025-01-01"
        mitre_attack = "T1574.002"
        severity = "high"
    
    strings:
        // Exports comunes de version.dll que son proxeados
        $export_1 = "GetFileVersionInfoA" ascii
        $export_2 = "GetFileVersionInfoW" ascii
        $export_3 = "GetFileVersionInfoSizeA" ascii
        $export_4 = "VerQueryValueA" ascii
        $export_5 = "VerQueryValueW" ascii
        
        // Indicadores de proxy DLL
        $proxy_1 = "pragma comment(linker" ascii
        $proxy_2 = "original" ascii nocase
        $proxy_3 = "forward" ascii nocase
        
        // Strings sospechosos adicionales
        $suspicious_1 = "CreateRemoteThread" ascii
        $suspicious_2 = "VirtualAllocEx" ascii
        $suspicious_3 = "WriteProcessMemory" ascii
        $suspicious_4 = "NtCreateThreadEx" ascii
    
    condition:
        uint16(0) == 0x5A4D and
        filesize < 500KB and
        3 of ($export_*) and
        any of ($suspicious_*)
}

rule Sleep_Obfuscation_Indicators
{
    meta:
        description = "Detecta técnicas de Sleep Obfuscation (Ekko/Foliage)"
        author = "MAR404 Threat Hunting Lab"
        date = "2025-01-01"
        mitre_attack = "T1027"
        severity = "medium"
    
    strings:
        // Timer-based sleep obfuscation
        $timer_1 = "CreateTimerQueueTimer" ascii
        $timer_2 = "NtCreateTimer" ascii
        $timer_3 = "RtlCreateTimer" ascii
        
        // Encryption functions used
        $crypto_1 = "SystemFunction032" ascii  // RC4 via ntdll
        $crypto_2 = "SystemFunction036" ascii  // RNG
        $crypto_3 = "BCryptEncrypt" ascii
        
        // Memory protection changes
        $prot_1 = "VirtualProtect" ascii
        $prot_2 = "NtProtectVirtualMemory" ascii
        
        // Stack spoofing indicators
        $stack_1 = "RtlCaptureContext" ascii
        $stack_2 = "NtContinue" ascii
        $stack_3 = "SetThreadContext" ascii
    
    condition:
        uint16(0) == 0x5A4D and
        any of ($timer_*) and
        any of ($crypto_*) and
        any of ($prot_*)
}

rule Direct_Syscall_Binary
{
    meta:
        description = "Detecta binarios que usan Direct Syscalls"
        author = "MAR404 Threat Hunting Lab"
        date = "2025-01-01"
        mitre_attack = "T1106"
        severity = "high"
    
    strings:
        // SysWhispers patterns
        $whispers_1 = "SysWhispers" ascii nocase
        $whispers_2 = "syscall" ascii
        
        // HellsGate pattern (dynamic SSN resolution)
        $hellsgate_1 = { 4C 8B D1 B8 }  // mov r10, rcx; mov eax, ...
        $hellsgate_2 = { 0F 05 C3 }      // syscall; ret
        
        // Common NT function names without imports
        $nt_func_1 = "NtAllocateVirtualMemory" ascii
        $nt_func_2 = "NtWriteVirtualMemory" ascii
        $nt_func_3 = "NtCreateThreadEx" ascii
        $nt_func_4 = "NtProtectVirtualMemory" ascii
        $nt_func_5 = "NtQueueApcThread" ascii
    
    condition:
        uint16(0) == 0x5A4D and
        filesize < 2MB and
        (#hellsgate_1 > 3 and #hellsgate_2 > 3) and
        2 of ($nt_func_*)
}

rule Emotet_DLL_Loader
{
    meta:
        description = "Detecta DLLs de Emotet (loader stage)"
        author = "MAR404 Threat Hunting Lab"
        date = "2025-01-01"
        mitre_attack = "T1055.012"
        severity = "critical"
    
    strings:
        $s1 = "DllRegisterServer" ascii
        $s2 = "rundll32" ascii nocase
        $s3 = { 68 ?? ?? ?? ?? FF 15 }  // push addr; call [import]
        
        // Emotet-specific patterns
        $emotet_1 = { 8B 45 ?? 83 C0 ?? 50 8B 4D ?? 51 }
        $emotet_2 = { C7 45 ?? 00 00 00 00 EB ?? 8B 55 ?? 83 C2 01 }
    
    condition:
        uint16(0) == 0x5A4D and
        filesize < 1MB and
        $s1 and
        (#s3 > 5) and
        any of ($emotet_*)
}
