// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ti2_machine.c
//      Purpose :   The TI-99/2's time, and its frames
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Everything is timed in the CPU's clocks, a quarter of the 10.738635MHz crystal. The video chip's dots are half of it, so a line
//      of 342 is exactly 171 clocks.
//
//      The video chip has no memory of its own. As each of the 192 lines starts it stops the CPU (its HOLD), and reads what it is to
//      draw as it draws it. The CPU goes on when it has got to the last character of the line, so a full picture leaves it less than
//      half of its time. The interrupt, level 4, is after the last line.
//
//      With turbo the CPU has several of its clocks in each of the machine's, and isn't stopped.
//

#include <stdlib.h>
#include <string.h>
#include "ti2_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define TURBO_MOST      (32)

void MEMSetDebugger(void);

static int has32K = 1;
static bool turbo = false,isStarted = false;
static int turboRate = 1,rate = 1;
static int64_t lineEnd = 0;                                                         // The machine's clocks, ever
static int64_t startMachine = 0;                                                    // What it was
static uint64_t startCPU = 0;                                                       // when the CPU's were this
static uint32_t framesOn = 0;
static int lineNow = 0;

int64_t KEEPINRAM(MCHNow)(void) {
    const uint64_t ran = tms9995.totalCycles - startCPU;
    return startMachine + ((rate == 1) ? ran : ran / rate);
}
int64_t MCHClock(void) { return lineEnd; }
int MCHLineNow(void) { return lineNow; }
uint32_t MCHFrames(void) { return framesOn; }
int MCHFrameTime(void) { return (int)((int64_t)MCH_LINES * MCH_LINE * 1000000 / MCH_CLOCK); }
int MCHGetRAM(void) { return has32K; }
void MCHSetRAM(int on) { has32K = on; }

static void _SetRate(int n) {
    const int64_t now = MCHNow();
    startMachine = now;startCPU = tms9995.totalCycles;rate = n;
    CPUSetRate(n);
}

bool MCHInitialise(void) {
    MEMSetDebugger();
    return MEMInitialise() && VIDInitialise();
}

/**
 * @brief      Turn it off and on. Its time goes on.
 */
void MCHReset(void) {
    isStarted = true;
    MEMReset(has32K,VIDGetChip() == CHIP_BITMAP);
    VIDReset();PRTReset();BUSReset();DRVReset();TAPReset();
    CPUReset();
    framesOn = 0;
    VIDRedraw();
}

void MCHSetTurbo(bool on) { turbo = on;turboRate = 1; }
bool MCHGetTurbo(void) { return turbo; }

/**
 * @brief      After a frame : change turbo's speed for what is left of the time.
 *
 * @param[in]  taken  Microseconds that the frame took
 * @param[in]  most   What it can take
 */
void MCHAdjustTurbo(int taken,int most) {
    if (!turbo || taken <= 0) return;
    int better = turboRate * most / taken;
    if (better > turboRate + 1) better = turboRate + 1;                             // Slowly up, but straight down.
    turboRate = (better < 1) ? 1 : (better > TURBO_MOST) ? TURBO_MOST : better;
}

void KEEPINRAM(MCHRunFrame)(bool draw) {
    #ifdef CPU_DEBUGGER
    DBGNewFrame();
    #endif
    if (!isStarted) return;
    const uint64_t before = tms9995.totalCycles;
    const int wanted = turbo ? turboRate : 1;
    if (wanted != rate) _SetRate(wanted);
    KEYUpdate();TAPUpdate();
    for (int line = 0;line < MCH_LINES;line++) {
        lineNow = line;
        if (line < VID_LINES) {
            const int held = VIDLine(line,draw);
            if (!turbo) tms9995.totalCycles += held;
        }
        if (line == VID_TOP + VID_ACTIVE) { VIDControl();CPUSetInt4(true);CPUSetInt4(false); }
        lineEnd += MCH_LINE;
        for (int64_t now;(now = MCHNow()) < lineEnd;) {
            CPUExecute((lineEnd - now) * rate);
            #ifdef CPU_DEBUGGER
            if (!COMAppRunning()) return;                                           // (The debugger has it stopped, and it is being closed.)
            #endif
        }
    }
    framesOn++;
    MCHGetStatistics()->cycles += tms9995.totalCycles - before;
}
