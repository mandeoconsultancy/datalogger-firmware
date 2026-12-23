#include "rtc.h"
#include "global.h"
#include "memory.h"
#include "uart.h"
#include "clock.h"


#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"
#include "r_cg_rtc.h"
#include "delay.h"

//struct RTC sRTC;
//
//UINT8 ucRTCReadFlag;
//UINT8 ucOneSecBlinkFlag=0;
//
//void rtcInterrupt(void)
//{
//	
//}
//	
//	
//
void readRTC(void)
{
	rtc_counter_value_t time;
	R_RTC_Get_CounterValue(&time);
	
	
	sRTC.ucYear=BCDToInteger(time.year);
	sRTC.ucMonth=BCDToInteger(time.month);
	sRTC.ucDate=BCDToInteger(time.day);
	
	sRTC.ucHours=BCDToInteger(time.hour);
	sRTC.ucMinutes=BCDToInteger(time.min);
	sRTC.ucSeconds=BCDToInteger(time.sec);
	
	
	if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
	{
		sendRtcViaDebug();		
	}
}

void writeRTC(void)
{
	rtc_counter_value_t time;
	time.sec = intergerToBCD(sRTC.ucSeconds);
	time.min = intergerToBCD(sRTC.ucMinutes);
	time.hour = intergerToBCD(sRTC.ucHours);
	time.day = intergerToBCD(sRTC.ucDate);
	time.week = 1;     // Saturday (0=Sunday, 6=Saturday)
	time.month = intergerToBCD(sRTC.ucMonth);
	time.year = intergerToBCD(sRTC.ucYear);    // Last 2 digits of the year (e.g., 2025)

//	R_RTC_Stop();                     // Stop RTC before setting time
//	delayMs(10);
	R_RTC_Set_CounterValue(time);   // Set time
	//R_RTC_Start(); 
//	SEC=intergerToBCD(sRTC.ucSeconds);
//	MIN=intergerToBCD(sRTC.ucMinutes);
//	HOUR=intergerToBCD(sRTC.ucHours);
//	DAY=intergerToBCD(sRTC.ucDate);
//	MONTH=intergerToBCD(sRTC.ucMonth);
//	YEAR=intergerToBCD(sRTC.ucYear);
}

//void sendRtcViaDebug(void)
//{
//	debugSendStr((UINT8*)"\r\nRTC -> ");
//	debugSendLong(sRTC.ucDate,2);
//	debugSendStr((UINT8*)"/");
//	debugSendLong(sRTC.ucMonth,2);
//	debugSendStr((UINT8*)"/");
//	debugSendLong(sRTC.ucYear,2);
//	debugSendStr((UINT8*)" ");
//	debugSendLong(sRTC.ucHours,2);
//	debugSendStr((UINT8*)":");
//	debugSendLong(sRTC.ucMinutes,2);
//	debugSendStr((UINT8*)":");
//	debugSendLong(sRTC.ucSeconds,2);
//}
//
UINT8 BCDToInteger(UINT8 ucNumber)
{
	UINT8 ucUpperNibble,ucLowerNibble;
	ucLowerNibble=ucNumber&0x0F;
	ucUpperNibble=ucNumber&0xF0;
	ucUpperNibble=ucUpperNibble>>4;
	return((ucUpperNibble*10)+ucLowerNibble);
}

UINT8 intergerToBCD(UINT8 ucNumber)
{
	UINT8 ucUpperNibble,ucLowerNibble;
	ucLowerNibble=ucNumber%10;
	ucUpperNibble=ucNumber/10;
	ucUpperNibble=ucUpperNibble<<4;
	return(ucUpperNibble|ucLowerNibble);
}

//UINT32 ucGetEpochTime()
//{
//	UINT32 ulStartEpochTime=1577836800;
//	UINT8 ucleapYearList[6]={20,24,28,32,36,40};
//	UINT8 ucDaysInMonth[13]={0,31,28,31,30,31,30,31,31,30,31,30,31};
//	UINT8 ucLeapYearAddition=0;
//	UINT32 ulDaysYears=0,ulDaysMonths=0,ulDays=0,ulSecondsToday;
//	UINT8 ucCntr=0;
//	UINT32 ulCalculatedEpochTime = 0;
//	for(ucCntr=0;ucCntr<6;ucCntr++)
//	{
//		if(sRTC.ucYear>=ucleapYearList[ucCntr])
//			ucLeapYearAddition++;
//	}
//		
//	if( (sRTC.ucYear==20) || (sRTC.ucYear==24) || (sRTC.ucYear==28) || (sRTC.ucYear==32)|| (sRTC.ucYear==36)|| (sRTC.ucYear==40))
//	{
//		if ((sRTC.ucMonth==2) && (sRTC.ucDate==29) )
//			ucLeapYearAddition-=1;
//		if(sRTC.ucMonth<2)
//			ucLeapYearAddition-=1;
//	}
//	ulDaysYears = (sRTC.ucYear -20);
//	for(ucCntr=1;ucCntr<sRTC.ucMonth;ucCntr++)
//	{
//		ulDaysMonths+=ucDaysInMonth[ucCntr];
//	}
//	ulDays 	= (sRTC.ucDate-1)+ucLeapYearAddition;
//	ulSecondsToday = ((UINT32)sRTC.ucHours*60*60)+((UINT32)sRTC.ucMinutes*60)+((UINT32)sRTC.ucSeconds);
//	
//	ulDaysYears =  ulDaysYears * 365 * 24 * 60 * 60;
//	ulDaysMonths = ulDaysMonths * 24 * 60 * 60;
//	ulDays = ulDays * 24 * 60 * 60;
//	ulCalculatedEpochTime = ulStartEpochTime + ulDaysYears + ulDaysMonths + ulDays + ulSecondsToday;
//	
//	//+5:30 for ist
//	ulCalculatedEpochTime =ulCalculatedEpochTime  - ((INT32)meter.PARA.FUTCOffsetSec*1);
//	
//	return  ulCalculatedEpochTime;
//}
//
//void incrementRTCDate()
//{
//	UINT8 ucDaysInMonth[13]={31,28,31,30,31,30,31,31,30,31,30,31};
//	
//	if(sRTC.ucYear%4==0)  
//       	{
//        	ucDaysInMonth[1]=29;     //February = 29 days for leap years
//        }
//	
//	if(sRTC.ucDate == ucDaysInMonth[sRTC.ucMonth-1] )
//	{
//		sRTC.ucDate=1;
//		sRTC.ucMonth++;
//		if(sRTC.ucMonth>12)
//		{
//			sRTC.ucMonth=1;
//			sRTC.ucYear++;
//		}
//		
//	}
//	else
//		sRTC.ucDate++;
//	
//	
//	
//	
//}


void getRTCFromNTPString(UINT8* puc)
{
	// puc → optional '"' then YYYY/MM/DD,HH:MM:SS±ZZ
	UINT16 uiYear;
	if(*puc == '"') puc++;

	uiYear         = ((UINT16)(puc[0]-'0'))*1000 + ((UINT16)(puc[1]-'0'))*100
	               + ((UINT16)(puc[2]-'0'))*10   + (puc[3]-'0');

	// Sanity: reject obviously wrong years (modem default clock pre-2024)
	if(uiYear < 2024 || uiYear > 2099) return;

	sRTC.ucYear    = (UINT8)(uiYear - 2000);
	sRTC.ucMonth   = (UINT8)(((puc[5]-'0'))*10  + (puc[6]-'0'));
	sRTC.ucDate    = (UINT8)(((puc[8]-'0'))*10  + (puc[9]-'0'));
	sRTC.ucHours   = (UINT8)(((puc[11]-'0'))*10 + (puc[12]-'0'));
	sRTC.ucMinutes = (UINT8)(((puc[14]-'0'))*10 + (puc[15]-'0'));
	sRTC.ucSeconds = (UINT8)(((puc[17]-'0'))*10 + (puc[18]-'0'));
	writeRTC();

	if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
	{
		debugSendStr((UINT8C*)"\r\nNTP RTC set : ");
		debugSendLong(sRTC.ucDate,2);   debugSendStr((UINT8C*)"/");
		debugSendLong(sRTC.ucMonth,2);  debugSendStr((UINT8C*)"/");
		debugSendLong(sRTC.ucYear,2);   debugSendStr((UINT8C*)" ");
		debugSendLong(sRTC.ucHours,2);  debugSendStr((UINT8C*)":");
		debugSendLong(sRTC.ucMinutes,2);debugSendStr((UINT8C*)":");
		debugSendLong(sRTC.ucSeconds,2);
	}
}


void getRTCFromEpochTimeString(UINT8* ucEpochSting,float fOffSet)
{
	
	UINT8 ucDaysInMonth[13]={31,28,31,30,31,30,31,31,30,31,30,31};

	
	
	
	UINT8 ucCntr=0;
	UINT8 ucTemp=0;
	UINT8 ucIsCurrentYearLeapYear=0;
	
	UINT32 ulEpochTime = 0;
	UINT32 ulEpochTimeMultiplier = 1;
	
	

	
	UINT32 ulNumberOfSeconds = 0;
	UINT32 ulNumberOfMinutes = 0;
	UINT32 ulNumberOfHours = 0;
	UINT32 ulNumberOfDays = 0;
	UINT32 ulNumberOfMonths = 0;
	UINT32 ulNumberOfYears = 0;
	UINT32 ulNumberOfLeapYears = 0;
	UINT32 ulCurrentDate=0;
	
	UINT32 ulTemp;
	UINT32 ulTempDays;
	
	UINT16 uiCurrentYear=1970;
	UINT8 ucCurrentMonth=0;
	
	UINT16 ucCurrentHours=0;
	UINT16 ucCurrentMinutes=0;
	UINT16 ucCurrentSeconds=0;
	
	
	
	
	ucCntr=10;
	while(ucCntr)
	{
		ucTemp = ucEpochSting[ucCntr-1];
		ucTemp = ucTemp - 0x30;
		ulEpochTime += ( ucTemp * (ulEpochTimeMultiplier) );
		ulEpochTimeMultiplier*=10;
		ucCntr--;
	}
	
	//ulEpochTime=ulEpochTime-ulStartEpochTime; //epoch from 2020
	ulEpochTime=ulEpochTime+(INT32)fOffSet;
	
	ulNumberOfSeconds = ulEpochTime % 60;
	ulEpochTime=ulEpochTime/60;
	
	ulNumberOfMinutes=ulEpochTime%60;
	ulEpochTime=ulEpochTime/60;
	
	ulNumberOfHours = ulEpochTime%24;
	ulEpochTime=ulEpochTime/24;
	
	
	ulNumberOfDays = ulEpochTime;
	ulNumberOfYears = 1970 + (ulNumberOfDays/365);
	
	for(ulTemp=1972;ulTemp<ulNumberOfYears;ulTemp=ulTemp+4)
	{
		 if(((ulTemp%4==0) && (ulTemp%100!=0)) || (ulTemp%400==0)) 
			ulNumberOfLeapYears++;
	}
	ulNumberOfYears = 1970+((ulNumberOfDays - ulNumberOfLeapYears)/365);
	ulCurrentDate = ((ulNumberOfDays - ulNumberOfLeapYears)%365)+1;
	
	
	if(((ulNumberOfYears%4==0) && (ulNumberOfYears%100!=0)) || (ulNumberOfYears%400==0))  
       	{
        	ucDaysInMonth[1]=29;     //February = 29 days for leap years
         	ucIsCurrentYearLeapYear = 1;    //if current year is leap, set indicator to 1 
        }
	else 
		ucDaysInMonth[1]=28; //February = 28 days for non-leap years 
	
	ulTempDays=0;
	for (ulNumberOfMonths=0 ; ulNumberOfMonths <= 11 ; ulNumberOfMonths++) //calculating current Month
	{
		if (ulCurrentDate <= ulTempDays) break; 
	   		ulTempDays = ulTempDays + ucDaysInMonth[ulNumberOfMonths];
	}

	ulTempDays = ulTempDays - ucDaysInMonth[ulNumberOfMonths-1]; //calculating current Date
	ulCurrentDate = ulCurrentDate  - ulTempDays;	
	
	
	
	sRTC.ucDate =(UINT8) ulCurrentDate;
	sRTC.ucMonth = (UINT8)ulNumberOfMonths;
	sRTC.ucYear =(UINT8) (ulNumberOfYears-2000);
	
	sRTC.ucHours = (UINT8)ulNumberOfHours;
	sRTC.ucMinutes = (UINT8)ulNumberOfMinutes;
	sRTC.ucSeconds = (UINT8)ulNumberOfSeconds;
	
	writeRTC();
	
	
	if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
	{
		debugSendStr((UINT8C*)"\r\ngetRTCFromEpochTimeString, str : ");		
		debugSendStr(ucEpochSting);
		debugSendStr((UINT8C*)", fOffSet : ");		
		debugSendFloat(fOffSet,6,2);
		
		sendRtcViaDebug();
		
	}

}




