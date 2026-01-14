.intel_syntax noprefix
.section .note.GNU-stack

.section .text

.global Deref
Deref:
    mov rax, rdi
    test rsi, rsi
    jz .done

.loop:
    mov rax, [rax]
    dec rsi
    jnz .loop

.done:
    ret
