/* rvtest.S
   self checking tests for the emulator, prints one line per test and a total at the end
   test code uses a2 to a7, t0 and t2, the macros and printing use the rest */

    .equ UART, 0x40000000
    .equ TIMER, 0x40001000

/* compares t0 with the expected value, then prints the test name and ok or FAIL */
    .macro CHECK name, expected
    li t1, \expected
    li a1, 0
    bne t0, t1, skip_\@
    li a1, 1
skip_\@:
    .pushsection .rodata
str_\@:
    .asciz "\name"
    .popsection
    la a0, str_\@
    call report
    .endm

/* branch test: expected is 1 if the branch should be taken, 0 if not */
    .macro BRTEST name, op, x, y, expected
    li a2, \x
    li a3, \y
    li t0, 1
    \op a2, a3, taken_\@
    li t0, 0
taken_\@:
    CHECK \name, \expected
    .endm

    .text
    .globl main
main:
    mv s11, ra
    li s0, 0
    li s1, 0

    /* register arithmetic */
    li a2, 7
    li a3, 5
    add t0, a2, a3
    CHECK add, 12

    li a2, -1
    li a3, 1
    add t0, a2, a3
    CHECK add_wraps_around, 0

    li a2, 7
    li a3, 5
    sub t0, a2, a3
    CHECK sub, 2

    li a2, 5
    li a3, 7
    sub t0, a2, a3
    CHECK sub_negative, -2

    li a2, 1
    li a3, 4
    sll t0, a2, a3
    CHECK sll, 16

    li a2, 1
    li a3, 33
    sll t0, a2, a3
    CHECK sll_uses_low_5_bits, 2

    li a2, -1
    li a3, 1
    slt t0, a2, a3
    CHECK slt_signed, 1

    li a2, -1
    li a3, 1
    sltu t0, a2, a3
    CHECK sltu_minus1_is_big, 0

    li a2, 1
    li a3, -1
    sltu t0, a2, a3
    CHECK sltu, 1

    li a2, 0xF0F0
    li a3, 0xFF00
    xor t0, a2, a3
    CHECK xor, 0x0FF0

    li a2, 0xF0F0
    li a3, 0x0F00
    or t0, a2, a3
    CHECK or, 0xFFF0

    li a2, 0xF0F0
    li a3, 0xFF00
    and t0, a2, a3
    CHECK and, 0xF000

    li a2, 0x80000000
    li a3, 4
    srl t0, a2, a3
    CHECK srl_logical, 0x08000000

    li a2, 0x80000000
    li a3, 4
    sra t0, a2, a3
    CHECK sra_arithmetic, 0xF8000000

    /* immediates */
    li a2, 10
    addi t0, a2, -3
    CHECK addi, 7

    li a2, -5
    slti t0, a2, 3
    CHECK slti, 1

    li a2, -2
    slti t0, a2, -1
    CHECK slti_negative_imm, 1

    li a2, 5
    slti t0, a2, -1
    CHECK slti_negative_imm_false, 0

    li a2, 5
    sltiu t0, a2, -1
    CHECK sltiu_imm_sign_extended, 1

    li a2, 0xFF
    xori t0, a2, 0x0F
    CHECK xori, 0xF0

    li a2, 0
    xori t0, a2, -1
    CHECK xori_not, -1

    li a2, 0xF0
    ori t0, a2, 0x0F
    CHECK ori, 0xFF

    li a2, 0xFF
    andi t0, a2, 0x3C
    CHECK andi, 0x3C

    li a2, 3
    slli t0, a2, 4
    CHECK slli, 48

    li a2, 0x80000000
    srli t0, a2, 31
    CHECK srli, 1

    li a2, 0x80000000
    srai t0, a2, 31
    CHECK srai, -1

    /* lui and auipc */
    lui t0, 0x12345
    CHECK lui, 0x12345000

    lui t0, 0xFFFFF
    CHECK lui_high, -4096

    auipc t0, 0
    auipc t2, 0
    sub t0, t2, t0
    CHECK auipc, 4

    /* loads and stores, a4 points at a scratch spot in ram */
    li a4, 0x20000100
    li a2, 0x12345678
    sw a2, 0(a4)
    lw t0, 0(a4)
    CHECK sw_lw, 0x12345678

    lbu t0, 0(a4)
    CHECK little_endian_low_byte, 0x78

    lbu t0, 3(a4)
    CHECK little_endian_high_byte, 0x12

    li a2, 0xF0
    sb a2, 4(a4)
    lb t0, 4(a4)
    CHECK lb_sign_extends, -16

    lbu t0, 4(a4)
    CHECK lbu_zero_extends, 0xF0

    li a2, 0x8001
    sh a2, 8(a4)
    lh t0, 8(a4)
    CHECK lh_sign_extends, -32767

    lhu t0, 8(a4)
    CHECK lhu_zero_extends, 0x8001

    li a2, 0x12345678
    sw a2, 0(a4)
    li a2, 0xAB
    sb a2, 1(a4)
    lw t0, 0(a4)
    CHECK sb_keeps_other_bytes, 0x1234AB78

    li a2, 0x12345678
    sw a2, 0(a4)
    li a2, 0xBEEF
    sh a2, 2(a4)
    lw t0, 0(a4)
    CHECK sh_keeps_other_bytes, 0xBEEF5678

    addi a5, a4, 16
    li a2, 99
    sw a2, -4(a5)
    lw t0, 12(a4)
    CHECK store_negative_offset, 99

    lw t0, -4(a5)
    CHECK load_negative_offset, 99

    /* branches */
    BRTEST beq_taken, beq, 5, 5, 1
    BRTEST beq_not_taken, beq, 5, 6, 0
    BRTEST bne_taken, bne, 5, 6, 1
    BRTEST bne_not_taken, bne, 5, 5, 0
    BRTEST blt_signed_taken, blt, -1, 1, 1
    BRTEST blt_not_taken, blt, 1, -1, 0
    BRTEST bge_signed_taken, bge, 1, -1, 1
    BRTEST bge_equal_taken, bge, 3, 3, 1
    BRTEST bge_not_taken, bge, -1, 1, 0
    BRTEST bltu_taken, bltu, 1, -1, 1
    BRTEST bltu_not_taken, bltu, -1, 1, 0
    BRTEST bgeu_taken, bgeu, -1, 1, 1
    BRTEST bgeu_not_taken, bgeu, 1, -1, 0

    li t0, 0
    li a2, 5
branch_back_loop:
    addi t0, t0, 1
    addi a2, a2, -1
    bne a2, zero, branch_back_loop
    CHECK branch_backward, 5

    /* jumps */
    li t0, 0
    jal t2, jal_target
jal_skipped:
    li t0, 99
jal_target:
    addi t0, t0, 1
    CHECK jal_jumps, 1
    la t0, jal_skipped
    sub t0, t2, t0
    CHECK jal_link_register, 0

    la a2, jalr_target
    li t0, 0
    jalr t2, 0(a2)
jalr_skipped:
    li t0, 99
jalr_target:
    addi t0, t0, 1
    CHECK jalr_jumps, 1
    la t0, jalr_skipped
    sub t0, t2, t0
    CHECK jalr_link_register, 0

    la a2, jalr_target2
    addi a2, a2, 1
    li t0, 0
    jalr t2, 0(a2)
    li t0, 99
jalr_target2:
    addi t0, t0, 1
    CHECK jalr_clears_low_bit, 1

    /* x0 */
    addi zero, zero, 5
    mv t0, zero
    CHECK x0_stays_zero, 0

    li t0, 7
    j x0_jump_target
    li t0, 99
x0_jump_target:
    CHECK x0_jal_still_jumps, 7

    /* csr instructions, using mepc as a plain storage csr */
    li a2, 0x1234
    csrw mepc, a2
    csrr t0, mepc
    CHECK csrrw_write_then_read, 0x1234

    li a2, 5
    csrw mepc, a2
    li a2, 9
    csrrw t0, mepc, a2
    CHECK csrrw_returns_old_value, 5

    li a2, 0xF0
    csrw mepc, a2
    li a2, 0x0F
    csrs mepc, a2
    csrr t0, mepc
    CHECK csrrs_sets_bits, 0xFF

    li a2, 0xFF
    csrw mepc, a2
    li a2, 0x0F
    csrc mepc, a2
    csrr t0, mepc
    CHECK csrrc_clears_bits, 0xF0

    csrwi mepc, 7
    csrr t0, mepc
    CHECK csrrwi, 7

    csrsi mepc, 8
    csrr t0, mepc
    CHECK csrrsi, 15

    csrci mepc, 1
    csrr t0, mepc
    CHECK csrrci, 14

    /* mret jumps to mepc and sets MIE from MPIE */
    la a2, mret_target
    csrw mepc, a2
    li a2, 0x80
    csrw mstatus, a2
    li t0, 0
    mret
    li t0, 99
mret_target:
    addi t0, t0, 1
    CHECK mret_jumps_to_mepc, 1
    csrr t0, mstatus
    csrw mstatus, zero
    CHECK mret_restores_mie, 0x88

    /* timer registers, put mtimecmp back to max at the end so nothing fires */
    li a5, TIMER
    li a2, 0x12345678
    sw a2, 4(a5)
    lw t0, 4(a5)
    CHECK timer_compare_readback, 0x12345678
    li a2, -1
    sw a2, 4(a5)

    lw a6, 0(a5)
    lw a7, 0(a5)
    sub t0, a7, a6
    CHECK timer_counts_each_instruction, 1

    /* print the total */
    la a0, passed_msg
    call puts
    mv a0, s0
    call print_num
    la a0, of_msg
    call puts
    mv a0, s1
    call print_num
    la a0, newline_msg
    call puts

    mv ra, s11
    ret

/* called by CHECK: a0 is the test name, a1 is 1 for pass and 0 for fail */
report:
    mv s10, ra
    addi s1, s1, 1
    add s0, s0, a1
    mv t6, a1
    call puts
    la a0, ok_msg
    bnez t6, report_print
    la a0, fail_msg
report_print:
    call puts
    mv ra, s10
    ret

/* prints the string in a0 to the uart */
puts:
    li t3, UART
puts_loop:
    lbu t4, 0(a0)
    beqz t4, puts_done
    sw t4, 0(t3)
    addi a0, a0, 1
    j puts_loop
puts_done:
    ret

/* prints a number below 100 in a0, no division since rv32i has none */
print_num:
    li t3, UART
    li t4, 10
    li t5, 0
num_tens:
    blt a0, t4, num_ones
    addi a0, a0, -10
    addi t5, t5, 1
    j num_tens
num_ones:
    beqz t5, num_last
    addi t5, t5, 48
    sw t5, 0(t3)
num_last:
    addi a0, a0, 48
    sw a0, 0(t3)
    ret

    .section .rodata
ok_msg:
    .asciz " ok\n"
fail_msg:
    .asciz " FAIL\n"
passed_msg:
    .asciz "passed "
of_msg:
    .asciz " of "
newline_msg:
    .asciz "\n"