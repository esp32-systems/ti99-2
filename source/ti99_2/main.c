// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   TI-99/2 emulator
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Options, on the PC :
//
//          -cartridge <file>   A cartridge's ROM, on the storage : .bin
//          -load <file>        A cartridge or a tape (.wav), but from the PC
//          -disk1 <file>       A disk (.dsk) or a directory on the storage. And -disk2 to -disk4
//          -tape <file>        A tape (.wav) on the storage
//          -boot <n>           Go past the title, and choose n from the list : 1 is BASIC
//          -no32k              Without the 32K of memory
//          -bitmap             With TI's CF40052, a video chip with a bit map
//          -slow               Tapes take as long as real ones
//          -turbo              The CPU as fast as it will go
//          -speed <n>          Run at n times the speed, 1-16 ; 0 is flat out
//          -frames <n>         Run for n frames, then close
//          -screenshot <file>  Save the display (a PPM file on the PC) when it closes
//          -text               Print what is written on the screen when it closes
//          -dump <file>        Save the memory, 64K, when it closes
//          -debug              Start stopped, in the debugger (Scroll Lock)
//          -type <text>        Type this once it has started. \\n is ENTER, \\p waits a second, \\fX is FCTN X and \\cX CTRL X
//

#include "ti99_2.h"
#include "ti2_module.h"
#include "control_module.h"
#include "network_module.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#define FLAT_OUT_US     (14000)
#define REPORT_FRAMES   (500)
#define MOST_LOADED     (64 * 1024 * 1024)

static int speed = -1;
static uint32_t framesWanted = 0;
static char boot = 0;
static const char *pictureFile = NULL,*dumpFile = NULL;
static const char *typeText = NULL,*loadFile = NULL;
static bool isTextWanted = false;

static void _Options(void) {
    for (int i = 0;i < COMArgumentCount();i++) {
        const char *option = COMArgument(i),*value = COMArgument(i + 1);
        #ifdef CPU_DEBUGGER
        if (strcmp(option,"-debug") == 0) DBGStartStopped();
        #endif
        if (strcmp(option,"-turbo") == 0) MCHSetTurbo(true);
        if (strcmp(option,"-no32k") == 0) MCHSetRAM(false);
        if (strcmp(option,"-slow") == 0) TAPSetFast(false);
        if (strcmp(option,"-bitmap") == 0) VIDSetChip(CHIP_BITMAP);
        if (strcmp(option,"-text") == 0) isTextWanted = true;
        if (value == NULL) continue;
        if (strcmp(option,"-boot") == 0) boot = value[0];
        if (strcmp(option,"-speed") == 0) speed = atoi(value);
        if (strcmp(option,"-frames") == 0) framesWanted = atoi(value);
        if (strcmp(option,"-screenshot") == 0) pictureFile = value;
        if (strcmp(option,"-dump") == 0) dumpFile = value;
        if (strcmp(option,"-type") == 0) typeText = value;
        if (strcmp(option,"-load") == 0) loadFile = value;
        if (strcmp(option,"-cartridge") == 0 && !CRTInsert(value)) LOG("%s can't be used as a cartridge",value);
        if (strncmp(option,"-disk",5) == 0 && option[5] >= '1' && option[5] <= '0' + DRIVES && option[6] == '\0' &&
            !DRVInsert(option[5] - '0',value)) LOG("%s can't be used as a disk",value);
        if (strcmp(option,"-tape") == 0 && !TAPInsert(value)) LOG("%s can't be used as a tape",value);
    }
}

/**
 * @brief      -load : a cartridge or a tape, from the PC.
 */
static bool _Load(void) {
    FILE *f = fopen(loadFile,"rb");
    uint8_t *data = (f == NULL) ? NULL : malloc(MOST_LOADED);
    const int size = (data == NULL) ? 0 : (int)fread(data,1,MOST_LOADED,f);
    if (f != NULL) fclose(f);
    if (size == 0) { free(data);LOG("%s can't be loaded",loadFile);return false; }
    const char *name = strrchr(loadFile,'/');
    char where[FS_MAXFILENAMESIZE+1];
    snprintf(where,sizeof(where),"/%s",(name == NULL) ? loadFile : name + 1);
    const char *type = strrchr(where,'.');
    const bool ok = (type != NULL && strcasecmp(type,".wav") == 0) ? TAPInsertData(where,data,size) :
                    CRTInsertData(where,data,size);
    free(data);
    if (ok) MCHReset();
    return ok;
}

static bool _SavePicture(void) {
    FILE *f = fopen(pictureFile,"wb");
    if (f == NULL) { LOG("Can't write %s",pictureFile);return false; }
    VIDRedraw();MCHRunFrame(true);
    fprintf(f,"P6\n%d %d\n255\n",DSP_WIDTH,DSP_HEIGHT);
    const uint8_t *p = DSPGetFrameBuffer();
    for (int i = 0;i < DSP_WIDTH * DSP_HEIGHT;i++,p += 3) { fputc(p[2],f);fputc(p[1],f);fputc(p[0],f); }
    return fclose(f) == 0;
}

static bool _SaveMemory(void) {
    FILE *f = fopen(dumpFile,"wb");
    if (f == NULL) { LOG("Can't write %s",dumpFile);return false; }
    for (int a = 0;a < 0x10000;a++) fputc(MCHPeek(a),f);
    return fclose(f) == 0;
}

int MAINPROGRAM(void) {
    STGInitialise();
    DSPInitialise();
    HIDInitialise();
    NETInitialise();
    if (!MCHInitialise()) { LOG("Not enough memory");return 1; }
    if (!RMSLoad()) return 1;
    INPInitialise();
    #ifdef CPU_DEBUGGER
    DBGSetIdle(CTLUpdate);
    #endif
    SETLoad();
    _Options();
    INPRestart();
    if (loadFile != NULL && !_Load()) { LOG("%s can't be used",loadFile);return 1; }
    if (boot != 0) KEYBoot(boot);
    if (typeText != NULL) KEYType(typeText);
    if (speed >= 0) MCHSetSpeed(speed);
    LOG("TI-99/2 started");
    MCHSTATISTICS *s = MCHGetStatistics(),last = *s;
    while (COMAppRunning()) {
        const uint64_t from = COMClockMicroseconds();
        bool enough = false;
        CTLUpdate();
        if (MENUpdate()) { COMUpdate();continue; }
        INPUpdate();
        while (MCHUpdate()) {
            enough = framesWanted != 0 && s->frames >= framesWanted;
            if (s->frames % REPORT_FRAMES == 0 && framesWanted == 0) {
                LOG("%d%% busy, %d of %d drawn, %dus out of step",
                    (int)((s->busy - last.busy) * 100 / ((uint64_t)REPORT_FRAMES * MCHFrameTime())),
                    (int)(s->drawn - last.drawn),REPORT_FRAMES,s->outOfStep);
                last = *s;
            }
            if (enough || MCHGetSpeed() != 0 || COMClockMicroseconds() - from >= FLAT_OUT_US) break;
        }
        if (enough) break;
        COMUpdate();
    }
    TAPSave();DRVReset();
    if (isTextWanted) for (int row = 0;row < 24;row++) { char text[VID_COLUMNS + 1];VIDScreenText(row,text);printf("|%s|\n",text); }
    if (pictureFile != NULL && !_SavePicture()) return 1;
    if (dumpFile != NULL && !_SaveMemory()) return 1;
    return 0;
}
