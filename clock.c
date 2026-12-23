#include "clock.h"
#include "global.h"
#include "memory.h"


#include "delay.h"
#include "eeprom.h"
#include "logger.h"
#include "uart.h"

#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"
#include "r_cg_serial.h"
#include "r_cg_timer.h"
#include "r_cg_wdt.h"

struct RTC sRTC;



unsigned int uiI2CTimerMs=0;



void rtcOneSecInt()
{
			
		sRTC.ucSeconds++;
		if(sRTC.ucSeconds>59)					// if seconds>59 reset seconds to zero
	        {
		
	            sRTC.ucSeconds=0;
	            sRTC.ucMinutes++;
		    
		    	
		    
			
			
		}
		
		
		
		
}


void initClock()
{
}


void sendRtcViaDebug(void)
{
	debugSendStr((UINT8*)"\r\nRTC -> ");
	debugSendLong(sRTC.ucDate,2);
	debugSendStr((UINT8*)"/");
	debugSendLong(sRTC.ucMonth,2);
	debugSendStr((UINT8*)"/");
	debugSendLong(sRTC.ucYear,2);
	debugSendStr((UINT8*)" ");
	debugSendLong(sRTC.ucHours,2);
	debugSendStr((UINT8*)":");
	debugSendLong(sRTC.ucMinutes,2);
	debugSendStr((UINT8*)":");
	debugSendLong(sRTC.ucSeconds,2);
}

//UINT8 writeToClock( UINT8 ucDeviceAddress,UINT8 ucLocAddress,UINT8 ucData)
//{
//
//	unsigned char ucTraBuf[3];
//	 R_WDT_Restart();
//	
//	ucTraBuf[0]=ucLocAddress;
//	ucTraBuf[1]=ucData;
//	
//	ucI2CFlag=0;	
//	uiI2CTimerMs=25;
//	R_IICA0_Master_Send(ucDeviceAddress,&ucTraBuf[0],2,0);		
//	while(ucI2CFlag==0)
//	{
//		if(uiI2CTimerMs==0)
//		{
//			R_IICA0_Stop_condition();
//			return FAILURE;
//		}
//	}
//	
//	R_IICA0_Stop_condition();
//	
//	delayMs(10);
//	//delay10Us(50);
//	
//	return SUCCESS;														// Write was sucessful and device ready for another write
//}
//
//UINT8 readFromClock(UINT8 ucDeviceAddress,UINT8 ucLocAddress,UINT8* ucReadData)
//{
//
//	unsigned char ucStatus=FAILURE,ucTemp;
//	unsigned char ucLowNibble,ucHighNibble;
//	unsigned char ucTempData;
//
//
//	unsigned char ucDataAdd[2];//=ucRTCREGAddress;
//	ucDataAdd[0]=ucLocAddress;
//	
//	
//	ucI2CFlag=0;	
//	uiI2CTimerMs=25;
//	R_IICA0_Master_Send(ucDeviceAddress,&ucDataAdd[0],1,10);		
//	while(ucI2CFlag==0)
//	{
//		if(uiI2CTimerMs==0)
//		{
//			R_IICA0_Stop_condition();
//			return FAILURE;
//		}
//	}
//
//	//delayMs(1);
//	ucI2CFlag=0;
//	uiI2CTimerMs=25;
//	R_IICA0_Master_Receive(ucDeviceAddress,&ucTempData,1,100);
//	while(ucI2CFlag==0)
//	{
//		if(uiI2CTimerMs==0)
//		{
//			R_IICA0_Stop_condition();
//			return FAILURE;
//		}
//	}
//		
//	R_IICA0_Stop_condition();
//	
//	delayMs(1);
//	//delay10Us(10);
//	
//	*ucReadData = ucTempData;
//
//	return 0;
//
//}
//
//unsigned char writeRTCReg(unsigned char ucRTCAddress,unsigned char ucRTCREGAddress,unsigned char ucData)
//{
//	unsigned char ucStatus=FAILURE,ucTemp;
//	unsigned char ucLowNibble,ucHighNibble;
//	unsigned char ucTempData;
//
//	ucHighNibble=ucData/10;								// THE DATA HAS TO IN BCD FORM, THE FOLLOWING FEW SET
//	ucHighNibble=ucHighNibble<<4;								// OF COMMANDS WILL CONVERT INT TO BCD
//	ucLowNibble=ucData%10;
//	ucTempData= ucHighNibble | ucLowNibble;
//	
//	if (ucRTCREGAddress==RTC_SECOND_REG)
//	{
//		ucTempData= ucTempData | 0b10000000;
//	}
//	else if (ucRTCREGAddress==RTC_MINUTE_REG)
//	{
//		ucTempData= ucTempData & 0b01111111;
//	}
//	else if (ucRTCREGAddress==RTC_HOUR_REG)
//	{
//		ucTempData= ucTempData & 0b00111111;
//	}
//	else if (ucRTCREGAddress==RTC_DAY_REG)
//	{
//		//ucTempData = ucTempData & 0b01111111;   //Clear the OSCCON bit.
//		ucTempData = ucTempData | 0b00001000;	//Set the VBATEN and Vbat.
//	}
//	else if (ucRTCREGAddress==RTC_DATE_REG)
//	{
//		ucTempData= ucTempData & 0b00111111;
//	}
//	else if (ucRTCREGAddress==RTC_MONTH_REG)
//	{
//		ucTempData= ucTempData & 0b00011111;
//	}
//	else if (ucRTCREGAddress==RTC_YEAR_REG)
//	{
//		ucTempData= ucTempData & 0b11111111;
//	}
//	else if (ucRTCREGAddress==RTC_OSCTRIM)
//	{
//		ucTempData= ucData;
//	}
//	else if (ucRTCREGAddress==RTC_CONTROL_REG)
//	{
//		ucTempData= ucData | 0b00001000;
//	}
//	
//	ucStatus=writeToClock(ucRTCAddress,ucRTCREGAddress,ucTempData);
//	return ucStatus;
//	
//}
//
//
//unsigned char readRTCReg(unsigned char ucRTCAddress,unsigned char ucRTCREGAddress,unsigned char* pucData)
//{
//	unsigned char ucStatus=FAILURE,ucTemp;
//	unsigned char ucLowNibble,ucHighNibble;
//	unsigned char ucTempData;
//	
//	ucStatus=readFromClock(ucRTCAddress,ucRTCREGAddress,&ucTempData);
//	if(ucStatus==FAILURE)
//		return FAILURE;
//	
//	if (ucRTCREGAddress == RTC_SECOND_REG)
//	{
//		ucTempData &= 0b01111111;
//	}
//	else if (ucRTCREGAddress == RTC_MINUTE_REG)
//	{
//		ucTempData &= 0b01111111;
//	}
//	else if (ucRTCREGAddress == RTC_HOUR_REG)
//	{
//		ucTempData &= 0b00111111;
//	}
//	else if (ucRTCREGAddress== RTC_DAY_REG)
//	{
//		ucTempData &= 0b00000111;
//	}
//	else if (ucRTCREGAddress == RTC_DATE_REG)
//	{
//		ucTempData &= 0b00111111;
//	}
//	else if (ucRTCREGAddress == RTC_MONTH_REG)
//	{
//		ucTempData &= 0b00011111;
//	}
//	else if(ucRTCREGAddress==RTC_YEAR_REG)
//	{
//		ucTempData &= 0b11111111;
//	}	
//	
//	
//	if(ucRTCREGAddress==RTC_CONTROL_REG)
//	{
//		ucTempData=ucTempData;
//	}
//	else
//	{
//		ucLowNibble  = (ucTempData & 0x0F);
//		ucHighNibble = (ucTempData & 0xF0);
//		ucTempData=((ucHighNibble>>4)*10)+ucLowNibble;
//	}
//	
//	*pucData=ucTempData;
//	
//	return SUCCESS;
//	
//}
//UINT8 writeRTC()
//{
//	if(writeRTCReg(CLOCK_ADDRESS,RTC_DATE_REG,sRTC.ucDate)==FAILURE)
//		return FAILURE;
//	if(writeRTCReg(CLOCK_ADDRESS,RTC_MONTH_REG,sRTC.ucMonth)==FAILURE)
//		return FAILURE;
//	if(writeRTCReg(CLOCK_ADDRESS,RTC_YEAR_REG,sRTC.ucYear)==FAILURE)
//		return FAILURE;
//	
//	if( (sRTC.ucYear>40) || (sRTC.ucYear<20) )
//		sRTC.ucErrorFlag=1;
//	else
//		sRTC.ucErrorFlag=0;
//		
//	if(writeRTCReg(CLOCK_ADDRESS,RTC_DAY_REG,sRTC.ucDay)==FAILURE)
//		return FAILURE;	
//	
//	if(writeRTCReg(CLOCK_ADDRESS,RTC_HOUR_REG,sRTC.ucHours)==FAILURE)
//		return FAILURE;
//	if(writeRTCReg(CLOCK_ADDRESS,RTC_MINUTE_REG,sRTC.ucMinutes)==FAILURE)
//		return FAILURE;
//	if(writeRTCReg(CLOCK_ADDRESS,RTC_SECOND_REG,sRTC.ucSeconds)==FAILURE)
//		return FAILURE;
//		
//	
//	//sRTC.ucControlReg=0b00000000;
//	//if(writeRTCReg(CLOCK_ADDRESS,RTC_CONTROL_REG,sRTC.ucControlReg)==FAILURE)
//	//	return FAILURE;
//	
//		
//		
//	if(sRTC.ucOscTrimFlag==1)
//	{
//		writeRTCReg(CLOCK_ADDRESS,RTC_OSCTRIM,sRTC.ucOscTrim);
//		sRTC.ucOscTrimFlag=0;
//	}
//		
//}
//
//UINT8 readRTC()
//{
//	if(readRTCReg(CLOCK_ADDRESS,RTC_DATE_REG,&sRTC.ucDate)==FAILURE)
//		return FAILURE;
//	if(readRTCReg(CLOCK_ADDRESS,RTC_MONTH_REG,&sRTC.ucMonth)==FAILURE)
//		return FAILURE;
//	if(readRTCReg(CLOCK_ADDRESS,RTC_YEAR_REG,&sRTC.ucYear)==FAILURE)
//		return FAILURE;
//		
//	if(readRTCReg(CLOCK_ADDRESS,RTC_DAY_REG,&sRTC.ucDay)==FAILURE)
//		return FAILURE;	
//	
//	if(readRTCReg(CLOCK_ADDRESS,RTC_HOUR_REG,&sRTC.ucHours)==FAILURE)
//		return FAILURE;
//	if(readRTCReg(CLOCK_ADDRESS,RTC_MINUTE_REG,&sRTC.ucMinutes)==FAILURE)
//		return FAILURE;
//	if(readRTCReg(CLOCK_ADDRESS,RTC_SECOND_REG,&sRTC.ucSeconds)==FAILURE)
//		return FAILURE;
//	if(readRTCReg(CLOCK_ADDRESS,RTC_OSCTRIM,&sRTC.ucOscTrim)==FAILURE)
//		return FAILURE;	
//	
//	if(readRTCReg(CLOCK_ADDRESS,RTC_CONTROL_REG,&sRTC.ucControlReg)==FAILURE)
//		return FAILURE;
//		
//		
//	if(sRTC.ucYear<12)
//	{
//		sRTC.ucDate=25;
//		sRTC.ucMonth=01;
//		sRTC.ucYear=01;
//		sRTC.ucHours=11;
//		sRTC.ucDate=1;
//		sRTC.ucMinutes=1;
//		sRTC.ucSeconds=0;
//		writeRTC();
//	}
//}

boolean isLeapYear(uint8_t year) {
    return (year % 4 == 0);
}

UINT32 ucGetEpochTime()
{
	#define SECONDS_IN_DAY 86400
#define SECONDS_IN_HOUR 3600
#define SECONDS_IN_MINUTE 60
#define BASE_EPOCH_TIME 1577836800  // January 1, 2020, 00:00:00 UTC
	
	UINT8 leapYearList[6] = {20, 24, 28, 32, 36, 40};  // Leap years (base 2020)
    	UINT8 daysInMonth[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    	UINT32 totalSeconds = 0;
	UINT8 i=0;
	UINT32 daysFromYears,daysFromMonths,daysFromDate,secondsToday ;
	
    // 1. Count leap years up to the given year
    UINT8 leapYearCount = 0;
    for (i = 0; i < 6; i++) 
    {
        if (sRTC.ucYear >= leapYearList[i]) 
	{
            leapYearCount++;
        }
    }

    // Adjust for cases where the date is before February in a leap year
    if (isLeapYear(sRTC.ucYear) && (sRTC.ucMonth < 2 || (sRTC.ucMonth == 2 && sRTC.ucDate < 29))) {
        leapYearCount--;
    }

    // 2. Calculate total days contributed by years
    daysFromYears = (sRTC.ucYear - 20) * 365 + leapYearCount;

    // 3. Calculate total days contributed by months
    daysFromMonths = 0;
    for (i = 1; i < sRTC.ucMonth; i++) {
        daysFromMonths += daysInMonth[i];
    }

    // Adjust for leap year February
    if (isLeapYear(sRTC.ucYear) && sRTC.ucMonth > 2) {
        daysFromMonths++;
    }

    // 4. Calculate total days from the day of the month
    daysFromDate = sRTC.ucDate - 1;

    // 5. Calculate total seconds for the current day
    secondsToday = (UINT32)sRTC.ucHours * (UINT32)SECONDS_IN_HOUR + (UINT32)sRTC.ucMinutes * (UINT32)SECONDS_IN_MINUTE + (UINT32)sRTC.ucSeconds;

    // 6. Combine all contributions in seconds
    totalSeconds = BASE_EPOCH_TIME +
                   (daysFromYears * SECONDS_IN_DAY) +
                   (daysFromMonths * SECONDS_IN_DAY) +
                   (daysFromDate * SECONDS_IN_DAY) +
                   secondsToday;

    // 7. Adjust for time zone offset (e.g., IST: 19800 seconds)
    // NOTE: do NOT cast totalSeconds to float here — at ~1.79e9 the float step is 128 s,
    // which would quantize every stored epoch to a 128-second boundary.
    totalSeconds -= (UINT32)meter.PARA.fUTCOffsetSec;

    return totalSeconds;


}
