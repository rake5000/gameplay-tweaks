.text
# Exercise real bridge jumps using the native register and stack contract.
.globl run_suppression_orientation_bridge
run_suppression_orientation_bridge:
    push %rdi
    sub $32,%rsp
    mov %rcx,%rdi
    lea .Loresume(%rip),%rax
    mov %rax,suppression_113_orientation_resume(%rip)
    lea .Loskip(%rip),%rax
    mov %rax,suppression_113_orientation_skip(%rip)
    mov %edx,%eax
    mov $0x12345678,%r9d
    movd %r9d,%xmm2
    jmp suppression_113_orientation_bridge
.Loresume:
    mov $2,%r10d
    jmp .Locheck
.Loskip:
    mov $1,%r10d
.Locheck:
    cmp $0x12345678,%r9d
    jne .Lofail
    movd %xmm2,%ecx
    cmp $0x12345678,%ecx
    jne .Lofail
    cmp %edx,%eax
    jne .Lofail
    mov %r10d,%eax
    jmp .Loreturn
.Lofail:
    xor %eax,%eax
.Loreturn:
    add $32,%rsp
    pop %rdi
    ret

.globl run_suppression_menu_bridge
run_suppression_menu_bridge:
    push %rbp
    push %r12
    push %r13
    push %r14
    sub $0x208,%rsp
    lea 0x70(%rsp),%rbp
    mov %rcx,%r13
    mov %rdx,%r14
    movl $0,0x4c(%rsp)
    movq $0,0xe0(%rbp)
    lea .Lmresume(%rip),%rax
    mov %rax,suppression_113_menu_resume(%rip)
    lea .Lmskip(%rip),%rax
    mov %rax,suppression_113_menu_skip(%rip)
    mov $0x12345678,%r9d
    movd %r9d,%xmm2
    mov $0x87654321,%r10d
    stc
    jmp suppression_113_menu_bridge
.Lmresume:
    # Native replay sets ZF from the primary template pointer (zero here).
    jnz .Lmfail
    test %r10,%r10
    jnz .Lmfail
    cmpl $0,0x4c(%rsp)
    jne .Lmfail
    cmpq $0,0xe0(%rbp)
    jne .Lmfail
    mov $2,%eax
    jmp .Lmcheck
.Lmskip:
    jnc .Lmfail
    mov $0x87654321,%eax
    cmp %rax,%r10
    jne .Lmfail
    cmpl $1,0x4c(%rsp)
    jne .Lmfail
    cmpq $0x1234,0xe0(%rbp)
    jne .Lmfail
    mov $1,%eax
.Lmcheck:
    cmp $0x811c9dc5,%r12d
    jne .Lmfail
    cmp $0x12345678,%r9d
    jne .Lmfail
    movd %xmm2,%ecx
    cmp $0x12345678,%ecx
    jne .Lmfail
    jmp .Lmreturn
.Lmfail:
    xor %eax,%eax
.Lmreturn:
    add $0x208,%rsp
    pop %r14
    pop %r13
    pop %r12
    pop %rbp
    ret

.globl run_suppression_collision_bridge
run_suppression_collision_bridge:
    push %rbx
    push %rdi
    push %r13
    sub $32,%rsp
    mov %rcx,%rdi
    mov %rdx,%r13
    lea .Lcresume(%rip),%rax
    mov %rax,suppression_113_collision_resume(%rip)
    lea .Lcskip(%rip),%rax
    mov %rax,suppression_113_collision_skip(%rip)
    mov $0x12345678,%r9d
    movd %r9d,%xmm2
    mov $0x76543210,%ebx
    stc
    jmp suppression_113_collision_bridge
.Lcresume:
    jnc .Lcfail
    cmp %r13,%rbx
    jne .Lcfail
    cmp $1,%ecx
    jne .Lcfail
    mov $2,%eax
    jmp .Lccheck
.Lcskip:
    jnc .Lcfail
    cmp $0x76543210,%ebx
    jne .Lcfail
    mov $1,%eax
.Lccheck:
    cmp $0x12345678,%r9d
    jne .Lcfail
    movd %xmm2,%ecx
    cmp $0x12345678,%ecx
    jne .Lcfail
    jmp .Lcreturn
.Lcfail:
    xor %eax,%eax
.Lcreturn:
    add $32,%rsp
    pop %r13
    pop %rdi
    pop %rbx
    ret
