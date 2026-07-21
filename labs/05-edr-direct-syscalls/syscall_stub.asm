; ═══════════════════════════════════════════════════════════════════════════════
; SYSCALL STUB — Ejemplo educativo de Direct Syscall en x86-64 Linux
; ═══════════════════════════════════════════════════════════════════════════════
;
; Este archivo demuestra cómo un atacante ejecuta syscalls directamente
; sin pasar por glibc (equivalente a bypasear ntdll.dll en Windows).
;
; Compilar: nasm -f elf64 -o syscall_stub.o syscall_stub.asm
;
; NOTA: Código 100% educativo para demostrar el concepto.
; ═══════════════════════════════════════════════════════════════════════════════

section .text
global direct_mmap
global direct_write
global direct_mprotect

; ─── direct_mmap: Asignar memoria RWX sin pasar por glibc ────────────────────
; Equivalente Windows: NtAllocateVirtualMemory direct syscall
; 
; Prototipo: void* direct_mmap(void *addr, size_t length, int prot, int flags, int fd, off_t offset)
; Syscall number: 9 (__NR_mmap en x86-64 Linux)
;
; En Windows sería:
;   mov r10, rcx
;   mov eax, 0x18          ; SSN de NtAllocateVirtualMemory
;   syscall
;   ret
direct_mmap:
    ; Los argumentos ya están en los registros correctos (System V ABI)
    ; rdi = addr, rsi = length, rdx = prot, rcx = flags, r8 = fd, r9 = offset
    mov rax, 9              ; __NR_mmap
    mov r10, rcx            ; Linux syscall usa r10 en lugar de rcx
    syscall                 ; ← DIRECT SYSCALL (bypasea glibc)
    ret

; ─── direct_write: Escribir a stdout sin pasar por glibc ─────────────────────
; Equivalente Windows: NtWriteFile direct syscall
;
; Prototipo: ssize_t direct_write(int fd, const void *buf, size_t count)
; Syscall number: 1 (__NR_write)
direct_write:
    mov rax, 1              ; __NR_write
    syscall                 ; ← DIRECT SYSCALL
    ret

; ─── direct_mprotect: Cambiar permisos de memoria ────────────────────────────
; Equivalente Windows: NtProtectVirtualMemory direct syscall
;
; Prototipo: int direct_mprotect(void *addr, size_t len, int prot)
; Syscall number: 10 (__NR_mprotect)
direct_mprotect:
    mov rax, 10             ; __NR_mprotect
    syscall                 ; ← DIRECT SYSCALL
    ret

; ═══════════════════════════════════════════════════════════════════════════════
; NOTAS PARA EL THREAT HUNTER:
;
; 1. Si ves instrucciones SYSCALL fuera de libc/ntdll → SOSPECHOSO
; 2. strace detecta TODAS las syscalls (no puede ser evadido desde usermode)
; 3. En Windows: ETW + InstrumentationCallback detectan esto
; 4. El patrón "mov eax, XX; syscall" en código de usuario = red flag
; ═══════════════════════════════════════════════════════════════════════════════
