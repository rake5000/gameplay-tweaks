.text
.globl run_waypoint_bridges
run_waypoint_bridges:
    push %rdi
    push %r14
    sub $40,%rsp
    movdqu %xmm15,16(%rsp)
    mov %rcx,%rdi
    lea .Lafter_enter(%rip),%rax
    mov %rax,waypoint_movement_enter_resume(%rip)
    lea .Lafter_leave(%rip),%rax
    mov %rax,waypoint_movement_leave_resume(%rip)
    mov $23,%r9d
    movd %r9d,%xmm2
    jmp waypoint_movement_enter_bridge
.Lafter_enter:
    test %r14d,%r14d
    jne .Lfail
    cmp $23,%r9d
    jne .Lfail
    movd %xmm2,%eax
    cmp $23,%eax
    jne .Lfail
    stc
    jmp waypoint_movement_leave_bridge
.Lafter_leave:
    jnc .Lfail
    cmp $17,%eax
    jne .Lfail
    cmp $23,%r9d
    jne .Lfail
    movd %xmm2,%eax
    cmp $23,%eax
    jne .Lfail
    movd %xmm15,%eax
    cmp $0x3f800000,%eax
    jne .Lfail
    mov $1,%eax
    jmp .Lreturn
.Lfail:
    xor %eax,%eax
.Lreturn:
    movdqu 16(%rsp),%xmm15
    add $40,%rsp
    pop %r14
    pop %rdi
    ret
