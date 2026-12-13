/* Built at RVA 0x8F6B3C0. Observe actual load requests, never menu selection.
 * Preserve all incoming registers and execute the displaced native compare. */
.intel_syntax noprefix
.section .text
.global _start
_start:
    pushfq
    push rax
    cmp dword ptr [rip + operation_kind], 3
    jne finish
    cmp edi, 3
    ja finish
    cmp dword ptr [rsi], 0x43524153
    jne finish
    mov rax, qword ptr [rip + operation_cookie]
    cmp qword ptr [rip + sequence], 0
    je capture
    cmp rax, qword ptr [rip + last_cookie]
    je finish
capture:
    inc qword ptr [rip + sequence]
    mov qword ptr [rip + last_cookie], rax
    mov rax, qword ptr [rsi]
    mov qword ptr [rip + slot_name], rax
    lea rax, [rip + users]
    mov eax, dword ptr [rax + rdi*8]
    mov dword ptr [rip + user_id], eax
    mov dword ptr [rip + active], 0
    inc qword ptr [rip + sequence]
finish:
    pop rax
    popfq
    cmp byte ptr [rip + native_flag], 0
    jmp native_resume
