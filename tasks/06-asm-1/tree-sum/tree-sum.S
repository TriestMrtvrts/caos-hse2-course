.intel_syntax noprefix
.section .note.GNU-stack

.section .text

.global TreeSum
TreeSum:
    test rdi, rdi
    jz .null_node

    push rbx
    push r12
    sub rsp, 8

    mov r12, rdi
    mov rbx, [r12]

    mov rdi, [r12 + 8]
    call TreeSum
    add rbx, rax

    mov rdi, [r12 + 16]
    call TreeSum
    add rbx, rax

    mov rax, rbx

    add rsp, 8
    pop r12
    pop rbx
    ret

.null_node:
    xor rax, rax
    ret