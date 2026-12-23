.text
.macro pie_restore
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
.globl pie_target_bridge_115
pie_target_bridge_115:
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
    pie_restore
    mov 0x20(%rsi),%rax
    mov %r14d,%edi
    jmp *pie_accept(%rip)
.Lpie_reject_114_b:
    pie_restore
    mov 0x20(%rsi),%rax
    mov %r14d,%edi
    jmp *pie_reject(%rip)

