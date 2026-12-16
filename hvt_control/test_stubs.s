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
# Exercise the real 115 late path-init bridge with caller R13D nonzero.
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

# Execute the actual modern stub with RAX=human and RCX=template.
# R14 is deliberately zero so the old bridge cannot accidentally pass.
# Return the exact comparison flags, or zero on GPR/XMM corruption.
.globl exercise_hostage_drag_113
exercise_hostage_drag_113:
 push %r14
 sub $32,%rsp
 xor %r14d,%r14d
 mov %rcx,%rax
 mov %rdx,%rcx
 mov $0x12345678,%r10d
 mov $0x23456789,%r11d
 movd %r10d,%xmm5
 call hvt_stub_113_30
 add $32,%rsp
 pop %r14
 ret
.globl hvt_test_resume_113_30
hvt_test_resume_113_30:
 pushfq
 pop %rdx
 cmp $0x12345678,%r10d
 jne 1f
 cmp $0x23456789,%r11d
 jne 1f
 movd %xmm5,%r11d
 cmp $0x12345678,%r11d
 jne 1f
 cmp 0x20(%rax),%rcx
 jne 1f
 mov %rdx,%rax
 ret
1:
 xor %eax,%eax
 ret

# Synthetic native return address for the outlined predicate bridge.
.globl exercise_playable_113
exercise_playable_113:
 push %rdx
 jmp hvt_stub_113_playable
.globl hvt_test_resume_playable_113
hvt_test_resume_playable_113:
 lea 8(%rsp),%rsp
 jmp hvt_test_resume
.globl exercise_duplicate_113
exercise_duplicate_113:
 push %r13
 sub $32,%rsp
 mov %rcx,%rax
 mov %rdx,%r13
 call hvt_stub_113_27
 add $32,%rsp
 pop %r13
 ret
.globl hvt_test_resume_eax
hvt_test_resume_eax:
 ret
# RDI human, BL=0 (native rescue-zone comparison).
.globl exercise_rescue_113
exercise_rescue_113:
 push %rbx
 push %rdi
 sub $40,%rsp
 mov %rcx,%rdi
 xor %ebx,%ebx
 call hvt_stub_113_8
 add $40,%rsp
 pop %rdi
 pop %rbx
 ret

.globl hvt_test_resume_r14d
hvt_test_resume_r14d:
 mov %r14d,%eax
 ret
# r13=subject, native menu loads type into r14d.
# existing exercise_stub sets both r13 and r14, so use this resume.
.globl exercise_closest_target_113
exercise_closest_target_113:
 push %r12
 push %r14
 sub $40,%rsp
 xor %r12d,%r12d
 mov %rcx,%r14
 call hvt_stub_113_5
 add $40,%rsp
 pop %r14
 pop %r12
 ret
# Report the exact branch of the inline VIP trigger: fallback R8 value or
# sentinel returned by the skip continuation.
.globl exercise_vip_113
exercise_vip_113:
 push %r14
 sub $32,%rsp
 mov %rcx,%r14
 call hvt_stub_113_26
 add $32,%rsp
 pop %r14
 ret
.globl hvt_test_resume_vip_113
hvt_test_resume_vip_113:
 mov %r8,%rax
 ret
.globl hvt_test_skip_vip_113
hvt_test_skip_vip_113:
 mov $-1,%rax
 ret
# Native path completion at 0x2d68d1: original saved RDI is at RSP+0x6050.
.globl exercise_handoff_113
exercise_handoff_113:
 push %rbp
 push %rsi
 push %rdi
 push %r15
 mov %rcx,%rdi
 add $0x148,%rdi
 mov %edx,%esi
 mov %r8d,%r15d
 mov %r9d,%ebp
 # Allocate on an already committed large stack via the C fixture's frame,
 # but touch every page while descending to keep the Windows guard valid.
 sub $0x1000,%rsp
 testb $0,(%rsp)
 sub $0x1000,%rsp
 testb $0,(%rsp)
 sub $0x1000,%rsp
 testb $0,(%rsp)
 sub $0x1000,%rsp
 testb $0,(%rsp)
 sub $0x1000,%rsp
 testb $0,(%rsp)
 sub $0x1000,%rsp
 testb $0,(%rsp)
 sub $0x68,%rsp
 movq $0x1234,0x6048(%rsp)
 call hvt_stub_113_29
 mov %rdi,%rax
 add $0x6068,%rsp
 pop %r15
 pop %rdi
 pop %rsi
 pop %rbp
 ret
.globl hvt_test_resume_handoff_113
hvt_test_resume_handoff_113:
 ret

.globl hvt_test_resume_r8d_113
hvt_test_resume_r8d_113:
 mov %r8d,%eax
 ret
.globl hvt_test_resume_follow_skip_113
hvt_test_resume_follow_skip_113:
 mov $-1,%eax
 ret
.globl exercise_path_entry_113
exercise_path_entry_113:
 push %rbx
 push %r12
 sub $40,%rsp
 call hvt_stub_113_14
 add $40,%rsp
 pop %r12
 pop %rbx
 ret
.globl hvt_test_resume_path_entry_113
hvt_test_resume_path_entry_113:
 xor %eax,%eax
 cmp %rcx,%rbx
 jne 1f
 cmp %rdx,%r12
 jne 1f
 mov $1,%eax
1:
 ret

# Recreate the live locals at the modern native wheel gate. 32 button slots,
# subject, context, count, and original R11 load all occupy distinct locations.
.globl exercise_wheel_113
exercise_wheel_113:
 push %rbp
 push %rdi
 sub $0x508,%rsp
 lea 0x80(%rsp),%rbp
 mov %rcx,-0x20(%rbp)
 movq $1,0x38(%rsp)
 mov %edx,0x40(%rsp)
 mov %edx,%edi
 movq $0x1234,0x358(%rbp)
 movq $0,0x60(%rbp)
 movq $0,0x68(%rbp)
 call hvt_stub_113_28
 add $0x508,%rsp
 pop %rdi
 pop %rbp
 ret
.globl hvt_test_resume_wheel_113
hvt_test_resume_wheel_113:
 mov %r11,%rax
 ret
.globl hvt_test_done_wheel_113
hvt_test_done_wheel_113:
 xor %eax,%eax
 cmp 0x48(%rsp),%edi
 jne 1f
 cmpq $8,0x60(%rbp)
 jne 1f
 cmpq $9,0x68(%rbp)
 jne 1f
 mov %edi,%eax
1:
 ret

.globl exercise_playable_114_b
exercise_playable_114_b:
 push %rdx
 jmp hvt_stub_114_b_playable
.globl exercise_r15_114_b
exercise_r15_114_b:
 push %r15
 push %r14
 sub $40,%rsp
 mov %rcx,%r15
 xor %r14d,%r14d
 call *%rdx
 add $40,%rsp
 pop %r14
 pop %r15
 ret
.globl exercise_r14_114_b
exercise_r14_114_b:
 push %r14
 sub $32,%rsp
 mov %rcx,%r14
 call *%rdx
 add $32,%rsp
 pop %r14
 ret
.globl exercise_rescue_114_b
exercise_rescue_114_b:
 push %rbx
 push %rsi
 push %r13
 push %rbp
 sub $40,%rsp
 mov %rcx,%rbx
 mov %rcx,%rsi
 mov %r8d,%r13d
 mov %r8d,%ebp
 mov %r8d,%ecx
 call *%rdx
 add $40,%rsp
 pop %rbp
 pop %r13
 pop %rsi
 pop %rbx
 ret
.globl exercise_duplicate_114_b
exercise_duplicate_114_b:
 push %r14
 sub $32,%rsp
 mov %rdx,%r14
 mov %rcx,%rdx
 xor %eax,%eax
 call hvt_stub_114_b_duplicate
 add $32,%rsp
 pop %r14
 ret

.globl hvt_test_resume_r13d
hvt_test_resume_r13d:
 mov %r13d,%eax
 ret
.globl exercise_menu_cuffed_114_b
exercise_menu_cuffed_114_b:
 push %rbx
 push %rdi
 sub $40,%rsp
 mov %rcx,%rbx
 xor %edi,%edi
 call hvt_stub_114_b_menu_cuffed
 add $40,%rsp
 pop %rdi
 pop %rbx
 ret
.globl exercise_vip_114_b
exercise_vip_114_b:
 push %rsi
 sub $32,%rsp
 mov %rcx,%rsi
 lea .Lvip_b_resume(%rip),%rax
 mov %rax,hvt_return_114_b_vip(%rip)
 jmp hvt_stub_114_b_vip
.Lvip_b_resume:
 add $32,%rsp
 pop %rsi
 ret
.globl exercise_wheel_114_b
exercise_wheel_114_b:
 push %rbp
 push %rsi
 push %r13
 sub $0x300,%rsp
 lea 0x100(%rsp),%rbp
 mov %rcx,%r13
 mov $1,%esi
 mov %edx,0x60(%rsp)
 movq $0x4567,0x200(%rsp)
 lea .Lwheel_b_native(%rip),%rax
 mov %rax,hvt_return_114_b_wheel(%rip)
 lea .Lwheel_b_done(%rip),%rax
 mov %rax,hvt_wheel_done_114_b(%rip)
 jmp hvt_stub_114_b_wheel
.Lwheel_b_done:
 mov 0x60(%rsp),%eax
.Lwheel_b_native:
 cmpq $0x4567,0x200(%rsp)
 je .Lwheel_b_return
 xor %eax,%eax
.Lwheel_b_return:
 add $0x300,%rsp
 pop %r13
 pop %rsi
 pop %rbp
 ret
.globl exercise_handoff_114_b
exercise_handoff_114_b:
 push %rbp
 push %rsi
 push %r15
 mov %rcx,%rsi
 mov %edx,%ebp
 mov %r8d,%r15d
 sub $0x1000,%rsp
 testb $0,(%rsp)
 sub $0x1000,%rsp
 testb $0,(%rsp)
 sub $0x1000,%rsp
 testb $0,(%rsp)
 sub $0x1000,%rsp
 testb $0,(%rsp)
 sub $0x1000,%rsp
 testb $0,(%rsp)
 sub $0x1000,%rsp
 testb $0,(%rsp)
 sub $0x70,%rsp
 movq $0x1234,0x6050(%rsp)
 lea .Lhandoff_b_resume(%rip),%rax
 mov %rax,hvt_return_114_b_path_done(%rip)
 jmp hvt_stub_114_b_path_done
.Lhandoff_b_resume:
 mov %rsi,%rax
 add $0x6070,%rsp
 pop %r15
 pop %rsi
 pop %rbp
 ret
