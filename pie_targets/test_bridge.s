.text
.globl pie_exercise_bridge_115
pie_exercise_bridge_115:
    push %rsi
    push %rbx
    push %r14
    push %rdi
    sub $40,%rsp
    mov %rcx,%rsi
    mov %rdx,%rbx
    xor %r14d,%r14d
    mov $0x11223344,%r8d
    mov $0x22334455,%r9d
    mov $0x33445566,%r10d
    mov $0x44556677,%r11d
    movd %r8d,%xmm2
    call pie_target_bridge_115
    cmp $0x11223344,%r8d
    jne pie_bad_register
    cmp $0x22334455,%r9d
    jne pie_bad_register
    cmp $0x33445566,%r10d
    jne pie_bad_register
    cmp $0x44556677,%r11d
    jne pie_bad_register
    movd %xmm2,%eax
    cmp $0x11223344,%eax
    jne pie_bad_register
    mov %edi,%eax
    add $40,%rsp
    pop %rdi
    pop %r14
    pop %rbx
    pop %rsi
    ret
.globl pie_test_accept_115
pie_test_accept_115:
    mov 0x10(%rsi),%edi
    ret
.globl pie_test_reject_115
pie_test_reject_115:
    ret

pie_bad_register:
    ud2
