// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ti2_video.c
//      Purpose :   The TI-99/2's picture
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The video chip reads everything from the CPU's memory. The 32 x 24 characters are at EC00, and their shapes, 128 of them, are in
//      ROM at 1C00. A character over 127 ends its line : the rest of it is the background, and the CPU goes on straight away. There are
//      no colours, only black and white. As each picture ends it reads the byte at EF00, for the next :
//
//                      As it was made                              TI's CF40052
//          Bit 2       The characters are white, or black          The same
//          Bit 1       The border is white, or black               The same
//          Bit 0       The background is the characters' colour    A bit map : 256 x 192 dots from E000, 32 bytes to a line, the left
//                      too, so there is nothing to see. If not     one the highest bit
//                      it is the other one
//
//      The first is what the ROMs are for, and is how MAME has it. The CF40052 is in a preliminary specification of TI's, which is where
//      the bit map's layout is from.
//
//      Here the machine queues each line, as bytes of dots. A task on core 1 makes the display's lines from it. The PC does it at once.
//      A line the same as it was in the last frame isn't drawn. It is shown 3 x 3, so 960 x 720 of the display's 1280 x 720.
//

#include <string.h>
#include <stdlib.h>
#include "common_module.h"
#include "display_module.h"
#include "ti2_module.h"
#ifndef RUNTIME
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_heap_caps.h"
#endif

#define NAMES           (0xEC00)
#define CONTROL         (0xEF00)
#define SHAPES          (0x1C00)
#define BITMAP          (0xE000)
#define MARGIN          (2)                                                         // Clocks to see that a line has ended

static int chip = CHIP_USUAL,chipNow = CHIP_USUAL;
static bool isOn = false;
static uint8_t control = 2;

void VIDSetChip(int n) { chip = n; }
int VIDGetChip(void) { return chip; }
void VIDEnable(bool on) { isOn = on; }
bool VIDIsOn(void) { return isOn; }
void VIDReset(void) { chipNow = chip;control = (chip == CHIP_USUAL) ? 2 : 6;isOn = false; }
void KEEPINRAM(VIDControl)(void) { if (isOn) control = *MEMVideo(CONTROL) & 7; }

static void _Queue(const MCHLINE *l);

/**
 * @brief      How many characters there are before the line's end.
 */
static inline int _Length(const uint8_t *names) {
    int n = 0;
    while (n < VID_COLUMNS && (*(const uint32_t *)(names + n) & 0x80808080u) == 0) n += 4;
    while (n < VID_COLUMNS && names[n] < 0x80) n++;
    return n;
}

int KEEPINRAM(VIDLine)(int line,bool draw) {
    static MCHLINE l;
    const int y = line - VID_TOP;
    const bool isPicture = isOn && y >= 0 && y < VID_ACTIVE,isMap = isPicture && chipNow == CHIP_BITMAP && (control & 1);
    const uint8_t *from = !isPicture ? NULL : isMap ? MEMVideo(BITMAP + y * VID_COLUMNS) : MEMVideo(NAMES + (y >> 3) * VID_COLUMNS);
    const int columns = !isPicture ? 0 : isMap ? VID_COLUMNS : _Length(from);
    if (draw) {
        memset(&l,0,sizeof(l));
        l.line = line;l.columns = columns;
        l.isInkWhite = (control >> 2) & 1;l.isBorderWhite = !isOn || (control & 2);
        l.isPaperWhite = isOn ? (l.isInkWhite ^ (chipNow == CHIP_BITMAP || !(control & 1))) : 1;
        if (!isPicture) l.isPaperWhite = l.isBorderWhite;
        else if (isMap) memcpy(l.dots,from,VID_COLUMNS);
        else for (int x = 0;x < columns;x++) l.dots[x] = *MEMVideo(SHAPES + from[x] * 8 + (y & 7));
        _Queue(&l);
    }
    if (!isPicture) return 0;
    return (columns == VID_COLUMNS) ? columns * 4 : columns * 4 + MARGIN;
}

// *******************************************************************************************
//
//                                         Drawing
//
// *******************************************************************************************

#define SCALE           (3)
#define WIDTH           (VID_WIDTH * SCALE)
#define LEFT            ((DSP_WIDTH - WIDTH) / 2 * DSP_BYTES_PER_PIXEL)
#define TOP             ((DSP_HEIGHT - VID_LINES * SCALE) / 2)
#define WORDS           (4 * SCALE * DSP_BYTES_PER_PIXEL / 4)                       // For half a byte of dots
#define WHITE           (0xFFFFFFFFu)

static volatile bool redraw = true;                                                 // The next frame, all of it
static MCHLINE *seen;                                                               // What is on the display
static uint32_t shapes[16][WORDS];                                                  // Half a byte of dots, white on black

static void *_Allocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_8BIT | MALLOC_CAP_SPIRAM);
    #endif
}

static void _MakeShapes(void) {
    for (int n = 0;n < 16;n++) for (int i = 0;i < WORDS * 4;i++)
        if (n & (8 >> (i / (SCALE * DSP_BYTES_PER_PIXEL)))) ((uint8_t *)shapes[n])[i] = 0xFF;
}

static inline uint32_t *_Fill(uint32_t *to,int words,uint32_t colour) {
    while (words-- > 0) *to++ = colour;
    return to;
}

/**
 * @brief      Draw a line, if it isn't what is there already.
 */
static void KEEPINRAM(_Do)(const MCHLINE *l) {
    static bool all = false;
    if (l->line == 0) { all = redraw;redraw = false; }
    if (!all && memcmp(&seen[l->line],l,sizeof(MCHLINE)) == 0) return;
    memcpy(&seen[l->line],l,sizeof(MCHLINE));
    uint8_t *buffer = DSPRowBuffer();
    const uint32_t border = l->isBorderWhite ? WHITE : 0,paper = l->isPaperWhite ? WHITE : 0;
    const uint32_t mask = (l->isInkWhite == l->isPaperWhite) ? 0 : WHITE;           // Which is only the background
    uint32_t *to = _Fill((uint32_t *)(buffer + LEFT),VID_BORDER / 4 * WORDS,border);
    for (int x = 0;x < l->columns;x++) {
        const uint32_t *high = shapes[l->dots[x] >> 4],*low = shapes[l->dots[x] & 15];
        for (int i = 0;i < WORDS;i++) *to++ = (high[i] & mask) ^ paper;
        for (int i = 0;i < WORDS;i++) *to++ = (low[i] & mask) ^ paper;
    }
    to = _Fill(to,(VID_COLUMNS - l->columns) * 2 * WORDS,paper);
    _Fill(to,VID_BORDER / 4 * WORDS,border);
    DSPRowOutput(buffer,LEFT,WIDTH * DSP_BYTES_PER_PIXEL,TOP + l->line * SCALE,SCALE);
}

// *******************************************************************************************
//
//                                          The queue
//
// *******************************************************************************************

#ifdef RUNTIME

static bool _QueueInitialise(void) { return true; }
static void _Queue(const MCHLINE *l) { _Do(l); }
bool VIDReady(void) { return true; }
void VIDFlush(void) { }

#else

#define JOBS            (256)                                                       // More than a frame, and a power of 2
#define WAKE_AT         (8)                                                         // Waking the task costs more than queueing.
#define VIDEO_CORE      (1)
#define VIDEO_PRIORITY  (3)                                                         // Below USB's

static MCHLINE *jobs;
static uint32_t added = 0,taken = 0;                                                // Ever
static bool sleeping = false;
static TaskHandle_t task = NULL;

#define GET(v)      __atomic_load_n(&(v),__ATOMIC_SEQ_CST)
#define SET(v,n)    __atomic_store_n(&(v),n,__ATOMIC_SEQ_CST)

static void KEEPINRAM(_Task)(void *arg) {
    while (true) {
        while (taken != GET(added)) { _Do(&jobs[taken % JOBS]);SET(taken,taken + 1); }
        SET(sleeping,true);                                                         // None : sleep, unless one came just now
        if (taken == GET(added)) ulTaskNotifyTake(pdTRUE,portMAX_DELAY);
        SET(sleeping,false);
    }
}

static void KEEPINRAM(_Wake)(void) { if (GET(sleeping)) xTaskNotifyGive(task); }

static void KEEPINRAM(_Queue)(const MCHLINE *l) {
    if (added - GET(taken) >= JOBS) { _Wake();while (added - GET(taken) >= JOBS) { } }
    memcpy(&jobs[added % JOBS],l,sizeof(MCHLINE));
    SET(added,added + 1);
    if (l->line == VID_LINES - 1 || added - GET(taken) >= WAKE_AT) _Wake();
}

bool KEEPINRAM(VIDReady)(void) { return GET(taken) == GET(added); }

/**
 * @brief      Wait until everything queued is drawn, as the frame buffer is wanted.
 */
void VIDFlush(void) {
    if (xTaskGetCurrentTaskHandle() == task) return;                                // (It is the drawing that wants it.)
    _Wake();
    while (!VIDReady()) vTaskDelay(1);
}

static bool _QueueInitialise(void) {
    jobs = _Allocate(JOBS * sizeof(MCHLINE));
    if (jobs == NULL) return false;
    xTaskCreatePinnedToCore(_Task,"video",4096,NULL,VIDEO_PRIORITY,&task,VIDEO_CORE);
    DSPSetWait(VIDFlush);
    return true;
}

#endif

bool VIDInitialise(void) {
    seen = _Allocate(VID_LINES * sizeof(MCHLINE));
    _MakeShapes();
    return seen != NULL && _QueueInitialise();
}

void VIDRedraw(void) { redraw = true; }

// *******************************************************************************************
//
//                                      What is written on it
//
// *******************************************************************************************

/**
 * @brief      A row, 0-23, as text. Any that aren't text are full stops.
 */
void VIDScreenText(int row,char *text) {
    const uint8_t *names = MEMVideo(NAMES + row * VID_COLUMNS);
    const int length = _Length(names);
    for (int x = 0;x < VID_COLUMNS;x++) text[x] = (x >= length) ? ' ' : (names[x] >= 32 && names[x] < 127) ? names[x] : '.';
    text[VID_COLUMNS] = '\0';
}

bool VIDShows(const char *find) {
    char text[VID_COLUMNS + 1];
    for (int row = 0;isOn && row < VID_ACTIVE / 8;row++) {
        VIDScreenText(row,text);
        if (strstr(text,find) != NULL) return true;
    }
    return false;
}
