#ifndef __RTC_H_
#define __RTC_H_

#include "global.h"

#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"
#include "r_cg_rtc.h"
//
//struct RTC
//{
//	unsigned char ucDate;
//	unsigned char ucMonth;
//	unsigned char ucYear;
//	unsigned char ucDay;
//	unsigned char ucHours;
//	unsigned char ucMinutes;
//	unsigned char ucSeconds;
//	unsigned char ucPreSeconds;
//	unsigned char ucCounts;
//};
//
//extern struct RTC sRTC;
//
//extern UINT8 ucRTCReadFlag;
//extern UINT8 ucOneSecBlinkFlag;
void readRTC(void);
void writeRTC(void);
UINT8 BCDToInteger(UINT8 ucNumber);
UINT8 intergerToBCD(UINT8 ucNumber);
//void sendRtcViaDebug(void);
//UINT32 ucGetEpochTime();
void getRTCFromEpochTimeString(UINT8* ucEpochSting,float fOffSet);
void getRTCFromNTPString(UINT8* puc);
//void rtcInterrupt(void);
//void displayRTC(void);
//void incrementRTCDate();

#endif