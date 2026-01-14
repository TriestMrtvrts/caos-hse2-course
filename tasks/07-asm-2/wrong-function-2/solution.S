.intel_syntax noprefix
.section .note.GNU-stack

.text
.global Solve

Solve:
    push rbp
    mov rbp, rsp

#ifdef USE_WRONG_1
    mov rax, rdi
    add rax, rsi
    add rax, rdx
#else
    mov rax, rdi
    add rax, rsi
    add rax, rdx
    add rax, rcx
    add rax, r8
    add rax, r9
    add rax, [rbp + 16]
#endif

    pop rbp
    ret