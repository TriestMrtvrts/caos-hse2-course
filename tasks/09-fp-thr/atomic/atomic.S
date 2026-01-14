.intel_syntax noprefix

.section .note.GNU-stack

.text

.global AtomicStore
AtomicStore:
    mov rax, rsi
    xchg [rdi], rax
    ret

.global AtomicLoad
AtomicLoad:
    mov rax, [rdi]
    lfence
    ret

.global AtomicFetchAdd
AtomicFetchAdd:
    mov rax, rsi
    lock xadd [rdi], rax
    ret

.global AtomicExchange
AtomicExchange:
    mov rax, rsi
    lock xchg [rdi], rax
    ret