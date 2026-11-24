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
