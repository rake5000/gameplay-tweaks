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
# 116 menu: R12 owner, original RSP+48 context, +58 buttons, +50 count.
.globl suppression_115_menu_bridge
suppression_115_menu_bridge:
    suppression_save
    mov %r12,%rcx
    mov 0x108(%rsp),%rdx
    mov 0x118(%rsp),%r8
    mov 0x110(%rsp),%r9
    call suppression_append_button
    test %al,%al
    jnz .Lmenu_115_skip
    suppression_restore
    mov 0x488(%r12),%r10
    test %r10,%r10
    je .Lmenu_115_native_skip
    jmp *suppression_115_menu_resume(%rip)
.Lmenu_115_skip:
    suppression_restore
.Lmenu_115_native_skip:
    jmp *suppression_115_menu_skip(%rip)

# 116 inlined DoAction: same owner/waypoint inputs as 113, separate joins.
.globl suppression_115_collision_bridge
suppression_115_collision_bridge:
    suppression_save
    mov %rdi,%rcx
    mov %r13,%rdx
    call suppression_collision_dispatch
    test %al,%al
    jnz .Lcollision_115_skip
    suppression_restore
    mov 0x16c(%rdi),%ecx
    mov suppression_collision_server_slot(%rip),%rax
    mov (%rax),%rax
    mov 0x2e8(%rax,%rcx,8),%rbx
    jmp *suppression_115_collision_resume(%rip)
.Lcollision_115_skip:
    suppression_restore
    jmp *suppression_115_collision_skip(%rip)

# Both native highlight radii are live in XMM7/XMM9 at this join. The C
# callback returns zero when this is not the local suppression preview.
.globl suppression_115_highlight_bridge
suppression_115_highlight_bridge:
    suppression_save
    mov %r14,%rcx
    call suppression_preview_radius
    movd %xmm0,%eax
    test %eax,%eax
    jz .Lhighlight_native
    movss %xmm0,%xmm7
    movss %xmm0,%xmm9
.Lhighlight_native:
    suppression_restore
    mov 0x250(%r14),%r15d
    movss 0x258(%r14),%xmm11
    jmp *suppression_115_highlight_resume(%rip)
