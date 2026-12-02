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

.globl run_suppression_menu_bridge_114_b
run_suppression_menu_bridge_114_b:
    push %r12
    push %r15
    sub $0x208,%rsp
    mov %rcx,%r12
    mov %rdx,0x1e0(%rsp)
    lea 0x40(%rsp),%rax
    mov %rax,0x1e8(%rsp)
    lea 0x38(%rsp),%r15
    movl $0,(%r15)
    movq $0,0x40(%rsp)
    lea .Lm_b_resume(%rip),%rax
    mov %rax,suppression_114_b_menu_resume(%rip)
    lea .Lm_b_skip(%rip),%rax
    mov %rax,suppression_114_b_menu_skip(%rip)
    mov $0x12345678,%r10d
    movd %r10d,%xmm2
    mov $0x87654321,%r9d
    stc
    jmp suppression_114_b_menu_bridge
.Lm_b_resume:
    jz .Lm_b_fail
    cmp 0x488(%r12),%r9
    jne .Lm_b_fail
    cmpl $0,(%r15)
    jne .Lm_b_fail
    mov $2,%eax
    jmp .Lm_b_check
.Lm_b_skip:
    cmpl $1,(%r15)
    jne .Lm_b_native_skip
    cmpq $0x1234,0x40(%rsp)
    jne .Lm_b_fail
    mov $0x87654321,%eax
    cmp %rax,%r9
    jne .Lm_b_fail
    mov $1,%eax
    jmp .Lm_b_check
.Lm_b_native_skip:
    test %r9,%r9
    jne .Lm_b_fail
    cmpl $0,(%r15)
    jne .Lm_b_fail
    mov $3,%eax
.Lm_b_check:
    cmp $0x12345678,%r10d
    jne .Lm_b_fail
    movd %xmm2,%ecx
    cmp $0x12345678,%ecx
    jne .Lm_b_fail
    jmp .Lm_b_return
.Lm_b_fail:
    xor %eax,%eax
.Lm_b_return:
    add $0x208,%rsp
    pop %r15
    pop %r12
    ret
