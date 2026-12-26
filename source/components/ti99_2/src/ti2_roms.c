// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      ti2_roms.c
//      Purpose :   The TI-99/2's ROMs
//      Date :      26th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdlib.h>
#include "ti2_module.h"
#include "roms_module.h"
#include "control_module.h"

MACHINEROMS machineROMs;

static ROMFILE files[] = {
    { "rom0000.u2a",MCH_ROM_SIZE,false },{ "rom2000.u12",MCH_ROM_SIZE,false },
    { "rom4000a.u3",MCH_ROM_SIZE,false },{ "rom4000b.u2b",MCH_ROM_SIZE,false },
    { NULL }
};

/**
 * @brief      Load them. false if it has been closed before they were all there.
 */
bool RMSLoad(void) {
    if (!ROMLoad(MCH_NAME,files,CTLUpdate)) return false;
    machineROMs = (MACHINEROMS){ files[0].data,files[1].data,{ files[2].data,files[3].data } };
    return true;
}
