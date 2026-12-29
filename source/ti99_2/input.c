// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      input.c
//      Purpose :   Keys for the emulator itself
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Ctrl-Esc        Turn it off and on
//      Ctrl-F12        Turbo
//

#include <stdlib.h>
#include <string.h>
#include "ti99_2.h"
#include "ti2_module.h"
#include "usb_keycodes.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define CTRL            (0x11)                                                      // Either

static volatile bool resetWanted = false,turboWanted = false;

static void _KeyChanged(uint8_t code,uint8_t modifiers,bool isDown) {               // (This is in the keyboard's task.)
    if (!isDown || MENKey(code)) return;
    #ifdef CPU_DEBUGGER
    DBGKeyPressed(code);
    #endif
    if (code == KEY_ESC && (modifiers & CTRL)) resetWanted = true;
    if (code == KEY_F12 && (modifiers & CTRL)) turboWanted = true;
}

void INPInitialise(void) { KBDSetKeyHandler(_KeyChanged); }

void INPRestart(void) { KEYType("");KEYBoot(0);MCHReset(); }

void INPUpdate(void) {
    if (turboWanted) { turboWanted = false;MCHSetTurbo(!MCHGetTurbo()); }
    if (resetWanted) { resetWanted = false;INPRestart(); }
}
