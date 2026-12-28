// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ti2_module.h
//      Purpose :   The TI-99/2, interface
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#ifndef RUNTIME
#include "sdkconfig.h"
#endif
#include <stdint.h>
#include <stdbool.h>
#include "tms9995_module.h"

#define MCH_NAME            "ti99-2"                                                // Its directories on the storage
#define MCH_MAX_SPEED       (16)
#define MCH_CLOCK           (2684659)                                               // The CPU's, a quarter of the crystal's. All times here are in it
#define MCH_LINE            (171)                                                   // A line : 342 of the video chip's dots, which are twice as fast
#define MCH_LINES           (262)
#define MCH_ROM_SIZE        (0x2000)                                                // Each of them
#define MCH_NAME_SIZE       (129)

//
//      The picture : the display has 240 lines of it, 192 with something on them.
//
#define VID_LINES           (240)
#define VID_ACTIVE          (192)
#define VID_TOP             (24)
#define VID_BORDER          (32)                                                    // Pixels, each side
#define VID_WIDTH           (256 + 2 * VID_BORDER)
#define VID_COLUMNS         (32)

typedef struct {
    uint8_t line,columns;                                                           // How many bytes are drawn. The rest is the background
    uint8_t isInkWhite,isPaperWhite,isBorderWhite;
    uint8_t dots[VID_COLUMNS];
} MCHLINE;

typedef struct {
    uint64_t cycles,busy;                                                           // The CPU's clocks, and microseconds
    uint32_t frames,drawn;
    int outOfStep;                                                                  // With the display, microseconds. -1 : not kept
} MCHSTATISTICS;

//
//      ti2_roms.c : the ones at 0000 and 2000, and the two at 4000
//
typedef struct { const uint8_t *low,*high,*bank[2]; } MACHINEROMS;
extern MACHINEROMS machineROMs;
bool RMSLoad(void);
//
//      ti2_machine.c
//
bool MCHInitialise(void);                                                           // false if there isn't enough memory
void MCHReset(void);                                                                // Turn it off, and on
void MCHSetRAM(int on);                                                             // The 32K, from the next reset
int MCHGetRAM(void);
void MCHSetTurbo(bool on);                                                          // The CPU has all the time there is
bool MCHGetTurbo(void);
void MCHAdjustTurbo(int taken,int most);                                            // After a frame, microseconds
void MCHRunFrame(bool draw);
int MCHFrameTime(void);                                                             // Microseconds
int64_t MCHClock(void);                                                             // Clocks since the start, to the last line's end
int64_t MCHNow(void);                                                               // and in the middle of a line
int MCHLineNow(void);
uint32_t MCHFrames(void);                                                           // Since it was reset
uint8_t MCHPeek(uint16_t address);                                                  // As the CPU sees it
void MCHPoke(uint16_t address,uint8_t data);
//
//      ti2_memory.c
//
bool MEMInitialise(void);
void MEMReset(bool has32K,bool hasBitMap);
void MEMSetBank(int bank);                                                          // 4000-5FFF
const uint8_t *MEMVideo(uint16_t address);                                          // As the video chip sees it, up to the end of 256 bytes
//
//      ti2_video.c : the video chip, and drawing
//
enum { CHIP_USUAL,CHIP_BITMAP,CHIPS };                                              // As it was made, or TI's CF40052
bool VIDInitialise(void);
void VIDReset(void);
void VIDSetChip(int chip);                                                          // From the next reset
int VIDGetChip(void);
void VIDEnable(bool on);
bool VIDIsOn(void);
int VIDLine(int line,bool draw);                                                    // A display line. How long the CPU is held for
void VIDControl(void);                                                              // After the last : it reads its control byte
bool VIDReady(void);                                                                // The last frame has all been drawn
void VIDFlush(void);                                                                // Wait until it has
void VIDRedraw(void);                                                               // All of the next
void VIDScreenText(int row,char *text);                                             // 33 bytes. What is written there
bool VIDShows(const char *text);
//
//      ti2_ports.c : the CRU bits
//
void PRTReset(void);
bool PRTIn(int bit);
void PRTOut(int bit,bool value);
//
//      ti2_bus.c : the Hexbus, by its lines
//
enum { BUS_DATA,BUS_HSK = 4,BUS_BAV,BUS_INHIBIT };                                  // As they are from CRU E800
void BUSReset(void);
bool BUSIn(int line);
void BUSOut(int line,bool value);
bool BUSIsBusy(void);

typedef struct {                                                                    // A message on it
    uint8_t device,command,lun;
    uint16_t record,bufferLength,dataLength;
    const uint8_t *data;
} HEXMESSAGE;
//
//      ti2_drive.c, ti2_image.c : the disk drives on it, 1-4. The files on them are TIFILES files
//
#define DRIVES              (4)
void DRVReset(void);                                                                // Close what is open
int DRVMessage(const HEXMESSAGE *m,uint8_t *reply,uint16_t *length);                // The status byte, -1 : not a drive
bool DRVInsert(int drive,const char *name);                                         // An image or a directory on the storage, or "" for none
const char *DRVWhere(int drive);
bool DRVIsImage(int drive);
bool IMGIsThere(int drive);
int IMGDisk(int drive,char *name,int *left);                                        // name : 11. How many sectors, and how many are left
uint8_t *IMGRead(int drive,const char *name,int32_t *size);
bool IMGWrite(int drive,const char *name,const uint8_t *data,int32_t size);
bool IMGDelete(int drive,const char *name);
bool IMGEntry(int drive,int n,char *name,uint8_t *header);                          // name : 11, header : 128 bytes
//
//      ti2_cartridge.c
//
bool CRTInsert(const char *name);                                                   // On the storage, or "" for none
bool CRTInsertData(const char *name,const uint8_t *data,int size);                  // Or one that has been read
const char *CRTWhere(void);
const uint8_t *CRTData(int *size);                                                  // NULL if there is none. A multiple of 256
//
//      ti2_run.c
//
bool MCHUpdate(void);                                                               // Run a frame, if it is time for one
void MCHSetSpeed(int times);                                                        // 0 is flat out
int MCHGetSpeed(void);
void MCHPause(bool on);
bool MCHIsPaused(void);
void MCHRunFrames(uint32_t frames);                                                 // Then pause
uint32_t MCHFramesLeft(void);
void MCHDrawNextFrame(void);
MCHSTATISTICS *MCHGetStatistics(void);
//
//      ti2_tape.c
//
bool TAPInsert(const char *name);                                                   // On the storage, or "" for none
bool TAPInsertData(const char *name,const uint8_t *data,int size);
bool TAPNew(char *name,int size);                                                   // Make an empty one, and put it in
const char *TAPWhere(void);
int TAPPosition(void);                                                              // Percent
void TAPRewind(void);
void TAPSetFast(int on);                                                            // Run flat out while it turns
int TAPGetFast(void);
bool TAPIsTurning(void);
bool TAPRead(int64_t now);                                                          // What is heard. This and the next make it turn
void TAPWrite(bool level,int64_t now);
void TAPReset(void);
void TAPUpdate(void);                                                               // Each frame : stops it, and saves it
void TAPSave(void);
//
//      ti2_keyboard.c
//
void KEYUpdate(void);                                                               // Once a frame
void KEYType(const char *text);                                                     // Once it has started what it is to start
void KEYBoot(char choice);                                                          // From its first two screens : a number, or 0 for none
bool KEYIsTyping(void);
uint8_t KEYRead(int row);                                                           // From CRU E000 : 1 for down
