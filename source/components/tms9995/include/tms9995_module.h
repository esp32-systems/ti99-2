// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      tms9995_module.h
//      Purpose :   Texas Instruments TMS9995 CPU emulation, interface.
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      From the TMS9995 Data Manual. This one has its 256 bytes of RAM, F000-F0FB and FFFC-FFFF, and the
//      decrementer at FFFA : the TI-99/8's has neither. Its interrupt is level 3. See
//      documents/components/tms9995.md
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>

#include <common_module.h>

//
//      Status register bits. TI numbers bits from the left : ST0 is $8000.
//
#define ST_LGT      (0x8000)                                                        // ST0 Logical greater than
#define ST_AGT      (0x4000)                                                        // ST1 Arithmetic greater than
#define ST_EQ       (0x2000)                                                        // ST2 Equal
#define ST_C        (0x1000)                                                        // ST3 Carry
#define ST_OV       (0x0800)                                                        // ST4 Overflow
#define ST_OP       (0x0400)                                                        // ST5 Odd parity
#define ST_X        (0x0200)                                                        // ST6 XOP
#define ST_OVEN     (0x0020)                                                        // ST10 Overflow interrupt enable
#define ST_MASK     (0x000F)                                                        // ST12-15 Interrupt mask

//
//      The CPU's state. The emulator works on it directly : the application's memory and CRU
//      macros may read it, and add wait states (waitCycles).
//
typedef struct _TMS9995State {
    uint16_t pc,wp,st;                                                              // Program counter, workspace pointer, status
    bool idle;                                                                      // Waiting after IDLE, for an interrupt.
    volatile bool int1,int4,nmi;                                                    // The input lines (true : asserted).
    bool int1Latch,int3Latch,int4Latch;                                                      // The request latches (set on assertion).
    bool nmiTaken;                                                                  // NMI taken : not again until it goes off.
    bool midFlag;                                                                   // CRU $1FDA : set by an MID opcode.
    uint16_t flags;                                                                 // The flag register, CRU $1EE0-$1EFE.
    bool autoWait;                                                                  // Automatic first wait state : one wait
                                                                                    // state on every memory byte access.
    uint32_t waitCycles;                                                            // Extra wait states, added by the machine
                                                                                    // during an instruction (READY low).
    uint32_t accesses;                                                              // Memory byte accesses (for autoWait).
    uint64_t totalCycles;                                                           // CLKOUT cycles run, ever.
    uint8_t ram[256];                                                               // On the chip : by the low byte of the address.
    uint16_t decrementerStart,decrementer;                                          // What was put in it, and what it had when it stopped
    uint32_t decrementerRate;                                                       // Cycles for each count : 4, unless the CPU runs faster
    uint64_t decrementerNext;                                                       // When it gets to 0, or DEC_STOPPED
} TMS9995STATE;

#define DEC_STOPPED     (UINT64_MAX)
#define DEC_RATE        (4)

extern TMS9995STATE tms9995;

#define CPU_PC              (tms9995.pc)                                            // The program counter.

void CPUSetInt1(bool asserted);                                                     // The INT1 line (level).
void CPUSetInt4(bool asserted);                                                     // The INT4 line (level).
void CPUSetNMI(bool asserted);                                                      // The NMI line (level).
void CPUSetRate(int times);                                                         // It runs this much faster, and the decrementer doesn't

//
//      These are in cpu_execute.h, which one C file of the application includes after
//      defining the memory and CRU macros.
//
void CPUReset(void);                                                                // Reset : the level 0 context switch.
int CPUExecute(int cycles);                                                         // Run at least that many CLKOUT cycles,
                                                                                    // returns the number run.
uint16_t CPUReadWord(uint16_t address);                                             // Memory, as the CPU reads it (side
void CPUWriteWord(uint16_t address,uint16_t data);                                  // effects and all).
