.text
.globl pie_target_bridge
pie_target_bridge:
pushfq
push %rax
push %rcx
push %rdx
push %r8
push %r9
push %r10
push %r11
push %rbx
mov %rsp,%rbx
and $-16,%rsp
sub $128,%rsp
movups %xmm0,32(%rsp)
movups %xmm1,48(%rsp)
movups %xmm2,64(%rsp)
movups %xmm3,80(%rsp)
movups %xmm4,96(%rsp)
movups %xmm5,112(%rsp)
mov %rsi,%rcx
mov %rdi,%rdx
call pie_target_allowed
test %eax,%eax
jz pie_bridge_reject
movups 32(%rsp),%xmm0
movups 48(%rsp),%xmm1
movups 64(%rsp),%xmm2
movups 80(%rsp),%xmm3
movups 96(%rsp),%xmm4
movups 112(%rsp),%xmm5
mov %rbx,%rsp
pop %rbx
pop %r11
pop %r10
pop %r9
pop %r8
pop %rdx
pop %rcx
pop %rax
popfq
xor %ebx,%ebx
mov 0x20(%rsi),%rax
jmp *pie_accept(%rip)
pie_bridge_reject:
movups 32(%rsp),%xmm0
movups 48(%rsp),%xmm1
movups 64(%rsp),%xmm2
movups 80(%rsp),%xmm3
movups 96(%rsp),%xmm4
movups 112(%rsp),%xmm5
mov %rbx,%rsp
pop %rbx
pop %r11
pop %r10
pop %r9
pop %r8
pop %rdx
pop %rcx
pop %rax
popfq
xor %ebx,%ebx
mov 0x20(%rsi),%rax
jmp *pie_reject(%rip)

.macro pie_restore_113
    movups 32(%rsp),%xmm0
    movups 48(%rsp),%xmm1
    movups 64(%rsp),%xmm2
    movups 80(%rsp),%xmm3
    movups 96(%rsp),%xmm4
    movups 112(%rsp),%xmm5
    mov %rbp,%rsp
    pop %rbp
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rdx
    pop %rcx
    pop %rax
    popfq
.endm

.globl pie_target_bridge_113
pie_target_bridge_113:
    pushfq
    push %rax
    push %rcx
    push %rdx
    push %r8
    push %r9
    push %r10
    push %r11
    push %rbp
    mov %rsp,%rbp
    and $-16,%rsp
    sub $128,%rsp
    movups %xmm0,32(%rsp)
    movups %xmm1,48(%rsp)
    movups %xmm2,64(%rsp)
    movups %xmm3,80(%rsp)
    movups %xmm4,96(%rsp)
    movups %xmm5,112(%rsp)
    mov %rdi,%rcx
    mov %rbx,%rdx
    call pie_target_allowed
    test %eax,%eax
    jz .Lpie_reject_113
    pie_restore_113
    mov 0x20(%rdi),%rax
    jmp *pie_accept(%rip)
.Lpie_reject_113:
    pie_restore_113
    mov 0x20(%rdi),%rax
    jmp *pie_reject(%rip)

# 114-B has the same scope as 113 but the hit is in RSI, and both
# continuations expect the target ID in EDI (default copied from EBP).
.globl pie_target_bridge_114_b
pie_target_bridge_114_b:
    pushfq
    push %rax
    push %rcx
    push %rdx
    push %r8
    push %r9
    push %r10
    push %r11
    push %rbp
    mov %rsp,%rbp
    and $-16,%rsp
    sub $128,%rsp
    movups %xmm0,32(%rsp)
    movups %xmm1,48(%rsp)
    movups %xmm2,64(%rsp)
    movups %xmm3,80(%rsp)
    movups %xmm4,96(%rsp)
    movups %xmm5,112(%rsp)
    mov %rsi,%rcx
    mov %rbx,%rdx
    call pie_target_allowed
    test %eax,%eax
    jz .Lpie_reject_114_b
    pie_restore_113
    mov 0x20(%rsi),%rax
    mov %ebp,%edi
    jmp *pie_accept(%rip)
.Lpie_reject_114_b:
    pie_restore_113
    mov 0x20(%rsi),%rax
    mov %ebp,%edi
    jmp *pie_reject(%rip)

