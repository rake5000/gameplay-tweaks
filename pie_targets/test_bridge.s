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
