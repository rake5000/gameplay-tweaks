.text

# The native movement block holds the actor in rdi. Preserve live volatile
# registers around callbacks, including XMM registers used by the game's LTCG.
.macro movement_callback callback
    pushfq
    push %rax
    push %rcx
    push %rdx
    push %r8
    push %r9
    push %r10
    push %r11
    sub $128,%rsp
    movups %xmm0,32(%rsp)
    movups %xmm1,48(%rsp)
    movups %xmm2,64(%rsp)
    movups %xmm3,80(%rsp)
    movups %xmm4,96(%rsp)
    movups %xmm5,112(%rsp)
    mov %rdi,%rcx
    call \callback
    movups 32(%rsp),%xmm0
    movups 48(%rsp),%xmm1
    movups 64(%rsp),%xmm2
    movups 80(%rsp),%xmm3
    movups 96(%rsp),%xmm4
    movups 112(%rsp),%xmm5
    add $128,%rsp
    pop %r11
    pop %r10
    pop %r9
    pop %r8
    pop %rdx
    pop %rcx
    pop %rax
    popfq
.endm

.globl waypoint_movement_enter_bridge
waypoint_movement_enter_bridge:
    movement_callback waypoint_movement_enter
    andl $-129,0x1fc(%rdi)
    mov 0x1fc(%rdi),%r14d
    jmp *waypoint_movement_enter_resume(%rip)

.globl waypoint_movement_leave_bridge
waypoint_movement_leave_bridge:
    movement_callback waypoint_movement_leave
    mov waypoint_movement_constant(%rip),%rax
    movss (%rax),%xmm15
    mov 0x180(%rdi),%eax
    jmp *waypoint_movement_leave_resume(%rip)
