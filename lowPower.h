#ifndef _LOW_POWER
#define _LOW_POWER


#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"
#include "r_cg_timer.h"
#include "r_cg_wdt.h"

#include "global.h"

void goToLowPower(UINT8 ucSleepSeconds);
void shutDownADCModules(void);
void startADCModule(void);

void btSetName(void);
void startUARTBluetooth(void);
void shutdownUARTBluetooth(void);
void startUARTDebug(void);

void startUARTModem(void);
void shutdownUARTModem(void);

void startUARTRS485(void);
void shutdownUARTRS485(void);

#endif