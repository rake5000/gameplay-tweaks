.text
.globl test_highlight_bridge
test_highlight_bridge:
    push %r14
    push %r15
    sub $56,%rsp
    movups %xmm7,0(%rsp)
    movups %xmm9,16(%rsp)
    movups %xmm11,32(%rsp)
    mov %rcx,%r14
    movss 0(%rdx),%xmm7
    movss 4(%rdx),%xmm9
    jmp suppression_115_highlight_bridge

.globl test_highlight_resume
test_highlight_resume:
    movss %xmm7,0(%rdx)
    movss %xmm9,4(%rdx)
    mov %r15d,8(%rdx)
    movss %xmm11,12(%rdx)
    movups 0(%rsp),%xmm7
    movups 16(%rsp),%xmm9
    movups 32(%rsp),%xmm11
    add $56,%rsp
    pop %r15
    pop %r14
    ret
