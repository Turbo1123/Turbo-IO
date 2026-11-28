.syntax unified
.thumb
.fpu fpv5-sp-d16
.macro body name,literal,resume
.section .text.\name,"ax",%progbits
.global \name
.type \name,%function
.thumb_func
\name:
 push {r4,r5,r7,lr}
 ldr r0,=\literal
 ldr.w pc,1f
 .balign 4
1: .word \resume
.size \name,.-\name
.endm
/* Literal values are checked against the sealed stock image in build.py. */
body ti_stock_start,0x19740f94,0x1068ea5d
body ti_stock_stop,0x19740f5c,0x1068eac9
