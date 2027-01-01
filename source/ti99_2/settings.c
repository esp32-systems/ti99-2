// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      settings.c
//      Purpose :   The settings, and keeping them in a file on the storage.
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The file is ti99_2.cfg : a line for each, its name and value. A line that isn't known, or a value that
//      can't be, is ignored. It is written when the menu closes, if something was changed. The command
//      line's options are used after it is read. (From the BBC emulator's settings.c.)
//

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "menu.h"
#include "input.h"
#include "ti2_module.h"
#include "display_module.h"
#include "storage_module.h"

#ifdef RUNTIME
#define DIRECTORY       "/"
#define FILE_NAME       "/ti99_2.cfg"
#else
#define DIRECTORY       "/software/ti99-2"
#define FILE_NAME       "/software/ti99-2/ti99_2.cfg"                               // The rest of the card is for other things.
#endif
#define FILE_SIZE       (2048)                                                      // The most that is read



static int _GetTurbo(void) { return MCHGetTurbo(); }
static void _SetTurbo(int n) { MCHSetTurbo(n != 0); }

static const struct {
    const char *name;
    int low,high;                                                                   // What it can be
    int (*get)(void);
    void (*set)(int value);
} settings[] = {
    { "32k",0,1,MCHGetRAM,MCHSetRAM },
    { "turbo",0,1,_GetTurbo,_SetTurbo },
    { "fasttape",0,1,TAPGetFast,TAPSetFast },
    { "videochip",0,CHIPS - 1,VIDGetChip,VIDSetChip }
};

#define SETTINGS        ((int)(sizeof(settings) / sizeof(settings[0])))

/**
 * @brief      A line that isn't a number : what is in a drive (- for nothing), the cartridge or the tape.
 */
static void _File(const char *what,const char *name) {
    bool ok = true;
    if (strncmp(what,"disk",4) == 0 && what[4] >= '1' && what[4] <= '4') ok = DRVInsert(what[4] - '0',(strcmp(name,"-") == 0) ? "" : name);
    if (strcmp(what,"cartridge") == 0) ok = CRTInsert(name);
    if (strcmp(what,"tape") == 0) ok = TAPInsert(name);
    if (!ok) LOG("There is no %s",name);
}

/**
 * @brief      Read the settings, if there are any. The storage must have been started. Without any, each drive is a directory.
 */
void SETLoad(void) {
    static const char *usual[DRIVES] = { "/software/ti99-2/dsk1","/software/ti99-2/dsk2","/software/ti99-2/dsk3","/software/ti99-2/dsk4" };
    for (int i = 0;i < DRIVES;i++) DRVInsert(i + 1,usual[i]);
    char data[FILE_SIZE+1];
    int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_READ) : -1;
    if (h < 0) return;
    int32_t size = FSRead(h,data,FILE_SIZE);
    FSClose(h);
    data[size < 0 ? 0 : size] = '\0';
    for (char *line = strtok(data,"\r\n");line != NULL;line = strtok(NULL,"\r\n")) {
        char *value = strchr(line,' ');
        if (value == NULL) continue;
        *value++ = '\0';
        const int number = atoi(value);
        _File(line,value);
        for (int i = 0;i < SETTINGS;i++)
            if (strcmp(line,settings[i].name) == 0 && number >= settings[i].low && number <= settings[i].high) settings[i].set(number);
    }
}

/**
 * @brief      Write the settings.
 *
 * @return     false if they can't be.
 */
bool SETSave(void) {
    char data[FILE_SIZE];
    int size = 0;
    for (int i = 0;i < SETTINGS;i++) size += snprintf(data + size,sizeof(data) - size,"%s %d\n",settings[i].name,settings[i].get());
    for (int i = 1;i <= DRIVES;i++) size += snprintf(data + size,sizeof(data) - size,"disk%d %s\n",i,DRVWhere(i)[0] ? DRVWhere(i) : "-");
    if (CRTWhere()[0] != '\0') size += snprintf(data + size,sizeof(data) - size,"cartridge %s\n",CRTWhere());
    if (TAPWhere()[0] != '\0') size += snprintf(data + size,sizeof(data) - size,"tape %s\n",TAPWhere());
    if (size >= (int)sizeof(data)) return false;
    if (STGIsAvailable()) FSCreateDirectory("/software"),FSCreateDirectory(DIRECTORY); // A new card hasn't got it.
    int32_t h = STGIsAvailable() ? FSOpenMode(FILE_NAME,FSMODE_WRITE | FSMODE_CREATE) : -1;
    if (h < 0) return false;
    bool ok = FSWrite(h,data,size) == size;
    return FSClose(h) >= 0 && ok;
}
