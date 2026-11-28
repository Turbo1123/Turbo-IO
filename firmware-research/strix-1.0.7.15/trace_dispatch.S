/* Replays the stock callback load after observing a single 48-byte sample. */
.syntax unified
.thumb
.cpu cortex-m33
.fpu fpv5-sp-d16
.text
.global ti_raw_sample_entry
.type ti_raw_sample_entry,%function
.thumb_func
ti_raw_sample_entry:
    push.w {r0-r3,r12,lr}
    mrs r0,apsr
    vmrs r1,fpscr
    push {r0,r1}
    cmp r3,#48
    bne 1f
    vpush {s0-s15}
    movs r0,#0
    mov r1,r4
    movs r2,#56
    bl ti_rpmsg_observe
    vpop {s0-s15}
1:  pop {r0,r1}
    vmsr fpscr,r1
    msr APSR_nzcvqg,r0
    pop.w {r0-r3,r12,lr}
    ldr r2,=0x19740df8
    ldr r2,[r2]
    b.w ti_raw_resume
.size ti_raw_sample_entry,.-ti_raw_sample_entry
.ltorg
