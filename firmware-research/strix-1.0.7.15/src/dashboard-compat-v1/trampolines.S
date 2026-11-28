/* Matched against the stock AP before generating this source. */
.syntax unified
.cpu cortex-m33
.thumb
.text
.macro original name, resume
.global \name
.type \name,%function
.thumb_func
\name:
 push.w {r4-r8,lr}
 b.w \resume
.endm
original tdc_stock_source,tdc_resume_source
original tdc_stock_message,tdc_resume_message

.global tdc107_query_widgets
.type tdc107_query_widgets,%function
.thumb_func
tdc107_query_widgets:
 push {r4,lr}
 bl tdc_stock_basic_config
 mov r1,r4
 bl tdc107_augment_query
 pop {r4,pc}
