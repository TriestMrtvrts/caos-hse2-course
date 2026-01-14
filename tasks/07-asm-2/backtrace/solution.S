.intel_syntax noprefix
.section .note.GNU-stack

.section .rodata
str_print_tb:
    .string "print_tb"
str_main:
    .string "main"
str_foo:
    .string "foo"
str_bar:
    .string "bar"

.section .text
.global print_tb
.extern puts
.extern main
.extern foo
.extern bar

print_tb:
    push rbp
    mov rbp, rsp

    push rbx
    push r12
    push r13
    push r14

    lea rdi, [rip + str_print_tb]
    call puts

    lea r12, [rip + main]
    lea r13, [rip + foo]
    lea r14, [rip + bar]

    mov rbx, rbp

.loop_frames:
    mov rax, [rbx + 8]

    mov ecx, -1
    mov rdx, -1

    mov r8, rax
    sub r8, r12
    jc .skip_main
    cmp r8, rdx
    jae .skip_main
    mov rdx, r8
    mov ecx, 0
.skip_main:

    mov r8, rax
    sub r8, r13
    jc .skip_foo
    cmp r8, rdx
    jae .skip_foo
    mov rdx, r8
    mov ecx, 1
.skip_foo:

    mov r8, rax
    sub r8, r14
    jc .skip_bar
    cmp r8, rdx
    jae .skip_bar
    mov rdx, r8
    mov ecx, 2
.skip_bar:

    cmp ecx, -1
    je .done

    cmp ecx, 0
    je .print_main
    cmp ecx, 1
    je .print_foo

    lea rdi, [rip + str_bar]
    jmp .do_print

.print_main:
    lea rdi, [rip + str_main]
    jmp .do_print

.print_foo:
    lea rdi, [rip + str_foo]

.do_print:
    call puts

    cmp ecx, 0
    je .done

    mov rbx, [rbx]
    test rbx, rbx
    jne .loop_frames

.done:
    pop r14
    pop r13
    pop r12
    pop rbx
    pop rbp
    ret