.section .text.helper_a,"ax",@progbits
.globl helper_a
.type helper_a,@function
helper_a:
  addi a0,a0,1
  ret
.section .text.helper_b,"ax",@progbits
.globl helper_b
.type helper_b,@function
helper_b:
  tail unresolved_alloc
.section .research_debug,"",@progbits
.word unresolved_metadata
