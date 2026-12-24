/* Original non-executable research fixtures. */
.macro begin name
.section .research.\name,"ax",@progbits
.globl \name
.type \name,@function
\name:
.endm
.macro finish name
.size \name, .-\name
.endm
.option push
.option norvc
begin reg_call
jalr ra,0(a0)
finish reg_call
begin reg_tail
jalr zero,0(a0)
finish reg_tail
begin ordinary_return
jalr zero,0(ra)
finish ordinary_return
begin offset_return
jalr zero,4(ra)
finish offset_return
begin direct_call
call external_provider
finish direct_call
begin direct_tail
tail external_provider
finish direct_tail
begin unbound_pair
auipc ra,0
jalr ra,0(ra)
finish unbound_pair
begin local_jump
jal zero, 1f
1: nop
finish local_jump
begin ordinary_alu
addi a0,a0,3
finish ordinary_alu
.option pop
.option push
.option rvc
begin compressed_call
c.jalr a0
finish compressed_call
begin compressed_tail
c.jr a0
finish compressed_tail
begin compressed_return
c.jr ra
finish compressed_return
begin compressed_break
c.ebreak
finish compressed_break
begin compressed_move
c.mv a0,a1
finish compressed_move
begin compressed_add
c.add a0,a1
finish compressed_add
.option pop
