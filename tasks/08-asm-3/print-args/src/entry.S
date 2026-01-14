.intel_syntax noprefix
.section .note.GNU-stack

.equ SYS_read, 0
.equ SYS_write, 1
.equ SYS_exit, 60

.section .rodata
nl:
    .ascii "\n"

.section .text
.global _start
_start:
    mov rbx, [rsp]
    lea r12, [rsp + 8]

    xor r13, r13
args_loop:
    cmp r13, rbx
    jge after_args

    mov rsi, [r12 + r13*8]
    mov rdi, rsi
    xor rcx, rcx
args_len_loop:
    cmp byte ptr [rdi], 0
    je args_len_done
    inc rdi
    inc rcx
    jmp args_len_loop
args_len_done:
    mov rax, SYS_write
    mov rdi, 1
    mov rdx, rcx
    syscall

    mov rax, SYS_write
    mov rdi, 1
    lea rsi, [rip + nl]
    mov rdx, 1
    syscall

    inc r13
    jmp args_loop

after_args:
    mov rax, SYS_write
    mov rdi, 1
    lea rsi, [rip + nl]
    mov rdx, 1
    syscall

    lea r14, [r12 + rbx*8 + 8]
env_loop:
    mov rsi, [r14]
    test rsi, rsi
    je done

    mov rdi, rsi
    xor rcx, rcx
env_len_loop:
    cmp byte ptr [rdi], 0
    je env_len_done
    inc rdi
    inc rcx
    jmp env_len_loop
env_len_done:
    mov rax, SYS_write
    mov rdi, 1
    mov rdx, rcx
    syscall

    mov rax, SYS_write
    mov rdi, 1
    lea rsi, [rip + nl]
    mov rdx, 1
    syscall

    add r14, 8
    jmp env_loop

done:
    mov rax, SYS_exit
    xor rdi, rdi
    syscall