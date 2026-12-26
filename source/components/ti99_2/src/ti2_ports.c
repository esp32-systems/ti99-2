// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ti2_ports.c
//      Purpose :   The TI-99/2's I/O chip, the CF40051, as CRU bits
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//                      Read                            Written
//          E000-E00A   The keys, 8 of them, E000-E00E  The 6 rows of keys : 0 is the one that is wanted
//          E00E                                        1 is the picture, 0 is a white screen, and the CPU is never stopped
//          E800-E80C   The Hexbus : ti2_bus.c          The same
//          E80E        The tape                        The same
//
//      The first row's line chooses the ROM at 4000 too. Only these lines are looked at, so they are all there again up to E7FE and
//      EFFE.
//

#include "ti2_module.h"

#define ROWS            (6)
#define BIT_VIDEO       (7)
#define BIT_TAPE        (7)

static uint8_t rows = 0;

void PRTReset(void) { rows = 0;MEMSetBank(0);VIDEnable(false); }

bool KEEPINRAM(PRTIn)(int bit) {                                                    // The CRU address / 2
    const int n = bit & 7;
    if ((bit & 0x7C00) == 0x7000) {
        for (int r = 0;r < ROWS;r++) if (!(rows & (1 << r)) && (KEYRead(r) & (1 << n))) return false;
        return true;
    }
    if ((bit & 0x7C00) != 0x7400) return false;
    return (n == BIT_TAPE) ? TAPRead(MCHNow()) : BUSIn(n);
}

void KEEPINRAM(PRTOut)(int bit,bool value) {
    const int n = bit & 7;
    if ((bit & 0x7C00) == 0x7000) {
        if (n == BIT_VIDEO) VIDEnable(value);
        if (n >= ROWS) return;
        rows = value ? rows | (1 << n) : rows & ~(1 << n);
        if (n == 0) MEMSetBank(value);
    }
    if ((bit & 0x7C00) == 0x7400) { if (n == BIT_TAPE) TAPWrite(value,MCHNow()); else BUSOut(n,value); }
}
