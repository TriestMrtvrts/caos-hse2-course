.intel_syntax noprefix
.section .note.GNU-stack

.section .rodata
fmt:
    .string "%ld\n"

.section .text
.global Solve
.extern Process
.extern printf

Solve:
    push rbp
    mov rbp, rsp

    mov rax, rbp
    sub rsp, 16
    mov [rsp], rax
    lea rbx, [rip + after_process]
    mov [rsp + 8], rbx
    mov rbp, rsp
    jmp Process

after_process:
    mov rsi, rax
    lea rdi, [rip + fmt]
    xor eax, eax
    call printf

    mov rsp, rbp
    pop rbp
    ret