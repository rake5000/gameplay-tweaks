.text
# At these mid-function sites RSP is 16-byte aligned; the callbacks use the
# Windows x64 calling convention. Preserve flags and all volatile GPR/XMMs.
.macro suppression_save
    pushfq
    push %rax
    push %rcx
    push %rdx
    push %r8
    push %r9
    push %r10
    push %r11
    sub $128,%rsp
    movups %xmm0,32(%rsp)
    movups %xmm1,48(%rsp)
    movups %xmm2,64(%rsp)
    movups %xmm3,80(%rsp)
    movups %xmm4,96(%rsp)
    movups %xmm5,112(%rsp)
.endm
.macro suppression_restore
    movups 32(%rsp),%xmm0
    movups 48(%rsp),%xmm1
    movups 64(%rsp),%xmm2
    movups 80(%rsp),%xmm3
    movups 96(%rsp),%xmm4
    movups 112(%rsp),%xmm5
    add $128,%rsp
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rdx
    pop %rcx
    pop %rax
    popfq
.endm
.globl suppression_113_orientation_bridge
suppression_113_orientation_bridge:
    suppression_save
    mov %rdi,%rcx
    call suppression_113_should_skip_orientation
    test %al,%al
    jnz .Lorient_skip
    suppression_restore
    cmpl %eax,0x15c(%rdi)
    jge .Lorient_native_skip
    test %eax,%eax
    je .Lorient_native_skip
    jmp *suppression_113_orientation_resume(%rip)
.Lorient_skip:
    suppression_restore
.Lorient_native_skip:
    jmp *suppression_113_orientation_skip(%rip)

.globl suppression_113_menu_bridge
suppression_113_menu_bridge:
    suppression_save
    mov %r13,%rcx
    mov %r14,%rdx
    lea 0xe0(%rbp),%r8
    # Saved frame is 192 bytes below native RSP.
    lea 0x10c(%rsp),%r9
    call suppression_113_append_button
    test %al,%al
    jnz .Lmenu_skip
    suppression_restore
    mov 0x488(%r13),%r10
    mov $0x811c9dc5,%r12d
    test %r10,%r10
    jmp *suppression_113_menu_resume(%rip)
.Lmenu_skip:
    suppression_restore
    mov $0x811c9dc5,%r12d
    jmp *suppression_113_menu_skip(%rip)
