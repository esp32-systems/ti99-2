// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ti2_bus.c
//      Purpose :   The Hexbus, by its lines
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Six lines, which are all high when nothing pulls them down : BAV, which is low while there is a message, HSK, and four of data.
//      Half a byte is sent, the low half first, by putting it on the data lines and then making HSK low. The other end keeps HSK low
//      until it has taken it. The computer always starts :
//
//          The device, the command and the number of the file : a byte each
//          The record, the size of its buffer, and how much data there is : two each, the low one first
//          The data
//
//      and the device answers with two bytes of how much data there is, that, and a status. A device takes no time here. What takes
//      time is the computer, which does it all in software.
//

#include <stdlib.h>
#include <string.h>
#include "ti2_module.h"

#define HEADER          (9)
#define MOST            (HEADER + 0x10000)
#define BUSY_CLOCKS     (MCH_CLOCK / 5)

static uint8_t *message = NULL,*reply = NULL;
static int got = 0,wanted = 0;                                                      // In half bytes
static int sent = 0,toSend = 0;                                                     // And the same, of the answer
static uint8_t latch = 15,data = 15;                                                // From the computer, and from the device
static bool isHeld = false,isAnswering = false;                                     // The computer has HSK low ; the device has
static bool isBAV = false;
static int64_t usedAt = -2 * BUSY_CLOCKS;

bool BUSIsBusy(void) { return MCHClock() - usedAt < BUSY_CLOCKS; }

static void _Start(void) {
    got = sent = toSend = 0;wanted = HEADER * 2;
    isAnswering = false;data = 15;
}

void BUSReset(void) { isHeld = isBAV = false;latch = 15;_Start(); }

/**
 * @brief      All of a message has come.
 */
static void _Do(void) {
    const uint8_t *b = message;
    const HEXMESSAGE m = { b[0],b[1],b[2],b[3] | (b[4] << 8),b[5] | (b[6] << 8),b[7] | (b[8] << 8),b + HEADER };
    uint16_t length = 0;
    const int status = DRVMessage(&m,reply + 2,&length);
    if (status < 0) return;                                                         // Nobody has that number, so nobody answers.
    reply[0] = length;reply[1] = length >> 8;
    reply[2 + length] = status;
    toSend = (length + 3) * 2;
}

static void _Take(uint8_t half) {
    if (message == NULL) message = malloc(MOST);
    if (reply == NULL) reply = malloc(MOST);
    if (message == NULL || reply == NULL || got >= wanted) return;
    uint8_t *b = message + got / 2;
    *b = (got & 1) ? (*b & 15) | (half << 4) : half;
    got++;
    if (got == HEADER * 2) wanted += (message[7] | (message[8] << 8)) * 2;
}

static void _Offer(void) {
    if (sent >= toSend) return;
    const uint8_t b = reply[sent / 2];
    data = (sent & 1) ? b >> 4 : b & 15;
    sent++;
    isAnswering = true;
}

static void _Handshake(bool isHigh) {
    if (isHigh != isHeld) return;                                                   // No change
    isHeld = !isHigh;
    if (!isBAV) return;
    usedAt = MCHClock();
    if (isHeld) {
        if (isAnswering) isAnswering = false;                                       // (It has it : the lines stay as they are.)
        else if (toSend == 0) _Take(latch);
        return;
    }
    if (toSend == 0 && got == wanted) { got++;_Do(); }
    _Offer();
}

bool BUSIn(int line) {
    switch (line) {
        case BUS_HSK:       return !isHeld && !isAnswering;
        case BUS_BAV:       return !isBAV;
        case BUS_INHIBIT:   return !isHeld && isAnswering;                          // It is low, and it isn't the computer's doing.
    }
    const uint8_t lines = data & (isHeld && toSend == 0 ? latch : 15);
    return (lines >> line) & 1;
}

void BUSOut(int line,bool value) {
    switch (line) {
        case BUS_HSK:       _Handshake(value);break;
        case BUS_BAV:       if (isBAV == value) { isBAV = !value;_Start(); }break;
        case BUS_INHIBIT:   break;
        default:            latch = value ? latch | (1 << line) : latch & ~(1 << line);
    }
}
