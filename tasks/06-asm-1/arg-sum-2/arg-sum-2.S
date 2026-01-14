.intel_syntax noprefix
.section .note.GNU-stack

.section .text

.global ArgSumShort
ArgSumShort:
    mov rax, rdi
    add rax, [rsi]
    mov rcx, [rdx]
    add rax, [rcx]
    ret
    ret

.global ArgSumLong
ArgSumLong:
    mov rax, r9
    mov rcx, [rsp + 8]
    add rax, [rcx]
    mov rcx, [rsp + 16]
    mov rcx, [rcx]
    add rax, [rcx]
    ret
