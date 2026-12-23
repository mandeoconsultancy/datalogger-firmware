#ifndef __CLOCK_H_
#define __CLOCK_H_

#include "global.h"



#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"
#include "r_cg_serial.h"
#include "r_cg_timer.h"
#include "r_cg_wdt.h"

#define CLOCK_ADDRESS 0xDE

#define RTC_DATE_REG		0x04				// RTC DATE REGISTER ADDRESS
#define RTC_MONTH_REG		0x05				// RTC MONTH REGISTER ADDRESS
#define RTC_YEAR_REG		0x06				// RTC YEAR REGISTER ADDRESS
#define RTC_DAY_REG         	0x03				// RTC DAY REGISTER ADDRESS
#define RTC_HOUR_REG		0x02				// RTC HOUR REGISTER ADDRESS
#define RTC_MINUTE_REG		0x01				// RTC MINUTE REGISTER ADDRESS
#define RTC_SECOND_REG		0x00				// RTC SECOND REGISTER ADDRESS
#define RTC_CONTROL_REG     	0x07 				// RTC CONTROL REGISTER ADDRESS

#define RTC_OSCTRIM     	0x08 				// RTC CONTROL REGISTER ADDRESS

struct RTC
{
	unsigned char ucDate;
	unsigned char ucMonth;
	unsigned char ucYear;
	unsigned char ucDay;
	unsigned char ucHours;
	unsigned char ucMinutes;
	unsigned char ucPreMinutes;
	unsigned char ucSeconds;
	unsigned char ucPreSeconds;
	unsigned char ucCounts;
	unsigned char ucErrorFlag;
	unsigned char ucOscTrim;
	unsigned char ucOscTrimFlag;
	
	unsigned char ucControlReg;
	unsigned int uiCounts;
	
};

extern struct RTC sRTC;

extern unsigned int uiI2CTimerMs;


//UINT8 writeToClock( UINT8 ucDeviceAddress,UINT8 ucLocAddress,UINT8 ucData);
//UINT8 readFromClock(UINT8 ucDeviceAddress,UINT8 ucLocAddress,UINT8* ucReadData);
//unsigned char writeRTCReg(unsigned char ucRTCAddress,unsigned char ucRTCREGAddress,unsigned char ucData);
//unsigned char readRTCReg(unsigned char ucRTCAddress,unsigned char ucRTCREGAddress,unsigned char* pucData);
//UINT8 writeRTC();
//UINT8 readRTC();
void sendRtcViaDebug(void);

void rtcOneSecInt();
UINT32 ucGetEpochTime();

#endif