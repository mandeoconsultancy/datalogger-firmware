#ifndef __LOGGER_INTERNET_
#define __LOGGER_INTERNET_


#include "global.h"
#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"

void powerUp(void);
void imieRegisrations(void);
void downloadServerConfig(void);
void downloadMeterConfig(void);
void downloadChannelConfig(void);
void downloadAlarmConfig(void);
void downloadModbusConfig(void);


#endif