// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ti2_keyboard.c
//      Purpose :   The keyboard, and typing
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      There are 6 rows of 8, and a program chooses a row. A key of the PC's gives the character that is on it, wherever the TI has that.
//      The rest are by name :
//
//          Ctrl CTRL               Alt FCTN            Escape BREAK                F1-F10 FCTN and 1-0
//          Backspace FCTN S        Delete FCTN 1 (DEL) Insert FCTN 2 (INS)         F12 FCTN = (QUIT)
//          The arrows FCTN E, S, D and X
//
//      The TI has no small letters. Its letters are capitals without SHIFT, and with it they are the same as with FCTN, so a letter from
//      the PC never has SHIFT with it.
//
//      What is typed can have \n for ENTER, \p for a second's wait, and \fX and \cX for FCTN and CTRL with a key.
//

#include <string.h>
#include <stdio.h>
#include "ti2_module.h"
#include "keyboard_module.h"
#include "usb_keycodes.h"

#define SHIFT           (0x100)
#define FCTN            (0x200)
#define CTRL            (0x400)
#define NONE            (0x7F)
#define FCTN_BIT        (0x04)                                                      // In row 5
#define SHIFT_BIT       (0x80)                                                      // In row 4,
#define CTRL_BIT        (0x40)                                                      // and so is this
#define ROWS            (6)
#define BREAK           ('\5')

//
//      What is in each row, from bit 0.
//
static const char plain[ROWS][9] = { "87654321","9iytrewq","0ouhfdsa","=pkjgcxz","/;l,nv\1\1","\n\1\1.mb \5" };

//
//      Characters that need another key, and which.
//
static const char shifted[] = "!1@2#3$4%5^6&7*8(9)0+=-/:;<,>.";
static const char functions[] = "~w[r]t_u?i'o\"p|q{f}g\\z`c";

static const struct { uint8_t key;char is;int with; } nameMap[] = {
    { KEY_BACKSPACE,'s',FCTN },{ KEY_DELETE,'1',FCTN },{ KEY_INSERT,'2',FCTN },{ KEY_ESC,BREAK,0 },{ KEY_F12,'=',FCTN },
    { KEY_F1,'1',FCTN },{ KEY_F2,'2',FCTN },{ KEY_F3,'3',FCTN },{ KEY_F4,'4',FCTN },{ KEY_F5,'5',FCTN },{ KEY_F6,'6',FCTN },
    { KEY_F7,'7',FCTN },{ KEY_F8,'8',FCTN },{ KEY_F9,'9',FCTN },{ KEY_F10,'0',FCTN },
    { KEY_UP,'e',FCTN },{ KEY_DOWN,'x',FCTN },{ KEY_LEFT,'s',FCTN },{ KEY_RIGHT,'d',FCTN }
};
static uint8_t rows[ROWS];                                                          // What is down
static int with;                                                                    // SHIFT, FCTN and CTRL

static void _Press(char c,int modifier) {
    if (c >= 'A' && c <= 'Z') { c += 32; }
    for (const char *p = shifted;*p != '\0';p += 2) if (*p == c) { c = p[1];modifier |= SHIFT;break; }
    for (const char *p = functions;*p != '\0';p += 2) if (*p == c) { c = p[1];modifier |= FCTN;break; }
    for (int i = 0;i < 48;i++) {
        if (plain[i >> 3][i & 7] != c || c == '\1') continue;
        rows[i >> 3] |= 1 << (i & 7);with |= modifier;
        return;
    }
}

// *******************************************************************************************
//
//                                          Typing
//
// *******************************************************************************************

#define DOWN_FRAMES     (5)
#define KEY_FRAMES      (10)
#define ENTER_FRAMES    (90)                                                        // BASIC looks at what it has been given
#define FIRST_FRAMES    (150)                                                       // Nothing is typed before then
#define MENU_FRAMES     (50)                                                        // It is shown a while before it takes keys
#define START_FRAMES    (120)                                                       // and BASIC a while to start
#define PAUSE           ('\2')
#define WITH_FCTN       ('\3')
#define WITH_CTRL       ('\4')

enum { BOOT_NONE,BOOT_TITLE,BOOT_MENU,BOOT_CHOOSE };
static char typing[4096];
static const char *typeAt = NULL;                                                   // NULL : not typing
static int typeFrame = 0,typeWait = 0,boot = BOOT_NONE;
static char bootChoice;

void KEYType(const char *text) {
    char *to = typing;
    for (;*text != '\0' && to < typing + sizeof(typing) - 1;text++) {
        const char next = (*text == '\\') ? text[1] : '\0';
        const char is = (next == 'n') ? '\n' : (next == 'p') ? PAUSE : (next == 'f') ? WITH_FCTN : (next == 'c') ? WITH_CTRL : '\0';
        *to++ = is ? is : *text;
        if (is) text++;
    }
    *to = '\0';
    typeAt = (typing[0] != '\0') ? typing : NULL;
    typeFrame = typeWait = 0;
}

void KEYBoot(char choice) { bootChoice = choice;boot = (choice != 0) ? BOOT_TITLE : BOOT_NONE;typeWait = 0; }
bool KEYIsTyping(void) { return typeAt != NULL || boot != BOOT_NONE; }

static void _Typed(void) {
    if (typeAt == NULL) return;
    int modifier = 0;
    const char *c = typeAt;
    if (*c == WITH_FCTN || *c == WITH_CTRL) { modifier = (*c == WITH_FCTN) ? FCTN : CTRL;c++; }
    if (*c == '\0') { typeAt = NULL;return; }
    if (*c != PAUSE && typeFrame < DOWN_FRAMES) _Press(*c,modifier);
    if (++typeFrame < ((*c == '\n') ? ENTER_FRAMES : (*c == PAUSE) ? 60 : KEY_FRAMES)) return;
    typeFrame = 0;typeAt = c + 1;
    if (*typeAt == '\0') typeAt = NULL;
}

/**
 * @brief      "Press any key", and then the list, once it is there.
 */
static void _Boot(void) {
    char line[8];
    if (typeWait > 0) {
        if (--typeWait < DOWN_FRAMES && typeWait > 0) _Press((boot == BOOT_MENU) ? ' ' : bootChoice,0);
        if (typeWait == 0 && boot == BOOT_CHOOSE) { boot = BOOT_NONE;typeWait = START_FRAMES; }
        return;
    }
    snprintf(line,sizeof(line),"%c FOR",bootChoice);
    if (boot == BOOT_TITLE && VIDShows("PRESS ANY KEY")) { boot = BOOT_MENU;typeWait = MENU_FRAMES; }
    if (boot == BOOT_MENU && VIDShows(line)) { boot = BOOT_CHOOSE;typeWait = MENU_FRAMES; }
}

// *******************************************************************************************
//
//                                      What is pressed
//
// *******************************************************************************************


void KEYUpdate(void) {
    static const char unshifted[] = "1234567890\n    -=[]\\#;'`,./";                 // From KEY_1. Enter to Tab are by name, and the space bar
    static const char withShift[] = "!@#$%^&*()\n    _+{}|~:\"~<>?";
    static int wasWith = 0;
    const bool isShift = KBDIsUSBKeyDown(KEY_LEFTSHIFT) || KBDIsUSBKeyDown(KEY_RIGHTSHIFT);
    const bool isControl = KBDIsUSBKeyDown(KEY_LEFTCTRL) || KBDIsUSBKeyDown(KEY_RIGHTCTRL);
    const bool isFunction = KBDIsUSBKeyDown(KEY_LEFTALT) || KBDIsUSBKeyDown(KEY_RIGHTALT);
    memset(rows,0,sizeof(rows));
    bool isCharacter = false;                                                       // Its own SHIFT, not the PC's
    with = 0;
    for (int i = 0;i < (int)sizeof(unshifted) - 1;i++) {
        if ((i >= 10 && i < 15) || !KBDIsUSBKeyDown(KEY_1 + i)) continue;
        const bool plainly = isControl || isFunction;
        isCharacter = !plainly;
        _Press((isShift && !plainly) ? withShift[i] : unshifted[i],0);
    }
    for (int i = 0;i < 10;i++) if (KBDIsUSBKeyDown(KEY_KP1 + i)) _Press((i == 9) ? '0' : '1' + i,0);
    if (KBDIsUSBKeyDown(KEY_SPACE)) _Press(' ',0);
    if (KBDIsUSBKeyDown(KEY_ENTER) || KBDIsUSBKeyDown(KEY_KPENTER)) _Press('\n',0);
    for (int i = 0;i < 26;i++) if (KBDIsUSBKeyDown(KEY_A + i)) { _Press('a' + i,0);isCharacter = !isControl && !isFunction; }
    if (!(isControl && KBDIsUSBKeyDown(KEY_F12)))                                   // (That is turbo.)
        for (unsigned i = 0;i < sizeof(nameMap) / sizeof(nameMap[0]);i++) if (KBDIsUSBKeyDown(nameMap[i].key)) _Press(nameMap[i].is,nameMap[i].with);
    with |= ((isShift && !isCharacter) ? SHIFT : 0) | (isControl ? CTRL : 0) | (isFunction ? FCTN : 0);
    if (MCHFrames() >= FIRST_FRAMES) { if (boot != BOOT_NONE) _Boot(); else if (typeWait > 0) typeWait--; else _Typed(); }
    if (with != wasWith) memset(rows,0,sizeof(rows));                               // SHIFT and those go down, or up, a frame before the key,
    wasWith = with;                                                                 // as the rows are looked at one after another.
    rows[4] |= ((with & SHIFT) ? SHIFT_BIT : 0) | ((with & CTRL) ? CTRL_BIT : 0);
    rows[5] |= (with & FCTN) ? FCTN_BIT : 0;
}

uint8_t KEEPINRAM(KEYRead)(int row) { return rows[row]; }
