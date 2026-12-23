.text
# 116 mid-function bridges, independent register contracts.
.macro hvt_save_115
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
.endm
.macro hvt_restore_115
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
.endm
.globl hvt_stub_115_drag
hvt_stub_115_drag:
    hvt_save_115
    mov 56(%rbx),%rcx
    mov $14,%edx
    call hvt_gate
    cmp $2,%eax
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_drag(%rip)
.globl hvt_stub_115_roster
hvt_stub_115_roster:
    hvt_save_115
    mov %rdi,%rcx
    mov $50,%edx
    call hvt_gate
    cmp $0,%eax
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_roster(%rip)
.globl hvt_stub_115_circle
hvt_stub_115_circle:
    hvt_save_115
    mov (%rbx),%rcx
    mov $49,%edx
    call hvt_gate
    cmp $0,%eax
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_circle(%rip)
.globl hvt_stub_115_constructor
hvt_stub_115_constructor:
    # B6F10: RBX is human, RAX is template, RCX is editor.
    # R13 has been restored; the displaced CMP uses immediate zero.
    hvt_save_115
    mov (%rbx),%rcx
    mov $4,%edx
    call hvt_gate
    cmp $0,%eax
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_constructor(%rip)
.globl hvt_stub_115_count1
hvt_stub_115_count1:
    hvt_save_115
    mov (%rbx),%rcx
    mov $1,%edx
    call hvt_gate
    cmp $0,%al
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_count1(%rip)
.globl hvt_stub_115_count2
hvt_stub_115_count2:
    hvt_save_115
    mov (%rbx),%rcx
    mov $1,%edx
    call hvt_gate
    cmp $0,%al
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_count2(%rip)
.globl hvt_stub_115_rescue1
hvt_stub_115_rescue1:
    hvt_save_115
    mov %rdi,%rcx
    mov $1,%edx
    call hvt_gate
    cmp (%rbx),%al
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_rescue1(%rip)
.globl hvt_stub_115_rescue2
hvt_stub_115_rescue2:
    hvt_save_115
    mov %rdi,%rcx
    mov $1,%edx
    call hvt_gate
    cmp $0,%al
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_rescue2(%rip)
.globl hvt_stub_115_rescue3
hvt_stub_115_rescue3:
    hvt_save_115
    mov %rdi,%rcx
    mov $1,%edx
    call hvt_gate
    cmp $0,%al
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_rescue3(%rip)
.globl hvt_stub_115_arrest1
hvt_stub_115_arrest1:
    hvt_save_115
    mov (%rbx),%rcx
    mov $1,%edx
    call hvt_gate
    cmp $0,%al
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_arrest1(%rip)
.globl hvt_stub_115_arrest2
hvt_stub_115_arrest2:
    hvt_save_115
    mov (%rbx),%rcx
    mov $1,%edx
    call hvt_gate
    cmp $0,%al
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_arrest2(%rip)
.globl hvt_stub_115_default_cuffed
hvt_stub_115_default_cuffed:
    hvt_save_115
    mov %r13,%rcx
    mov $2,%edx
    call hvt_gate
    cmp $0,%al
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_default_cuffed(%rip)
.globl hvt_stub_115_default_surrender
hvt_stub_115_default_surrender:
    hvt_save_115
    mov %r13,%rcx
    mov $7,%edx
    call hvt_gate
    cmp $0,%al
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_default_surrender(%rip)
.globl hvt_stub_115_arrest_complete
hvt_stub_115_arrest_complete:
    hvt_save_115
    mov %rbp,%rcx
    mov $6,%edx
    call hvt_gate
    cmp $0,%eax
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_arrest_complete(%rip)
.globl hvt_stub_115_closest
hvt_stub_115_closest:
    hvt_save_115
    mov %r14,%rcx
    mov $37,%edx
    call hvt_gate
    cmp %r12d,%eax
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_closest(%rip)
.globl hvt_stub_115_menu_surrender
hvt_stub_115_menu_surrender:
    hvt_save_115
    mov 24(%rbx),%rcx
    mov $7,%edx
    call hvt_gate
    cmp $0,%al
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_menu_surrender(%rip)
.globl hvt_stub_115_menu_cuffed
hvt_stub_115_menu_cuffed:
    hvt_save_115
    mov %rdi,%rcx
    mov $2,%edx
    call hvt_gate
    cmp $0,%al
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_menu_cuffed(%rip)
.globl hvt_stub_115_playable
hvt_stub_115_playable:
    hvt_save_115
    mov 72(%rbx),%rdx
    call hvt_playable_115
    cmp $0,%eax
    pushfq
    pop %rax
    mov %rax,64(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_playable(%rip)
.globl hvt_stub_115_default_type
hvt_stub_115_default_type:
    hvt_save_115
    mov %r13,%rcx
    mov $8,%edx
    call hvt_gate
    mov %eax,48(%rbx)
    movl $0,52(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_default_type(%rip)
.globl hvt_stub_115_duplicate
hvt_stub_115_duplicate:
    hvt_save_115
    mov 56(%rbx),%rcx
    mov %r13,%rdx
    call hvt_arrest_duplicate_type
    mov %eax,56(%rbx)
    movl $0,60(%rbx)
    hvt_restore_115
    jmp *hvt_return_115_duplicate(%rip)
.globl hvt_stub_115_path_entry
hvt_stub_115_path_entry:
    hvt_save_115
    mov $3,%edx
    call hvt_gate
    hvt_restore_115
    mov %rcx,%rbx
    mov %rdx,0x30(%rsp)
    jmp *hvt_return_115_path_entry(%rip)
.globl hvt_stub_115_menu_type
hvt_stub_115_menu_type:
    hvt_save_115
    mov 24(%rbx),%rcx
    mov $9,%edx
    call hvt_gate
    mov %eax,%ebp
    hvt_restore_115
    jmp *hvt_return_115_menu_type(%rip)
.globl hvt_stub_115_path_done
hvt_stub_115_path_done:
    hvt_save_115
    mov %r13,%rcx
    mov %esi,%edx
    mov %edi,%r8d
    call hvt_finish_main_path_114_b
    hvt_restore_115
    mov 0x6058(%rsp),%r13
    jmp *hvt_return_115_path_done(%rip)
.globl hvt_stub_115_wheel
hvt_stub_115_wheel:
    hvt_save_115
    mov 8(%rbx),%rcx
    mov 0xb0(%rbx),%rdx
    lea 0x60(%rbp),%r8
    lea 0xa8(%rbx),%r9
    call hvt_subject_wheel_114_b
    test %al,%al
    jz .L115_wheel_native
    hvt_restore_115
    mov 0x60(%rsp),%edi
    jmp *hvt_wheel_done_115(%rip)
.L115_wheel_native:
    hvt_restore_115
    mov 0x224(%r11),%ecx
    jmp *hvt_return_115_wheel(%rip)
.globl hvt_stub_115_vip
hvt_stub_115_vip:
    hvt_save_115
    mov %rbp,%rcx
    call hvt_skip_vip_trigger_113
    test %al,%al
    jnz .L115_vip_skip
    hvt_restore_115
    mov hvt_vip_slot_115(%rip),%rdx
    mov (%rdx),%rdx
    jmp *hvt_return_115_vip(%rip)
.L115_vip_skip:
    hvt_restore_115
    jmp *hvt_vip_skip_115(%rip)
.globl hvt_stub_115_evac_self
hvt_stub_115_evac_self:
    hvt_save_115
    mov (%rbx),%rcx
    call hvt_evacuation_115
    hvt_restore_115
    cmpl %r14d,0x138(%rbx)
    jmp *hvt_return_115_evac_self(%rip)
.globl hvt_stub_115_evac_trooper
hvt_stub_115_evac_trooper:
    hvt_save_115
    mov (%rbx),%rcx
    call hvt_evacuation_115
    hvt_restore_115
    cmpl %r14d,0x138(%rbx)
    jmp *hvt_return_115_evac_trooper(%rip)
.globl hvt_stub_115_rescue_type
hvt_stub_115_rescue_type:
    movl $4,0x138(%rdi)
    hvt_save_115
    mov %rdi,%rcx
    call hvt_rescue_115
    hvt_restore_115
    jmp *hvt_return_115_rescue_type(%rip)
.globl hvt_stub_115_die_cleanup
hvt_stub_115_die_cleanup:
    hvt_save_115
    mov %rsi,%rcx
    call hvt_death_115
    hvt_restore_115
    mov 0x14c0(%rsi),%rcx
    jmp *hvt_return_115_die_cleanup(%rip)
