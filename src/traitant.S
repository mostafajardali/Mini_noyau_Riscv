.section .text
.globl mon_traitant 
.align 2

mon_traitant :
    # sauvegarder t0-t6 et a0-a7
    addi sp, sp, -17*8

    sd t0,  0*8(sp)
    sd t1,  1*8(sp)
    sd t2,  2*8(sp)
    sd t3,  3*8(sp)
    sd t4,  4*8(sp)
    sd t5,  5*8(sp)
    sd t6,  6*8(sp)

    sd a0,  7*8(sp)
    sd a1,  8*8(sp)
    sd a2,  9*8(sp)
    sd a3, 10*8(sp) 
    sd a4, 11*8(sp)
    sd a5, 12*8(sp)
    sd a6, 13*8(sp)
    sd a7, 14*8(sp)
    sd ra, 15*8(sp)
    csrr a0, mcause
    csrr a1, mie
    csrr a2, mip
    jal trap_handler

 
    ld t0,  0*8(sp)
    ld t1,  1*8(sp)
    ld t2,  2*8(sp)
    ld t3,  3*8(sp)
    ld t4,  4*8(sp)
    ld t5,  5*8(sp)
    ld t6,  6*8(sp)

    ld a0,  7*8(sp)
    ld a1,  8*8(sp)
    ld a2,  9*8(sp)
    ld a3, 10*8(sp)
    ld a4, 11*8(sp)
    ld a5, 12*8(sp)
    ld a6, 13*8(sp)
    ld a7, 14*8(sp)
    ld ra,15*8(sp)
    addi sp, sp, 17*8
    mret