/* Stock head notifications still own display wake and callback dispatch. */
.syntax unified
.thumb
.fpu fpv5-sp-d16
.section .text.ce_head_notify_entry,"ax",%progbits
.global ce_head_notify_entry
.type ce_head_notify_entry,%function
.thumb_func
ce_head_notify_entry:
    push.w {r0-r3,r12,lr}
    mrs r3,apsr
    vmrs r12,fpscr
    push.w {r3,r12}
    vpush {s0-s15}
    bl ce_native_head_observe
    vpop {s0-s15}
    pop.w {r3,r12}
    vmsr fpscr,r12
    msr APSR_nzcvqg,r3
    pop.w {r0-r3,r12,lr}
    push.w {r4,r5,r6,r7,r8,sb,lr}
    b.w ce_stock_head_notify_resume
.size ce_head_notify_entry,.-ce_head_notify_entry
