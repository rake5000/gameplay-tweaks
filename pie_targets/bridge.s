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

# The native default multiplier is 1. Leave it intact for pie drags.
# Action 17 is suppressive fire and retains its native distance fade.
.globl pie_brightness_bridge
pie_brightness_bridge:
maxss %xmm1,%xmm11
pushfq
cmp $17,%ebx
je pie_brightness_store
cmpb $0,pie_full_brightness(%rip)
jne pie_brightness_done
pie_brightness_store:
movss %xmm11,0x218(%rbp)
pie_brightness_done:
popfq
jmp *pie_brightness_resume(%rip)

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

.globl pie_brightness_bridge_113
pie_brightness_bridge_113:
    xorps %xmm12,%xmm12
    divss %xmm1,%xmm0
    minss %xmm0,%xmm2
    pushfq
    cmp $17,%edi
    je .Lpie_native_brightness_113
    cmpb $0,pie_full_brightness(%rip)
    je .Lpie_native_brightness_113
    movss %xmm11,%xmm12
    jmp .Lpie_brightness_done_113
.Lpie_native_brightness_113:
    maxss %xmm2,%xmm12
.Lpie_brightness_done_113:
    popfq
    jmp *pie_brightness_resume(%rip)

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

.globl pie_brightness_bridge_114_b
pie_brightness_bridge_114_b:
    xorps %xmm11,%xmm11
    push %rax
    mov pie_brightness_divisor_114_b(%rip),%rax
    divss (%rax),%xmm0
    pop %rax
    minss %xmm0,%xmm2
    pushfq
    cmp $17,%edi
    je .Lpie_native_brightness_114_b
    cmpb $0,pie_full_brightness(%rip)
    je .Lpie_native_brightness_114_b
    movss %xmm10,%xmm11
    jmp .Lpie_brightness_done_114_b
.Lpie_native_brightness_114_b:
    maxss %xmm2,%xmm11
.Lpie_brightness_done_114_b:
    popfq
    jmp *pie_brightness_resume(%rip)
