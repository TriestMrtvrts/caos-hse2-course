.intel_syntax noprefix
.section .note.GNU-stack

.section .text

.global IncRef
IncRef:
    add qword ptr [rdi + 8], 1
    ret

.global DecRef
DecRef:
    test rdi, rdi
    je .Ldec_ret

    push rbx

.Ldec_loop:
    sub qword ptr [rdi + 8], 1
    jne .Ldec_done

    mov rbx, qword ptr [rdi + 0]

    call free

    mov rdi, rbx
    test rdi, rdi
    jne .Ldec_loop

.Ldec_done:
    pop rbx
.Ldec_ret:
    ret

.global Push
Push:
    sub rsp, 24
    mov qword ptr [rsp + 0], rdi
    mov qword ptr [rsp + 8], rsi

    mov edi, 24
    call malloc

    mov rcx, qword ptr [rsp + 0]
    mov qword ptr [rax + 0], rcx
    mov qword ptr [rax + 8], 1
    mov rcx, qword ptr [rsp + 8]
    mov qword ptr [rax + 16], rcx

    mov rdi, qword ptr [rsp + 0]
    test rdi, rdi
    je .Lpush_skip_inc
    call IncRef

.Lpush_skip_inc:
    add rsp, 24
    ret