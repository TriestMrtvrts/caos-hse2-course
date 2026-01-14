.intel_syntax noprefix
.section .note.GNU-stack

.text
.global Call

// rdi - number
// rsi - start of array
// rdx - end of array if false, nullptr else
// rcx - number of elements if true, 0 else
Call:
        push rbx
        push r12
        push r15


        mov rbx, rdi
        mov r12, rsi
        mov rax, rsi
        mov r15, rdx

        sub rsp, 8 // alignment
        push rcx

        call MinMax

        pop rcx
        add rsp, 8 // alignment

        pop r15
        pop r12
        pop rbx
        ret
