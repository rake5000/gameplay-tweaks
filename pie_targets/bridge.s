.text
.globl pie_target_bridge
pie_target_bridge:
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
mov %rdi,%rdx
call pie_target_allowed
test %eax,%eax
jz pie_bridge_reject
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
xor %ebx,%ebx
mov 0x20(%rsi),%rax
jmp *pie_accept(%rip)
pie_bridge_reject:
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
xor %ebx,%ebx
mov 0x20(%rsi),%rax
jmp *pie_reject(%rip)

# The native default multiplier is 1. Leave it intact for pie drags.
# Action 17 is suppressive fire and retains its native distance fade.
.globl pie_brightness_bridge
pie_brightness_bridge:
maxss %xmm1,%xmm11
pushfq
cmp $17,%ebx
je pie_brightness_store
cmpb $0,pie_full_brightness(%rip)
jne pie_brightness_done
pie_brightness_store:
movss %xmm11,0x218(%rbp)
pie_brightness_done:
popfq
jmp *pie_brightness_resume(%rip)
