.syntax unified
.cpu cortex-m33
.thumb
.section .text.stock_destroy,"ax",%progbits
.global stock_destroy
.type stock_destroy,%function
.thumb_func
stock_destroy:
 push {r4-r7,lr}
 mov r4,r0
 b.w resume_destroy

.section .text.stock_vm_event,"ax",%progbits
.global stock_vm_event
.type stock_vm_event,%function
.thumb_func
stock_vm_event:
 push {r4-r7,lr}
 sub sp,#0x14
 b.w resume_vm_event

.section .text.stock_message,"ax",%progbits
.global stock_message
.type stock_message,%function
.thumb_func
stock_message:
 push {r4,r5,r7,lr}
 mov r4,r1
 b.w resume_message

.section .text.stock_dc_text,"ax",%progbits
.global stock_dc_text
.type stock_dc_text,%function
.thumb_func
stock_dc_text:
 push {r4-r7,lr}
 sub sp,#0x10c
 b.w resume_dc_text

.section .text.stream_register_shim,"ax",%progbits
.global stream_register_shim
.type stream_register_shim,%function
.thumb_func
stream_register_shim:
 str r3,[r0]
 ldr r3,=tio_hook_file
 str r3,[r0,#0x18]
 ldr r3,[r0]
 bx lr
.ltorg
