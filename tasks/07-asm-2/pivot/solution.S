.intel_syntax noprefix
.section .note.GNU-stack

.text
.global Partition
Partition:
    push rbp
    mov  rbp, rsp

    mov  r8, rbx
    xor  eax, eax
    xor  ecx, ecx
    mov  edx, esi
    dec  edx 

.Lloop:
    cmp  ecx, edx
    jg   .done
    movsx r9d, word ptr [r8 + rcx*2]
    cmp  r9d, edi
    jl   .lt_case
    jg   .gt_case
    inc  ecx
    jmp  .Lloop

.lt_case:
    cmp  eax, ecx
    je   .lt_same
    mov  r10w, word ptr [r8 + rax*2]
    mov  r11w, word ptr [r8 + rcx*2]
    mov  word ptr [r8 + rax*2], r11w
    mov  word ptr [r8 + rcx*2], r10w
.lt_same:
    inc  eax
    inc  ecx
    jmp  .Lloop

.gt_case:
    mov  r10w, word ptr [r8 + rcx*2]
    mov  r11w, word ptr [r8 + rdx*2]
    mov  word ptr [r8 + rcx*2], r11w
    mov  word ptr [r8 + rdx*2], r10w
    dec  edx
    jmp  .Lloop

.done:
    leave
    ret