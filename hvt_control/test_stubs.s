.text
.globl exercise_stub
exercise_stub:
 push %rbp
 push %rbx
 push %rsi
 push %rdi
 push %r12
 push %r13
 push %r14
 push %r15
 sub $40,%rsp
 mov %rdx,%r12
 mov %rcx,%rbx
 mov %rcx,%rsi
 mov %rcx,%rdi
 mov %rcx,%r13
 mov %rcx,%r14
 mov %rcx,%r15
 mov %rcx,%rbp
 mov %rcx,%r9
 mov %rcx,%rdx
 call *%r12
 add $40,%rsp
 pop %r15
 pop %r14
 pop %r13
 pop %r12
 pop %rdi
 pop %rsi
 pop %rbx
 pop %rbp
 ret
# Exercise the real 116 late path-init bridge with caller R13D nonzero.
# Native live registers: RBX=human, RAX=template, RCX=editor.
.globl exercise_constructor_115
exercise_constructor_115:
 push %rbx
 push %r13
 sub $40,%rsp
 mov %rcx,%rbx
 mov %rcx,%rdx
 mov 0x20(%rbx),%rax
 mov $0x12345678,%r13d
 mov $0x23456789,%ecx
 call hvt_stub_115_constructor
 add $40,%rsp
 pop %r13
 pop %rbx
 ret
.globl hvt_test_resume_constructor_115
hvt_test_resume_constructor_115:
 pushfq
 pop %r8
 cmp %rdx,%rbx
 jne 1f
 cmp 0x20(%rbx),%rax
 jne 1f
 cmp $0x23456789,%rcx
 jne 1f
 cmp $0x12345678,%r13d
 jne 1f
 mov %r8,%rax
 ret
1:
 xor %eax,%eax
 ret
.globl hvt_test_resume_ecx
hvt_test_resume_ecx:
 mov %ecx,%eax
 ret
.globl hvt_test_resume_esi
hvt_test_resume_esi:
 mov %esi,%eax
 ret
.globl hvt_test_resume
hvt_test_resume:
 pushfq
 pop %rax
 ret
.globl hvt_test_resume_r8d
hvt_test_resume_r8d:
 mov %r8d,%eax
 ret
