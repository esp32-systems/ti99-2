// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ti2_cartridge.c
//      Purpose :   A ROM cartridge for the TI-99/2
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A file of what is in its ROM, from 6000, and no more than 32K. No real ones are known to have been kept. The console looks at
//      6000, 8000, A000 and C000 for a header like the TI-99/2's, >AA first, which it uses for a cartridge's devices.
//

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "ti2_module.h"
#include "storage_module.h"

#define MOST            (0x8000)
#define PAGE            (256)

static uint8_t *rom = NULL;
static int romSize = 0;
static char where[MCH_NAME_SIZE] = "";

const char *CRTWhere(void) { return where; }
const uint8_t *CRTData(int *size) { *size = romSize;return rom; }

static void _Remove(void) { free(rom);rom = NULL;romSize = 0;where[0] = '\0'; }

/**
 * @brief      It is in from the next reset, which the caller does.
 */
bool CRTInsertData(const char *name,const uint8_t *data,int size) {
    if (size <= 0 || size > MOST) return false;
    uint8_t *copy = malloc((size + PAGE - 1) / PAGE * PAGE);
    if (copy == NULL) return false;                                                 // The last one stays.
    memset(copy,0xFF,(size + PAGE - 1) / PAGE * PAGE);memcpy(copy,data,size);
    _Remove();
    rom = copy;romSize = (size + PAGE - 1) / PAGE * PAGE;
    snprintf(where,sizeof(where),"%s",name);
    return true;
}

bool CRTInsert(const char *name) {
    char path[MCH_NAME_SIZE];
    snprintf(path,sizeof(path),"%s",name);                                          // (It may be where the last one was.)
    if (path[0] == '\0') { _Remove();return true; }
    const int32_t h = STGIsAvailable() ? FSOpenMode(path,FSMODE_READ) : -1;
    if (h < 0) return false;
    uint8_t *data = malloc(MOST + 1);
    const int size = (data == NULL) ? 0 : FSRead(h,data,MOST + 1);
    FSClose(h);
    const bool ok = CRTInsertData(path,data,size);
    free(data);
    return ok;
}
