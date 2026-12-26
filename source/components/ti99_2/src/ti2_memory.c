// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ti2_memory.c
//      Purpose :   The TI-99/2's memory, and the CPU's way to it
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//          0000    16K of ROM. The characters' shapes are at 1C00
//          4000    8K of ROM, one of two
//          6000    The cartridge port : a cartridge's ROM from here up, and the RAM cradle's 32K, under it
//          E000    4K of RAM. The picture is at EC00
//          F000    252 bytes of RAM on the CPU, which only it can see. The rest is empty up to its other 6 bytes, at FFFA
//
//      The CF40052's bit map is 6K from E000, so that chip comes here with RAM at F000 too. That is our own idea : no TI-99/2 is
//      known to have had it. The CPU still sees its own 252 bytes there.
//
//      Everything off the CPU is a byte wide, and each byte waits for one clock. The CPU is compiled in here, so that its memory is
//      as quick as it can be.
//

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "ti2_module.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

#define PAGES           (256)                                                       // Of 256 bytes
#define EMPTY           (0xFF)                                                      // What is read where there is nothing

static uint8_t *readPage[PAGES],*writePage[PAGES];
static uint8_t *rom,*ram;                                                           // 16K and the two of 8K ; 64K, of which some is used
static uint8_t *nothing,*nowhere;                                                   // What is read where there is nothing, and where writes are lost
static int bankNow = 0;

static void *_Allocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    void *p = heap_caps_calloc(1,size,MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
    return (p != NULL) ? p : heap_caps_calloc(1,size,MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
    #endif
}

static void _SetPages(int first,int last,const uint8_t *read,uint8_t *write) {
    for (int p = first;p <= last;p++) {
        readPage[p] = (read != NULL) ? (uint8_t *)read + (p - first) * 256 : nothing;
        writePage[p] = (write != NULL) ? write + (p - first) * 256 : nowhere;
    }
}

bool MEMInitialise(void) {
    rom = _Allocate(0x8000);ram = _Allocate(0x10000);nothing = _Allocate(0x200);
    if (rom == NULL || ram == NULL || nothing == NULL) return false;
    nowhere = nothing + 0x100;
    memset(nothing,EMPTY,0x100);
    MEMReset(true,false);
    return true;
}

void KEEPINRAM(MEMSetBank)(int bank) {
    if (bank == bankNow) return;
    bankNow = bank;
    for (int p = 0x40;p < 0x60;p++) readPage[p] = rom + 0x4000 + bank * MCH_ROM_SIZE + (p - 0x40) * 256;
}

/**
 * @brief      Turned off and on. Real RAM has anything in it then.
 */
void MEMReset(bool has32K,bool hasBitMap) {
    const uint8_t *from[4] = { machineROMs.low,machineROMs.high,machineROMs.bank[0],machineROMs.bank[1] };
    for (int i = 0;i < 4;i++) if (from[i] != NULL) memcpy(rom + i * MCH_ROM_SIZE,from[i],MCH_ROM_SIZE);
    memset(ram,0,0x10000);memset(tms9995.ram,0,sizeof(tms9995.ram));
    _SetPages(0x00,0xFF,NULL,NULL);
    _SetPages(0x00,0x3F,rom,NULL);
    bankNow = -1;MEMSetBank(0);
    if (has32K) _SetPages(0x60,0xDF,ram + 0x6000,ram + 0x6000);
    int size;
    const uint8_t *cartridge = CRTData(&size);
    if (cartridge != NULL) _SetPages(0x60,0x5F + size / 256,cartridge,NULL);
    _SetPages(0xE0,0xEF,ram + 0xE000,ram + 0xE000);
    if (hasBitMap) _SetPages(0xF0,0xFF,ram + 0xF000,ram + 0xF000);
}

// *******************************************************************************************
//
//                                          The CPU
//
// *******************************************************************************************

#define CPU_READ(a)         (readPage[(uint16_t)(a) >> 8][(a) & 0xFF])
#define CPU_WRITE(a,d)      { writePage[(uint16_t)(a) >> 8][(a) & 0xFF] = (d); }
#define CPU_READ_WORD(a)    __builtin_bswap16(*(const uint16_t *)(readPage[(uint16_t)(a) >> 8] + ((a) & 0xFF)))
#define CPU_WRITE_WORD(a,d) { *(uint16_t *)(writePage[(uint16_t)(a) >> 8] + ((a) & 0xFF)) = __builtin_bswap16(d); }
#define CPU_CRU_IN(b)       PRTIn(b)
#define CPU_CRU_OUT(b,v)    PRTOut(b,v)
#define CPUExecute          _CPUExecute
static int _CPUExecute(int cycles);
#include "cpu_execute.h"
#undef CPUExecute

const uint8_t *KEEPINRAM(MEMVideo)(uint16_t a) { return readPage[a >> 8] + (a & 0xFF); }

uint8_t MCHPeek(uint16_t a) {
    if ((a & 0xFFFE) == DECREMENTER) return _GetDecrementer() >> ((a & 1) ? 0 : 8);
    return ON_CHIP(a) ? tms9995.ram[a & 0xFF] : readPage[a >> 8][a & 0xFF];
}

void MCHPoke(uint16_t a,uint8_t data) { if (ON_CHIP(a)) tms9995.ram[a & 0xFF] = data; else writePage[a >> 8][a & 0xFF] = data; }

#ifdef CPU_DEBUGGER
static void _Run(uint64_t until) { if (tms9995.totalCycles < until) _CPUExecute(until - tms9995.totalCycles); }
static void _Step(void) { _CPUExecute(1); }

static void _DebugInfo(int item,const char **name,char *value) {
    static const char *names[6] = { "BNK","VID","DEC","LIN","FRM","CTL" };
    const int numbers[6] = { bankNow,VIDIsOn(),_GetDecrementer(),MCHLineNow(),(int)MCHFrames(),MCHPeek(0xEF00) };
    *name = names[item];
    sprintf(value,"%04X",numbers[item] & 0xFFFF);
}

int CPUExecute(int cycles) {
    const uint64_t start = tms9995.totalCycles;
    DBGExecute(start + cycles);
    return tms9995.totalCycles - start;
}
void MEMSetDebugger(void) {
    static const DBGMACHINE machine = { MCHPeek,_Run,_Step,MCHReset,_DebugInfo };
    DBGSetMachine(&machine);
}
#else
int KEEPINRAM(CPUExecute)(int cycles) { return _CPUExecute(cycles); }
void MEMSetDebugger(void) { }
#endif
