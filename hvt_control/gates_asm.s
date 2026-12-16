.text
.globl hvt_stub_0
hvt_stub_0:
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
mov (%rbx),%rcx
mov $32,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_0(%rip)
.globl hvt_stub_1
hvt_stub_1:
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
mov %rdi,%rcx
mov $33,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_1(%rip)
.globl hvt_stub_2
hvt_stub_2:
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
mov %r13,%rcx
mov $34,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_2(%rip)
.globl hvt_stub_3
hvt_stub_3:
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
mov %r14,%rcx
mov $35,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_3(%rip)
.globl hvt_stub_4
hvt_stub_4:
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
mov %rdi,%rcx
mov $36,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_4(%rip)
.globl hvt_stub_5
hvt_stub_5:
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
mov %r15,%rcx
mov $37,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_5(%rip)
.globl hvt_stub_6
hvt_stub_6:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_6(%rip)
.globl hvt_stub_7
hvt_stub_7:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_7(%rip)
.globl hvt_stub_8
hvt_stub_8:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_8(%rip)
.globl hvt_stub_9
hvt_stub_9:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_9(%rip)
.globl hvt_stub_10
hvt_stub_10:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_10(%rip)
.globl hvt_stub_11
hvt_stub_11:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_11(%rip)
.globl hvt_stub_12
hvt_stub_12:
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
mov %rsi,%rcx
mov $1,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_12(%rip)
.globl hvt_stub_13
hvt_stub_13:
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
mov %r15,%rcx
mov $2,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_13(%rip)
.globl hvt_stub_14
hvt_stub_14:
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
mov %rcx,%rcx
mov $3,%edx
call hvt_gate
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
mov %rcx,%rsi
mov %rdx,%rbp
jmp *hvt_return_14(%rip)
.globl hvt_stub_15
hvt_stub_15:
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
mov (%rbx),%rcx
mov $2,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_15(%rip)
.globl hvt_stub_16
hvt_stub_16:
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
mov %rdx,%rcx
mov $48,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_16(%rip)
.globl hvt_stub_17
hvt_stub_17:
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
mov (%rbx),%rcx
mov $49,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_17(%rip)
.globl hvt_stub_18
hvt_stub_18:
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
mov (%rbx),%rcx
mov $50,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_18(%rip)
.globl hvt_stub_19
hvt_stub_19:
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
mov (%rbx),%rcx
mov $51,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_19(%rip)
.globl hvt_stub_20
hvt_stub_20:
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
mov (%rbx),%rcx
mov $4,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_20(%rip)
.globl hvt_stub_21
hvt_stub_21:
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
mov %rbp,%rcx
mov $6,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_21(%rip)
.globl hvt_stub_22
hvt_stub_22:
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
mov %r15,%rcx
mov $7,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_22(%rip)
.globl hvt_stub_23
hvt_stub_23:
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
mov %r15,%rcx
mov $8,%edx
call hvt_gate
mov %eax,48(%rbx)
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
jmp *hvt_return_23(%rip)
.globl hvt_stub_24
hvt_stub_24:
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
mov %r9,%rcx
mov $9,%edx
call hvt_gate
mov %eax,%esi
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
jmp *hvt_return_24(%rip)
.globl hvt_stub_25
hvt_stub_25:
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
mov %r9,%rcx
mov $7,%edx
call hvt_gate
test %eax,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_25(%rip)
.globl hvt_stub_26
hvt_stub_26:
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
mov %rsi,%rcx
mov $10,%edx
call hvt_gate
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
jmp *hvt_return_26(%rip)
.globl hvt_stub_27
hvt_stub_27:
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
mov %rdx,%rcx
mov %r14,%rdx
call hvt_arrest_duplicate_type
mov %eax,32(%rbx)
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
jmp *hvt_return_27(%rip)
.globl hvt_stub_28
hvt_stub_28:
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
mov 0xb0(%rbx),%rcx
mov %r13,%rdx
lea 0x80(%rbp),%r8
lea 0x90(%rbx),%r9
call hvt_subject_wheel
test %al,%al
jz .Lwheel_native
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
jmp *hvt_wheel_done(%rip)
.Lwheel_native:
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
mov 0x268(%rbp),%r8
jmp *hvt_return_28(%rip)
.globl hvt_stub_29
hvt_stub_29:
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
lea -0x148(%r14),%rcx
mov %edi,%edx
mov %r15d,%r8d
mov %r12d,%r9d
call hvt_finish_follow_handoff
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
mov 0x6058(%rsp),%r14
jmp *hvt_return_29(%rip)
.globl hvt_stub_30
hvt_stub_30:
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
mov %r14,%rcx
mov $14,%edx
call hvt_gate
cmp $2,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_30(%rip)

# 1.13 Button2_Drag: 0x13ab23, human in RAX, template in RCX.
.globl hvt_stub_113_30
hvt_stub_113_30:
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
mov 56(%rbx),%rcx
mov $14,%edx
call hvt_gate
cmp $2,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_30(%rip)

.globl hvt_stub_113_playable
hvt_stub_113_playable:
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
mov 72(%rbx),%rdx
call hvt_playable_113
cmp $0,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_playable(%rip)

.globl hvt_stub_113_18
hvt_stub_113_18:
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
mov %rsi,%rcx
mov $50,%edx
call hvt_gate
cmp $0,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_18(%rip)

.globl hvt_stub_113_6
hvt_stub_113_6:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_6(%rip)

.globl hvt_stub_113_7
hvt_stub_113_7:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_7(%rip)

.globl hvt_stub_113_8
hvt_stub_113_8:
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
mov %rdi,%rcx
mov $1,%edx
call hvt_gate
cmp (%rbx),%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_8(%rip)

.globl hvt_stub_113_9
hvt_stub_113_9:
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
mov %rdi,%rcx
mov $1,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_9(%rip)

.globl hvt_stub_113_10
hvt_stub_113_10:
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
mov %rdi,%rcx
mov $1,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_10(%rip)

.globl hvt_stub_113_11
hvt_stub_113_11:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_11(%rip)

.globl hvt_stub_113_12
hvt_stub_113_12:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_12(%rip)

.globl hvt_stub_113_13
hvt_stub_113_13:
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
mov %r14,%rcx
mov $2,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_13(%rip)

.globl hvt_stub_113_21
hvt_stub_113_21:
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
mov %rbp,%rcx
mov $6,%edx
call hvt_gate
cmp $0,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_21(%rip)

.globl hvt_stub_113_22
hvt_stub_113_22:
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
mov %r14,%rcx
mov $7,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_22(%rip)

.globl hvt_stub_113_23
hvt_stub_113_23:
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
mov %r14,%rcx
mov $8,%edx
call hvt_gate
mov %eax,48(%rbx)
movl $0,52(%rbx)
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
jmp *hvt_return_113_23(%rip)

.globl hvt_stub_113_27
hvt_stub_113_27:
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
mov %rax,%rcx
mov %r13,%rdx
call hvt_arrest_duplicate_type
mov %eax,56(%rbx)
movl $0,60(%rbx)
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
jmp *hvt_return_113_27(%rip)

.globl hvt_stub_113_5
hvt_stub_113_5:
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
mov %r14,%rcx
mov $37,%edx
call hvt_gate
cmp %r12d,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_5(%rip)

.globl hvt_stub_113_15
hvt_stub_113_15:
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
mov %r13,%rcx
mov $2,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_15(%rip)

.globl hvt_stub_113_24
hvt_stub_113_24:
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
mov %r13,%rcx
mov $9,%edx
call hvt_gate
mov %eax,%r14d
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
jmp *hvt_return_113_24(%rip)

.globl hvt_stub_113_25
hvt_stub_113_25:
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
mov %r13,%rcx
mov $7,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_25(%rip)

.globl hvt_stub_113_29
hvt_stub_113_29:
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
lea -0x148(%rdi),%rcx
mov %esi,%edx
mov %r15d,%r8d
mov %ebp,%r9d
call hvt_finish_follow_handoff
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
mov 0x6050(%rsp),%rdi
jmp *hvt_return_113_29(%rip)

.globl hvt_stub_113_release
hvt_stub_113_release:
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
movl $4,0x138(%rdi)
mov %rdi,%rcx
call hvt_release_rescued_113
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
jmp *hvt_return_113_release(%rip)

.globl hvt_stub_113_26
hvt_stub_113_26:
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
mov %r14,%rcx
call hvt_skip_vip_trigger_113
test %al,%al
jnz .L113_vip_skip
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
mov hvt_trigger_list_head_113(%rip),%r8
mov (%r8),%r8
jmp *hvt_return_113_26(%rip)
.L113_vip_skip:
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
jmp *hvt_skip_113_26(%rip)

.globl hvt_stub_113_28
hvt_stub_113_28:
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
mov -0x20(%rbp),%rcx
mov 0x88(%rbx),%rdx
lea 0x60(%rbp),%r8
lea 0x90(%rbx),%r9
call hvt_subject_wheel
test %al,%al
jz .L113_wheel_native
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
mov 0x48(%rsp),%edi
jmp *hvt_wheel_done_113(%rip)
.L113_wheel_native:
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
mov 0x358(%rbp),%r11
jmp *hvt_return_113_28(%rip)

.globl hvt_stub_113_14
hvt_stub_113_14:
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
mov $3,%edx
call hvt_gate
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
mov %rcx,%rbx
mov %rdx,%r12
jmp *hvt_return_113_14(%rip)

.globl hvt_stub_113_17
hvt_stub_113_17:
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
mov (%rbx),%rcx
mov $49,%edx
call hvt_gate
cmp $0,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_17(%rip)

.globl hvt_stub_113_20
hvt_stub_113_20:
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
mov %rdi,%rcx
mov $4,%edx
call hvt_gate
cmp $0,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_113_20(%rip)

.globl hvt_stub_113_follow
hvt_stub_113_follow:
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
mov %rsi,%rcx
call hvt_follow_block_113
test %al,%al
jnz .L113_follow_skip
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
mov 0x138(%rsi),%r8d
jmp *hvt_return_113_follow(%rip)
.L113_follow_skip:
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
mov $1,%r8d
jmp *hvt_skip_113_follow(%rip)

.globl hvt_stub_113_stop_follow
hvt_stub_113_stop_follow:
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
mov (%rbx),%rcx
call hvt_follow_block_113
test %al,%al
jnz .L113_stop_follow_skip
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
cmpl $1,0x138(%rbx)
jmp *hvt_return_113_stop_follow(%rip)
.L113_stop_follow_skip:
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

jmp *hvt_skip_113_stop_follow(%rip)

# 114-B staging bridges: only the verified blocks below; not yet installed.
.globl hvt_stub_114_b_drag
hvt_stub_114_b_drag:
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
mov 56(%rbx),%rcx
mov $14,%edx
call hvt_gate
cmp $2,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_drag(%rip)
.globl hvt_stub_114_b_playable
hvt_stub_114_b_playable:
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
mov 72(%rbx),%rdx
call hvt_playable_114_b
cmp $0,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_playable(%rip)
.globl hvt_stub_114_b_roster
hvt_stub_114_b_roster:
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
mov (%rbx),%rcx
mov $50,%edx
call hvt_gate
cmp $0,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_roster(%rip)
.globl hvt_stub_114_b_circle
hvt_stub_114_b_circle:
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
mov (%rbx),%rcx
mov $49,%edx
call hvt_gate
cmp $0,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_circle(%rip)
.globl hvt_stub_114_b_constructor
hvt_stub_114_b_constructor:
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
mov %rdi,%rcx
mov $4,%edx
call hvt_gate
cmp %r13d,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_constructor(%rip)
.globl hvt_stub_114_b_count1
hvt_stub_114_b_count1:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_count1(%rip)
.globl hvt_stub_114_b_count2
hvt_stub_114_b_count2:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_count2(%rip)
.globl hvt_stub_114_b_rescue1
hvt_stub_114_b_rescue1:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
cmp 48(%rbx),%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_rescue1(%rip)
.globl hvt_stub_114_b_rescue2
hvt_stub_114_b_rescue2:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
cmp %r13b,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_rescue2(%rip)
.globl hvt_stub_114_b_rescue3
hvt_stub_114_b_rescue3:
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
mov %rsi,%rcx
mov $1,%edx
call hvt_gate
cmp %bpl,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_rescue3(%rip)
.globl hvt_stub_114_b_arrest1
hvt_stub_114_b_arrest1:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_arrest1(%rip)
.globl hvt_stub_114_b_arrest2
hvt_stub_114_b_arrest2:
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
mov (%rbx),%rcx
mov $1,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_arrest2(%rip)
.globl hvt_stub_114_b_default_cuffed
hvt_stub_114_b_default_cuffed:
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
mov %r15,%rcx
mov $2,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_default_cuffed(%rip)
.globl hvt_stub_114_b_default_surrender
hvt_stub_114_b_default_surrender:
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
mov %r15,%rcx
mov $7,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_default_surrender(%rip)
.globl hvt_stub_114_b_default_type
hvt_stub_114_b_default_type:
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
mov %r15,%rcx
mov $8,%edx
call hvt_gate
mov %eax,48(%rbx)
movl $0,52(%rbx)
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
jmp *hvt_return_114_b_default_type(%rip)
.globl hvt_stub_114_b_arrest_complete
hvt_stub_114_b_arrest_complete:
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
mov %r14,%rcx
mov $6,%edx
call hvt_gate
cmp $0,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_arrest_complete(%rip)
.globl hvt_stub_114_b_duplicate
hvt_stub_114_b_duplicate:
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
mov %rdx,%rcx
mov %r14,%rdx
call hvt_arrest_duplicate_type
mov %eax,32(%rbx)
movl $0,36(%rbx)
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
jmp *hvt_return_114_b_duplicate(%rip)
.globl hvt_stub_114_b_closest
hvt_stub_114_b_closest:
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
mov %r15,%rcx
mov $37,%edx
call hvt_gate
cmp $0,%eax
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_closest(%rip)
.globl hvt_stub_114_b_path_entry
hvt_stub_114_b_path_entry:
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
mov $3,%edx
call hvt_gate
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
mov %rcx,%rbx
mov %rdx,%r12
jmp *hvt_return_114_b_path_entry(%rip)

# 114-B completion and command-wheel bridges.
.globl hvt_stub_114_b_menu_type
hvt_stub_114_b_menu_type:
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
mov (%rbx),%rcx
mov $9,%edx
call hvt_gate
mov %eax,%r13d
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
jmp *hvt_return_114_b_menu_type(%rip)
.globl hvt_stub_114_b_menu_surrender
hvt_stub_114_b_menu_surrender:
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
mov (%rbx),%rcx
mov $7,%edx
call hvt_gate
cmp $0,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_menu_surrender(%rip)
.globl hvt_stub_114_b_menu_cuffed
hvt_stub_114_b_menu_cuffed:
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
mov (%rbx),%rcx
mov $2,%edx
call hvt_gate
cmp %dil,%al
pushfq
pop %rax
mov %rax,64(%rbx)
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
jmp *hvt_return_114_b_menu_cuffed(%rip)
.globl hvt_stub_114_b_path_done
hvt_stub_114_b_path_done:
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
mov %rsi,%rcx
mov %ebp,%edx
mov %r15d,%r8d
call hvt_finish_main_path_114_b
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
mov 0x6050(%rsp),%rsi
jmp *hvt_return_114_b_path_done(%rip)
.globl hvt_stub_114_b_wheel
hvt_stub_114_b_wheel:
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
mov %r13,%rcx
mov %rsi,%rdx
lea 0x80(%rbp),%r8
lea 0xa8(%rbx),%r9
call hvt_subject_wheel_114_b
test %al,%al
jz .Lb_wheel_native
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
jmp *hvt_wheel_done_114_b(%rip)
.Lb_wheel_native:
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
mov 0x224(%r13),%eax
jmp *hvt_return_114_b_wheel(%rip)
.globl hvt_stub_114_b_vip
hvt_stub_114_b_vip:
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
mov %rsi,%rcx
call hvt_skip_vip_trigger_113
test %al,%al
jnz .Lb_vip_skip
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
pushq hvt_return_114_b_vip(%rip)
jmp *hvt_native_vip_114_b(%rip)
.Lb_vip_skip:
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
jmp *hvt_return_114_b_vip(%rip)

# 115 mid-function bridges, independent register contracts.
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
    mov %r12,%rcx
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
    mov %r12,%rcx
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
    mov %r12,%rcx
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
    mov %rdx,%r12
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
    mov %rdi,%rcx
    mov %esi,%edx
    mov %r15d,%r8d
    call hvt_finish_main_path_114_b
    hvt_restore_115
    mov 0x6050(%rsp),%rdi
    jmp *hvt_return_115_path_done(%rip)
.globl hvt_stub_115_wheel
hvt_stub_115_wheel:
    hvt_save_115
    mov 8(%rbx),%rcx
    mov 0xa0(%rbx),%rdx
    lea 0x50(%rbp),%r8
    lea 0x98(%rbx),%r9
    call hvt_subject_wheel_114_b
    test %al,%al
    jz .L115_wheel_native
    hvt_restore_115
    mov 0x50(%rsp),%edi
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
