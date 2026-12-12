.text
.globl pie_exercise_bridge
pie_exercise_bridge:
push %rbx
push %rsi
push %rdi
push %r14
sub $40,%rsp
mov %rcx,%rsi
mov %rdx,%rdi
mov $0x11223344,%r8d
mov $0x22334455,%r9d
mov $0x33445566,%r10d
mov $0x44556677,%r11d
mov $0x55667788,%eax
movd %eax,%xmm2
call pie_target_bridge
cmp $0x11223344,%r8d
jne pie_bad_register
cmp $0x22334455,%r9d
jne pie_bad_register
cmp $0x33445566,%r10d
jne pie_bad_register
cmp $0x44556677,%r11d
jne pie_bad_register
movd %xmm2,%eax
cmp $0x55667788,%eax
jne pie_bad_register
mov %ebx,%eax
add $40,%rsp
pop %r14
pop %rdi
pop %rsi
pop %rbx
ret
pie_bad_register:
ud2
.globl pie_test_accept
pie_test_accept:
mov 0x10(%rsi),%ebx
mov $1,%r14b
ret
.globl pie_test_reject
pie_test_reject:
xor %r14b,%r14b
ret

.globl pie_exercise_bridge_113
pie_exercise_bridge_113:
    push %rdi
    push %rbx
    sub $40,%rsp
    mov %rcx,%rdi
    mov %rdx,%rbx
    mov $0x11223344,%r8d
    movd %r8d,%xmm2
    call pie_target_bridge_113
    cmp $0x11223344,%r8d
    jne pie_bad_register
    movd %xmm2,%eax
    cmp $0x11223344,%eax
    jne pie_bad_register
    mov %edi,%eax
    add $40,%rsp
    pop %rbx
    pop %rdi
    ret

.globl pie_test_accept_113
pie_test_accept_113:
    mov 0x10(%rdi),%edi
    ret
.globl pie_test_reject_113
pie_test_reject_113:
    xor %edi,%edi
    ret

.globl pie_exercise_bridge_114_b
pie_exercise_bridge_114_b:
    push %rsi
    push %rbx
    push %rbp
    push %rdi
    sub $40,%rsp
    mov %rcx,%rsi
    mov %rdx,%rbx
    xor %ebp,%ebp
    mov $0x11223344,%r8d
    mov $0x22334455,%r9d
    mov $0x33445566,%r10d
    mov $0x44556677,%r11d
    movd %r8d,%xmm2
    call pie_target_bridge_114_b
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
    pop %rbp
    pop %rbx
    pop %rsi
    ret
.globl pie_test_accept_114_b
pie_test_accept_114_b:
    mov 0x10(%rsi),%edi
    ret
.globl pie_test_reject_114_b
pie_test_reject_114_b:
    ret

