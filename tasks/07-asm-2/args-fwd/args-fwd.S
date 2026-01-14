.intel_syntax noprefix
.section .note.GNU-stack

.text

.global my.args.forward
my.args.forward:
push rbp
mov rbp, rsp

mov eax, edi
mov rcx, rsi

mov edi, edx
mov esi, eax
mov rdx, rcx

call process

neg eax

pop rbp
ret
