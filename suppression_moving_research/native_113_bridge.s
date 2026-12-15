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

# RDI is the triggered waypoint; R13 is the collision owner. Enter before
# the inlined DoAction can set STAND or dispatch native suppression.
.globl suppression_113_collision_bridge
suppression_113_collision_bridge:
    suppression_save
    mov %rdi,%rcx
    mov %r13,%rdx
    call suppression_113_collision_dispatch
    test %al,%al
    jnz .Lcollision_skip
    suppression_restore
    mov 0x16c(%rdi),%ecx
    mov suppression_113_collision_server_slot(%rip),%rax
    mov (%rax),%rax
    mov 0x2e8(%rax,%rcx,8),%rbx
    jmp *suppression_113_collision_resume(%rip)
.Lcollision_skip:
    suppression_restore
    jmp *suppression_113_collision_skip(%rip)

# 114-B FillUtilityOptions: R12 human; saved template and button array are
# native RSP+1e0/1e8, R15 is the count pointer. Native RSP is aligned.
.globl suppression_114_b_menu_bridge
suppression_114_b_menu_bridge:
    suppression_save
    mov %r12,%rcx
    mov 0x2a0(%rsp),%rdx
    mov 0x2a8(%rsp),%r8
    mov %r15,%r9
    call suppression_113_append_button
    test %al,%al
    jnz .Lmenu_b_skip
    suppression_restore
    mov 0x488(%r12),%r9
    test %r9,%r9
    je .Lmenu_b_native_skip
    jmp *suppression_114_b_menu_resume(%rip)
.Lmenu_b_skip:
    suppression_restore
.Lmenu_b_native_skip:
    jmp *suppression_114_b_menu_skip(%rip)

# 115 menu: R15 owner, RBP+e0 context, RBP+e8 button array, R12 count.
.globl suppression_115_menu_bridge
suppression_115_menu_bridge:
    suppression_save
    mov %r15,%rcx
    mov 0xe0(%rbp),%rdx
    mov 0xe8(%rbp),%r8
    mov %r12,%r9
    call suppression_113_append_button
    test %al,%al
    jnz .Lmenu_115_skip
    suppression_restore
    mov 0x488(%r15),%r10
    test %r10,%r10
    je .Lmenu_115_native_skip
    jmp *suppression_115_menu_resume(%rip)
.Lmenu_115_skip:
    suppression_restore
.Lmenu_115_native_skip:
    jmp *suppression_115_menu_skip(%rip)

# 115 inlined DoAction: same owner/waypoint inputs as 113, separate joins.
.globl suppression_115_collision_bridge
suppression_115_collision_bridge:
    suppression_save
    mov %rdi,%rcx
    mov %r13,%rdx
    call suppression_113_collision_dispatch
    test %al,%al
    jnz .Lcollision_115_skip
    suppression_restore
    mov 0x16c(%rdi),%ecx
    mov suppression_113_collision_server_slot(%rip),%rax
    mov (%rax),%rax
    mov 0x2e8(%rax,%rcx,8),%rbx
    jmp *suppression_115_collision_resume(%rip)
.Lcollision_115_skip:
    suppression_restore
    jmp *suppression_115_collision_skip(%rip)
