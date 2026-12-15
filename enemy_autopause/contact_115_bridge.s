.text
.macro save_contact
    pushfq
    pushq %rax
    pushq %rcx
    pushq %rdx
    pushq %r8
    pushq %r9
    pushq %r10
    pushq %r11
    pushq %rbx
    movq %rsp,%rbx
    andq $-16,%rsp
    subq $128,%rsp
    movdqu %xmm0,32(%rsp)
    movdqu %xmm1,48(%rsp)
    movdqu %xmm2,64(%rsp)
    movdqu %xmm3,80(%rsp)
    movdqu %xmm4,96(%rsp)
    movdqu %xmm5,112(%rsp)
.endm
.macro restore_contact
    movdqu 32(%rsp),%xmm0
    movdqu 48(%rsp),%xmm1
    movdqu 64(%rsp),%xmm2
    movdqu 80(%rsp),%xmm3
    movdqu 96(%rsp),%xmm4
    movdqu 112(%rsp),%xmm5
    movq %rbx,%rsp
    popq %rbx
    popq %r11
    popq %r10
    popq %r9
    popq %r8
    popq %rdx
    popq %rcx
    popq %rax
    popfq
.endm
.globl wait_replace_115_bridge
wait_replace_115_bridge:
    save_contact
    movq %rdi,%rcx
    call wait_keep_active_115
    testb %al,%al
    jnz .Lkeep
    restore_contact
    movq 0x1530(%rdi),%rax
    jmp *wait_replace_resume_115(%rip)
.Lkeep:
    restore_contact
    jmp *wait_replace_skip_115(%rip)
.globl clear_post_poll_115_bridge
clear_post_poll_115_bridge:
    save_contact
    movq %r13,%rcx
    call clear_holds_post_poll_115
    restore_contact
    movl 0x290(%r13),%ebx
    jmp *clear_post_poll_resume_115(%rip)
