#include "global.h"
#include "logger.h"
#include "global.h"
#include "iomap.h"
#include "delay.h"
#include "lowPower.h"
#include "analog.h"
#include "uart.h"
#include "eeprom.h"
#include "modem.h"
#include "memory.h"
#include "generalFunctions.h"
#include "lowpower.h"
#include "analog.h"
#include "clock.h"
#include "rtc.h"
#include "modbus.h"
#include "flash.h"
#include "memory.h"

#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"


SYSTEM system;

/* Per-alarm active-scan counter.  Increments each scan while alarm fires;
   reset to 0 when the alarm clears.  Capped at 65535 to prevent wrap. */
static UINT16 uiAlarmScanCount[ALARM_CONFIG_MAX];

/* Cert write state (Method 1: direct BT upload) */
static UINT16 uiCertWriteOffset = 0;
static UINT16 uiCertWriteTotal  = 0;

void checkIfItsTimeForDataTransmission(void)
{
	UINT16 uiTransFreqTimeMin=0;
	UINT16 uiStoredTimeMin=0;
	UINT16 uiCurrentTimeMin=0;
	UINT16 uiDiff;
	UINT8 ucLen;
	static UINT8 ucPreviousMinute=99;
	//readFromRTC();


	if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
	{
		debugSendStr((UINT8C*)"\r\n checkIfItsTimeForDataTransmission, sched = ");
		debugSendLong(meter.PARA.ucTxScheduleMode,2);

	}

	if(meter.PARA.ucTxScheduleMode==TX_SCHEDULE_MODE_FREQ) //frequency mode
	{
		ucLen=0;
		while(ucLen<4 && meter.PARA.ucTxFreqMinStr[ucLen]>='0' && meter.PARA.ucTxFreqMinStr[ucLen]<='9')
			ucLen++;
		uiTransFreqTimeMin = convAsciiIntToInt(meter.PARA.ucTxFreqMinStr, ucLen);
		if(uiTransFreqTimeMin==0)
			uiTransFreqTimeMin=60;
		if(system.uiTransmitTimerMinutes>=uiTransFreqTimeMin)
		{
			system.ucDataTransmitMaxdDurationMin=meter.PARA.ucMaxTranmissionInverwal;
			system.uiTransmitTimerMinutes=0;
		}

		if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
		{
			debugSendStr((UINT8C*)" ");
			debugSendLong(system.uiTransmitTimerMinutes,4);
			debugSendStr((UINT8C*)" of = ");
			debugSendLong(uiTransFreqTimeMin,4);
		}

	}
	else
	{
  		if(ucPreviousMinute==sRTC.ucMinutes)  //to avoid multiple events in the same minute 
			return;
		uiCurrentTimeMin=((UINT16)sRTC.ucHours*60)+ (sRTC.ucMinutes);
		uiStoredTimeMin = (convAsciiIntToInt(&meter.PARA.ucDataTransferInt1[0],2)*60)+(convAsciiIntToInt(&meter.PARA.ucDataTransferInt1[2],2));
		if(uiCurrentTimeMin==uiStoredTimeMin)
			system.ucDataTransmitMaxdDurationMin=meter.PARA.ucMaxTranmissionInverwal;
			
		uiStoredTimeMin = (convAsciiIntToInt(&meter.PARA.ucDataTransferInt2[0],2)*60)+(convAsciiIntToInt(&meter.PARA.ucDataTransferInt2[2],2));
		if(uiCurrentTimeMin==uiStoredTimeMin)
			system.ucDataTransmitMaxdDurationMin=meter.PARA.ucMaxTranmissionInverwal;
		
		uiStoredTimeMin = (convAsciiIntToInt(&meter.PARA.ucDataTransferInt3[0],2)*60)+(convAsciiIntToInt(&meter.PARA.ucDataTransferInt3[2],2));
		if(uiCurrentTimeMin==uiStoredTimeMin)
			system.ucDataTransmitMaxdDurationMin=meter.PARA.ucMaxTranmissionInverwal;
			
		uiStoredTimeMin = (convAsciiIntToInt(&meter.PARA.ucDataTransferInt4[0],2)*60)+(convAsciiIntToInt(&meter.PARA.ucDataTransferInt4[2],2));
		if(uiCurrentTimeMin==uiStoredTimeMin)
			system.ucDataTransmitMaxdDurationMin=meter.PARA.ucMaxTranmissionInverwal;
			
		uiStoredTimeMin = (convAsciiIntToInt(&meter.PARA.ucDataTransferInt5[0],2)*60)+(convAsciiIntToInt(&meter.PARA.ucDataTransferInt5[2],2));
		if(uiCurrentTimeMin==uiStoredTimeMin)
			system.ucDataTransmitMaxdDurationMin=meter.PARA.ucMaxTranmissionInverwal;
		
		ucPreviousMinute=sRTC.ucMinutes;
	}
}

void scanData(void)
{
	UINT8 ucChannelCounter=0;
	UINT8 ucAlarmCounter=0;
	UINT8 ucAlarmPersistanceCntr=0;
	UINT8 ucAlarmPersistanceCntrAlarm=0;
	UINT8 uiValueStatus=0;
	float fValue = 0;
	UINT8 ucStatusF=0;
	UINT8 ucFlagLogData=0;
	static UINT8 ucPulseAlarmFirstScan = 1;
	static F32   fPulseAlarmPrevValue[ALARM_CONFIG_MAX];
	F32 fAlarmCheckValue = 0;
	
	startADCModule();
	delayMs(2);
	getOnSupplyVolts();
	
	
	
	if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
	{
		debugSendStr((UINT8C*)"\r\nscanData, ");			
	}
	
	if(system.uiLogTimerSeconds>=meter.PARA.uiLoggingInterwalSec)
	{
		ucFlagLogData=1;
		system.uiLogTimerSeconds=0;
		
		if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
		{
			debugSendStr((UINT8C*)" : Save time");			
		}
		
	
	}
	else
	{
		if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
		{
			debugSendStr((UINT8C*)" : Not Save time, ");
			debugSendLong(system.uiLogTimerSeconds,5);
			debugSendStr((UINT8C*)" of ");
			debugSendLong(meter.PARA.uiLoggingInterwalSec,5);
		}	
	}
	
	
	for(ucChannelCounter=0;ucChannelCounter<meter.PARA.ucNoOfChannels;ucChannelCounter++)
	{
		if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
		{
			debugSendStr((UINT8C*)"\r\nChannel : ");
			debugSendLong(ucChannelCounter,3);
			debugSendStr((UINT8C*)"  , ");
			debugSendStr(channelConfig[ucChannelCounter].PARA.ucSensor);
			debugSendStr((UINT8C*)"  , ");
			debugSendStr(channelConfig[ucChannelCounter].PARA.ucMode);
		}
	
		
		if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucSensor,(UINT8*)"PRESSURE")==SUCCESS)
		{
			getPressureValue();
			fValue = (analog.fPressure*channelConfig[ucChannelCounter].PARA.fMultiplicationFactor)+channelConfig[ucChannelCounter].PARA.fOffset;
			if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucMode,(UINT8*)"SPOT")==SUCCESS)
			{
				channelConfig[ucChannelCounter].PARA.fValue=fValue;
			}
			else if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucMode,(UINT8*)"MAX")==SUCCESS)
			{
				if(fValue>channelConfig[ucChannelCounter].PARA.fMaxValue)
					channelConfig[ucChannelCounter].PARA.fMaxValue=fValue;
			}
			else if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucMode,(UINT8*)"MIN")==SUCCESS)
			{
				if((channelConfig[ucChannelCounter].PARA.fMinValue==0) || (fValue<channelConfig[ucChannelCounter].PARA.fMinValue))
					channelConfig[ucChannelCounter].PARA.fMinValue=fValue;
			}
			else
			{
				channelConfig[ucChannelCounter].PARA.fAvgValueCumulative+=fValue;
				channelConfig[ucChannelCounter].PARA.fAvgValueCounter++;
				channelConfig[ucChannelCounter].PARA.fValue=(channelConfig[ucChannelCounter].PARA.fAvgValueCumulative/channelConfig[ucChannelCounter].PARA.fAvgValueCounter);
			}
		}

		else if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucSensor,(UINT8*)"PULSE")==SUCCESS)
		{
			
			fValue = (system.ulPulseCounter*channelConfig[ucChannelCounter].PARA.fMultiplicationFactor)+channelConfig[ucChannelCounter].PARA.fOffset;
			
			if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucType,(UINT8*)"COUNT")==SUCCESS)
			{
				channelConfig[ucChannelCounter].PARA.fValue=fValue;
			}
			else	//flow
			{
				//readRTC();
				if(ucFlagLogData==1)
				{
					F32 fFlow = channelConfig[ucChannelCounter].PARA.fValue-channelConfig[ucChannelCounter].PARA.fAvgValueCumulative;
					F32 fDuration = ucGetEpochTime();
					fDuration = fDuration - channelConfig[ucChannelCounter].PARA.fAvgValueCounter;
					
					if(fDuration>10000)
						fDuration=0;
					
					fFlow=fFlow/1000;
					
					if( (fFlow<=0) || (fDuration<=0) )
						channelConfig[ucChannelCounter].PARA.fValue=0;
					else
						channelConfig[ucChannelCounter].PARA.fValue=fFlow/fDuration;				
					
					channelConfig[ucChannelCounter].PARA.fAvgValueCumulative=fValue;	//store previous pulse value
					channelConfig[ucChannelCounter].PARA.fAvgValueCounter=ucGetEpochTime(); //store previous time
					
					
				}
			}
			channelConfig[ucChannelCounter].PARA.ucStatusData=1;
		}
		else if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucSensor,(UINT8*)"4-20mA")==SUCCESS)
		{
			getCurrentValue();
			fValue = (analog.fCurrent*channelConfig[ucChannelCounter].PARA.fMultiplicationFactor)+channelConfig[ucChannelCounter].PARA.fOffset;
			if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucMode,(UINT8*)"SPOT")==SUCCESS)
			{
				channelConfig[ucChannelCounter].PARA.fValue=fValue;
			}
			else if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucMode,(UINT8*)"MAX")==SUCCESS)
			{
				if(fValue>channelConfig[ucChannelCounter].PARA.fMaxValue)
					channelConfig[ucChannelCounter].PARA.fMaxValue=fValue;
			}
			else if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucMode,(UINT8*)"MIN")==SUCCESS)
			{
				if((channelConfig[ucChannelCounter].PARA.fMinValue==0) || (fValue<channelConfig[ucChannelCounter].PARA.fMinValue))
					channelConfig[ucChannelCounter].PARA.fMinValue=fValue;
			}
			else
			{
				channelConfig[ucChannelCounter].PARA.fAvgValueCumulative+=fValue;
				channelConfig[ucChannelCounter].PARA.fAvgValueCounter++;
				channelConfig[ucChannelCounter].PARA.fValue=(channelConfig[ucChannelCounter].PARA.fAvgValueCumulative/channelConfig[ucChannelCounter].PARA.fAvgValueCounter);
			}
			channelConfig[ucChannelCounter].PARA.ucStatusData=1;
		}
		else if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucSensor,(UINT8*)"MODBUS_1")==SUCCESS)
		{
			if(ucFlagLogData==1)
			{
				fValue = 0;
				ucStatusF=1;
				while(ucStatusF)
				{
					R_WDT_Restart();
					processRS485Packet(&ucStatusF,
					modbusConfig[0].PARA.ucDataFormat,
					modbusConfig[0].PARA.ucDataType,
					modbusConfig[0].PARA.ucBaud,
					modbusConfig[0].PARA.ucDataBits,
					modbusConfig[0].PARA.ucParity,
					modbusConfig[0].PARA.ucStopBits,
					modbusConfig[0].PARA.uiTimeOutMs,
					modbusConfig[0].PARA.ucSlaveID,
					modbusConfig[0].PARA.ucFunctionCode,
					modbusConfig[0].PARA.uiRegisterID,
					&uiValueStatus, &fValue,2);
				}
				channelConfig[ucChannelCounter].PARA.ucStatusData=uiValueStatus;
				fValue = (fValue*channelConfig[ucChannelCounter].PARA.fMultiplicationFactor)+channelConfig[ucChannelCounter].PARA.fOffset;
				channelConfig[ucChannelCounter].PARA.fValue=fValue;
			}
		}
		else if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucSensor,(UINT8*)"MODBUS_2")==SUCCESS)
		{
			if(ucFlagLogData==1)
			{
				fValue = 0;
				ucStatusF=1;
				while(ucStatusF)
				{
					R_WDT_Restart();
					processRS485Packet(&ucStatusF,
					modbusConfig[1].PARA.ucDataFormat,
					modbusConfig[1].PARA.ucDataType,
					modbusConfig[1].PARA.ucBaud,
					modbusConfig[1].PARA.ucDataBits,
					modbusConfig[1].PARA.ucParity,
					modbusConfig[1].PARA.ucStopBits,
					modbusConfig[1].PARA.uiTimeOutMs,
					modbusConfig[1].PARA.ucSlaveID,
					modbusConfig[1].PARA.ucFunctionCode,
					modbusConfig[1].PARA.uiRegisterID,
					&uiValueStatus, &fValue, 2);
				}
				channelConfig[ucChannelCounter].PARA.ucStatusData=uiValueStatus;
				fValue = (fValue*channelConfig[ucChannelCounter].PARA.fMultiplicationFactor)+channelConfig[ucChannelCounter].PARA.fOffset;
				channelConfig[ucChannelCounter].PARA.fValue=fValue;
			}
		}
		else if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucSensor,(UINT8*)"MODBUS_3")==SUCCESS)
		{
			if(ucFlagLogData==1)
			{
				fValue = 0;
				ucStatusF=1;
				while(ucStatusF)
				{
					R_WDT_Restart();
					processRS485Packet(&ucStatusF,
					modbusConfig[2].PARA.ucDataFormat,
					modbusConfig[2].PARA.ucDataType,
					modbusConfig[2].PARA.ucBaud,
					modbusConfig[2].PARA.ucDataBits,
					modbusConfig[2].PARA.ucParity,
					modbusConfig[2].PARA.ucStopBits,
					modbusConfig[2].PARA.uiTimeOutMs,
					modbusConfig[2].PARA.ucSlaveID,
					modbusConfig[2].PARA.ucFunctionCode,
					modbusConfig[2].PARA.uiRegisterID,
					&uiValueStatus, &fValue, 2);
				}
				channelConfig[ucChannelCounter].PARA.ucStatusData=uiValueStatus;
				fValue = (fValue*channelConfig[ucChannelCounter].PARA.fMultiplicationFactor)+channelConfig[ucChannelCounter].PARA.fOffset;
				channelConfig[ucChannelCounter].PARA.fValue=fValue;
			}
		}
		else
		{
			channelConfig[ucChannelCounter].PARA.fValue=0;
			channelConfig[ucChannelCounter].PARA.ucStatusData=0;
		}
		
		if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
		{
			debugSendStr((UINT8C*)", Value : ");
			debugSendFloat(channelConfig[ucChannelCounter].PARA.fValue,5,3);
			debugSendStr((UINT8C*)", Stat : ");
			debugSendLong(channelConfig[ucChannelCounter].PARA.ucStatusData,2);
		}
		
		
		channelConfig[ucChannelCounter].PARA.ucStatucAlarm=0;
		
		//check for alarms
		for(ucAlarmCounter=0;ucAlarmCounter<meter.PARA.ucNoOfAlarms;ucAlarmCounter++)
		{
			if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
			{
				debugSendStr((UINT8C*)"\r\n     Check Alarm : ");
				debugSendLong(ucAlarmCounter,3);
			}
			
			if(alarmConfig[ucAlarmCounter].PARA.ucChannelID==(ucChannelCounter+1))
			{
				fAlarmCheckValue = channelConfig[ucChannelCounter].PARA.fValue;
				if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucSensor,(UINT8*)"PULSE")==SUCCESS &&
				   isStringsEqual(channelConfig[ucChannelCounter].PARA.ucType,(UINT8*)"COUNT")==SUCCESS)
				{
					if(ucPulseAlarmFirstScan)
					{
						fPulseAlarmPrevValue[ucAlarmCounter] = channelConfig[ucChannelCounter].PARA.fValue;
						continue;
					}
					fAlarmCheckValue = channelConfig[ucChannelCounter].PARA.fValue - fPulseAlarmPrevValue[ucAlarmCounter];
					fPulseAlarmPrevValue[ucAlarmCounter] = channelConfig[ucChannelCounter].PARA.fValue;
				}

				if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
				{
					debugSendStr((UINT8C*)", Ch : ");
					debugSendLong(ucChannelCounter,3);
					debugSendStr((UINT8C*)", ");
					debugSendStr(alarmConfig[ucAlarmCounter].PARA.ucType);
					debugSendStr((UINT8C*)", val 1=");
					debugSendFloat(alarmConfig[ucAlarmCounter].PARA.fAlarmVal1,5,2);
					debugSendStr((UINT8C*)", val 2=");
					debugSendFloat(alarmConfig[ucAlarmCounter].PARA.fAlarmVal2,5,2);
					debugSendStr((UINT8C*)"\r\n          checkPersistance ");
				}
				
				ucAlarmPersistanceCntrAlarm=0;
				alarmConfig[ucAlarmCounter].PARA.fPreviousValues[alarmConfig[ucAlarmCounter].PARA.ucPersistanceCounter]=fAlarmCheckValue;
				alarmConfig[ucAlarmCounter].PARA.ucPersistanceCounter++;
				if(alarmConfig[ucAlarmCounter].PARA.ucPersistanceCounter>alarmConfig[ucAlarmCounter].PARA.ucPersistanceOF)
					alarmConfig[ucAlarmCounter].PARA.ucPersistanceCounter=0;
					
					
				for(ucAlarmPersistanceCntr=0;ucAlarmPersistanceCntr<alarmConfig[ucAlarmCounter].PARA.ucPersistanceOF;ucAlarmPersistanceCntr++)
				{
					if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
					{
						debugSendStr((UINT8C*)", [");
						debugSendLong(ucAlarmPersistanceCntr,1);
						debugSendStr((UINT8C*)"] = ");
						debugSendFloat(alarmConfig[ucAlarmCounter].PARA.fPreviousValues[ucAlarmPersistanceCntr] ,5,2);
					}
					if(isStringsEqual(alarmConfig[ucAlarmCounter].PARA.ucType,(UINT8*)"UPPER")==SUCCESS)
					{
						if(alarmConfig[ucAlarmCounter].PARA.fPreviousValues[ucAlarmPersistanceCntr] > alarmConfig[ucAlarmCounter].PARA.fAlarmVal1)
						{
							if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
								debugSendStr((UINT8C*)" UP ");
							ucAlarmPersistanceCntrAlarm++;
						}
					}
					else if(isStringsEqual(alarmConfig[ucAlarmCounter].PARA.ucType,(UINT8*)"LOWER")==SUCCESS)
					{
						if(alarmConfig[ucAlarmCounter].PARA.fPreviousValues[ucAlarmPersistanceCntr] < alarmConfig[ucAlarmCounter].PARA.fAlarmVal1)
						{
							if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
								debugSendStr((UINT8C*)" LW ");
							ucAlarmPersistanceCntrAlarm++;
						}
					}
					else if(isStringsEqual(alarmConfig[ucAlarmCounter].PARA.ucType,(UINT8*)"BETWEEN")==SUCCESS)
					{
						if( 
							(alarmConfig[ucAlarmCounter].PARA.fPreviousValues[ucAlarmPersistanceCntr] > alarmConfig[ucAlarmCounter].PARA.fAlarmVal1) 
						     && (alarmConfig[ucAlarmCounter].PARA.fPreviousValues[ucAlarmPersistanceCntr] < alarmConfig[ucAlarmCounter].PARA.fAlarmVal2) 
						)
						{
							if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
								debugSendStr((UINT8C*)" BW ");
							ucAlarmPersistanceCntrAlarm++;
						}
					}
					else if(isStringsEqual(alarmConfig[ucAlarmCounter].PARA.ucType,(UINT8*)"OUTSIDE")==SUCCESS)
					{
						if( 
							(alarmConfig[ucAlarmCounter].PARA.fPreviousValues[ucAlarmPersistanceCntr] < alarmConfig[ucAlarmCounter].PARA.fAlarmVal1) 
						     || (alarmConfig[ucAlarmCounter].PARA.fPreviousValues[ucAlarmPersistanceCntr] > alarmConfig[ucAlarmCounter].PARA.fAlarmVal2) 
						)
						{
							if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
								debugSendStr((UINT8C*)" OT ");
							ucAlarmPersistanceCntrAlarm++;
						}
					}
					
				}
				
				
				if(ucAlarmPersistanceCntrAlarm>=alarmConfig[ucAlarmCounter].PARA.ucPersistanceOF)
				{
					/* ── Alarm active ── */
					if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
						debugSendStr((UINT8C*)" Alarm!! ");

					channelConfig[ucChannelCounter].PARA.ucStatucAlarm=1;

					if(uiAlarmScanCount[ucAlarmCounter] < 65535)
						uiAlarmScanCount[ucAlarmCounter]++;

					if(uiAlarmScanCount[ucAlarmCounter]==1)
					{
						/* First detection — log data and wake the transmit timer. */
						ucFlagLogData=1;
						system.ucDataTransmitMaxdDurationMin=meter.PARA.ucMaxTranmissionInverwal;
					}

					if(meter.PARA.ucAlertMobileNumber[0] != 0x00 && system.ucFlagSendSMSAlert==0)
					{
						if(uiAlarmScanCount[ucAlarmCounter]==1)
						{
							/* count==1: initial alert */
							system.ucSMSAlarmIndex  = ucAlarmCounter;
							system.fSMSAlarmValue   = fAlarmCheckValue;
							system.ucSMSAlarmSuffix = 0;
							system.ucFlagSendSMSAlert=1;
						}
						else if((uiAlarmScanCount[ucAlarmCounter] % 40)==1)
						{
							/* count==41,81,… : alarm continues */
							system.ucSMSAlarmIndex  = ucAlarmCounter;
							system.fSMSAlarmValue   = fAlarmCheckValue;
							system.ucSMSAlarmSuffix = 1;
							system.ucFlagSendSMSAlert=1;
						}
					}
				}
				else
				{
					/* ── Alarm not active this scan ── */
					if(uiAlarmScanCount[ucAlarmCounter] > 0)
					{
						/* Was alarming — now cleared. */
						uiAlarmScanCount[ucAlarmCounter]=0;
						if(meter.PARA.ucAlertMobileNumber[0] != 0x00 && system.ucFlagSendSMSAlert==0)
						{
							system.ucSMSAlarmIndex  = ucAlarmCounter;
							system.fSMSAlarmValue   = fAlarmCheckValue;
							system.ucSMSAlarmSuffix = 2;
							system.ucFlagSendSMSAlert=1;
						}
					}
				}	
				
			}
		}
		
		
		
	}
	ucPulseAlarmFirstScan = 0;
	if((ucFlagLogData==1) && (system.ucFlagRTCSynced==1))
	{
		//save data
		saveChannelDataToFlash();
		writeExtEEPROMLong(MEMORY_LOC_PULSE_CNTR,system.ulPulseCounter);
	}
	
}

void transmitData(void)
{
	#define STATUS_TRANSMIT_DATA_READ	0
	#define STATUS_TRANSMIT_DATA_TRANSMIT	1
	static UINT8 ucStatusTransmitData;
	static UINT8 ucNoOfPacketsBeingTranmitted=0;
	UINT8 ucModemProcessFlagF=0;
	
	switch(ucStatusTransmitData)
	{
		case STATUS_TRANSMIT_DATA_READ :

			ucNoOfPacketsBeingTranmitted=readDataToBeTransmittedFromEeprom(0,0);
			debugSendStr((UINT8C*)"\r\nTX READ: pkts=");
			debugSendLong(ucNoOfPacketsBeingTranmitted,3);
			debugSendStr((UINT8C*)" wr=");
			debugSendLong(dataStorage.PARA.ulPacketCounterWrite,5);
			debugSendStr((UINT8C*)" snd=");
			debugSendLong(dataStorage.PARA.ulPacketCounterSend,5);
			debugSendStr((UINT8C*)" buf[0]=");
			debugSendLong(uartModem.ucTraBuffer[0],3);
			if(ucNoOfPacketsBeingTranmitted==0)
			{
				system.ucDataTransmitMaxdDurationMin=0;
			}
			else
			{
				ucStatusTransmitData=STATUS_TRANSMIT_DATA_TRANSMIT;
			}
		break;

		case STATUS_TRANSMIT_DATA_TRANSMIT :
		{
			UINT32 ulPendingFiles;
			UINT8 ucTempBuffer[10];
			UINT8 ucTxSuccess;

			/* Safety guard: buf[0]==0 means buffer was cleared after the READ
			   state filled it (e.g. by powerUp() or a failed prior session).
			   Reset to READ so the payload is rebuilt before the next modem
			   attempt instead of sending AT+QHTTPPOST=0000. */
			if(uartModem.ucTraBuffer[0] == 0x00)
			{
				debugSendStr((UINT8C*)"\r\nTX XMIT: buf empty, re-reading");
				ucStatusTransmitData=STATUS_TRANSMIT_DATA_READ;
				break;
			}

			if(dataStorage.PARA.ulPacketCounterWrite >= dataStorage.PARA.ulPacketCounterSend)
				ulPendingFiles = dataStorage.PARA.ulPacketCounterWrite - dataStorage.PARA.ulPacketCounterSend;
			else
				ulPendingFiles = (dataStorage.PARA.ulMaxNoOfPacketsAllowed - dataStorage.PARA.ulPacketCounterSend)
				              + dataStorage.PARA.ulPacketCounterWrite;
			ucModemProcessFlagF=1;
			
			gprsTranferDataToServer4G(&ucModemProcessFlagF,
			meter.PARA.ucDataTransferMode,
			serverHttp.PARA.ucSerAdd,
			serverHttp.PARA.ucSerPath,
			serverHttp.PARA.ucSerAppName,
			serverHttp.PARA.ucSerPort,
			(UINT16)ulPendingFiles,
			serverMqtt.PARA.ucSerAdd,
			serverMqtt.PARA.ucSerPort,
			serverMqtt.PARA.ucSerUsername,
			serverMqtt.PARA.ucSerPassword,
			serverMqtt.PARA.ucTopicSubscribe,
			serverMqtt.PARA.ucTopicPublish,
			serverFtp.PARA.ucSerAdd,
			serverFtp.PARA.ucSerUserName,
			serverFtp.PARA.ucSerPassword,
			serverFtp.PARA.ucSerFilePath,
			serverFtp.PARA.ucSerPort,
			uartModem.ucTraBuffer);
			if(ucModemProcessFlagF==0)
			{
				ucTxSuccess = 0;
				if(meter.PARA.ucDataTransferMode==METER_DATA_TRANSFER_MODE_MQTT ||
				   meter.PARA.ucDataTransferMode==METER_DATA_TRANSFER_MODE_FTP)
				{
					ucTxSuccess = 1;
				}
				else if(getParameterFromJsonString(uartModem.ucRecvBuffer,(UINT8*)"STATUS",ucGeneralPurposeBuffer,15)==SUCCESS)
				{
					if(isStringsEqual(ucGeneralPurposeBuffer,(UINT8*)"SUCCESS")==SUCCESS)
						ucTxSuccess = 1;
				}
				if(ucTxSuccess)
				{
					dataStorage.PARA.ulPacketCounterSend += ucNoOfPacketsBeingTranmitted;
					if(dataStorage.PARA.ulPacketCounterSend >= dataStorage.PARA.ulMaxNoOfPacketsAllowed)
						dataStorage.PARA.ulPacketCounterSend -= dataStorage.PARA.ulMaxNoOfPacketsAllowed;
					writeExtEEPROMLong(MEMORY_LOC_DATA_STORAGE_NO_OF_SENT_PACKETS,dataStorage.PARA.ulPacketCounterSend);
					checkBufferForCommands(uartModem.ucRecvBuffer,UART_MODEM_REC_BUFFER_SIZE,1);
					system.ucDataTransmitMaxdDurationMin=meter.PARA.ucMaxTranmissionInverwal;
					ucGetEpochTime();
				}
				ucStatusTransmitData=STATUS_TRANSMIT_DATA_READ;
			}
			
		}
		break;
		
			
		default:
			ucStatusTransmitData=STATUS_TRANSMIT_DATA_READ;
		break;
	}
	
	
}

UINT8 readDataToBeTransmittedFromEeprom(UINT32 ulStartPacket, UINT32 ulNoOfPackets)
{
	UINT32 ulLocationF=0;
	UINT32 ulLocationStr=0;
	UINT32 ulPendingPackets=0;
	UINT32 ulPackertsToBeTransmitted=0;
	UINT8 ucChannelCounter=0;
	UINT8 ucPacketCounter=0;
	UINT32 ulEepromStartLocation=0;
	UINT32 ulEpochDate=0;
	UINT8 ucStatusF=0x00;
	F32 fValue=0;
	UINT32 ulReadStart=0;
	UINT8 ucTowerIdPayload[MEMORY_LOC_TOWER_ID_SIZE];
	
//	if(ulStartPacket>0)
//	{
//		
//	}
//	else if(dataStorage.PARA.ulPacketCounterSend>=dataStorage.PARA.ulPacketCounterWrite)
//	{
//		return 0;
//	}
//	
//	if(ulStartPacket>0)
//	{
//		ulPendingPackets =ulNoOfPackets;
//	}
//	else
//	{
//		ulStartPacket = dataStorage.PARA.ulPacketCounterSend;
//		ulPendingPackets = dataStorage.PARA.ulPacketCounterWrite - dataStorage.PARA.ulPacketCounterSend;
//	}
//	
//	
//	if( (flagsDebug.ucDebugAll==TRUE) || (flagsDebug.ucDebugNetwork==TRUE)  )
//	{
//		if(ulNoOfPackets==0)
//		{
//		debugSendStr((UINT8C*)"\r\nreadDataToBeTransmittedFromEeprom,ulPacketCounterWrite : ");
//		debugSendLong(ulStartPacket,5);
//		debugSendStr((UINT8C*)" ulPacketCounterSend : ");
//		debugSendLong(dataStorage.PARA.ulPacketCounterSend,5);
//		debugSendStr((UINT8C*)" Pending File : ");
//	        debugSendLong(ulPendingPackets,5);
//		}		
//	}
//	if(ulStartPacket>0)
//	{
//		ulPendingPackets =ulNoOfPackets;
//	}
//	else if(ulPendingPackets>meter.PARA.ucTransmitPacketsPerTransmission)		
//		ulPendingPackets=meter.PARA.ucTransmitPacketsPerTransmission;
	
	if(ulNoOfPackets > 0)
	{
		/* Explicit mode: app specified START + RECORDS (e.g. "last N" relay fetch).
		   Read ulNoOfPackets records from ulStartPacket, ignoring send counter. */
		ulReadStart = ulStartPacket;
		ulPendingPackets = ulNoOfPackets;
		if(ulPendingPackets > meter.PARA.ucTransmitPacketsPerTransmission)
			ulPendingPackets = meter.PARA.ucTransmitPacketsPerTransmission;
		if(ulReadStart + ulPendingPackets > dataStorage.PARA.ulMaxNoOfPacketsAllowed)
			ulPendingPackets = dataStorage.PARA.ulMaxNoOfPacketsAllowed - ulReadStart;
		if(ulPendingPackets == 0)
			return 0;
	}
	else
	{
		/* Normal unsent mode: read the next batch from the send counter.
		   Wrap-aware pending: write >= send -> pending = write-send
		                       write <  send -> pending = (MAX-send)+write  */
		ulReadStart = dataStorage.PARA.ulPacketCounterSend;
		if(dataStorage.PARA.ulPacketCounterWrite >= dataStorage.PARA.ulPacketCounterSend)
			ulPendingPackets = dataStorage.PARA.ulPacketCounterWrite - dataStorage.PARA.ulPacketCounterSend;
		else
			ulPendingPackets = (dataStorage.PARA.ulMaxNoOfPacketsAllowed - dataStorage.PARA.ulPacketCounterSend)
			              + dataStorage.PARA.ulPacketCounterWrite;
		if(ulPendingPackets == 0)
			return 0;
		/* Cap batch at the wrap boundary so the read address stays in range. */
		if(dataStorage.PARA.ulPacketCounterSend + ulPendingPackets > dataStorage.PARA.ulMaxNoOfPacketsAllowed)
			ulPendingPackets = dataStorage.PARA.ulMaxNoOfPacketsAllowed - dataStorage.PARA.ulPacketCounterSend;
		if(ulPendingPackets > meter.PARA.ucTransmitPacketsPerTransmission)
			ulPendingPackets = meter.PARA.ucTransmitPacketsPerTransmission;
	}
		
	fillBufferWithValue(uartModem.ucTraBuffer,UART_MODEM_TRA_BUFFER_SIZE,0x00);
		
	uartModem.ucTraBuffer[0]=0x00;
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"{",UART_MODEM_TRA_BUFFER_SIZE);
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"REQUEST_TYPE\":\"RT_DATA\",",UART_MODEM_TRA_BUFFER_SIZE);
	
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"ID\":\"",UART_MODEM_TRA_BUFFER_SIZE);
	getStrLength(uartModem.ucTraBuffer,&ulLocationF);
	intToArray(meter.PARA.ulMeterId,10,UART_MODEM_TRA_BUFFER_SIZE,&uartModem.ucTraBuffer[ulLocationF]);
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);
	
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"KEY\":\"",UART_MODEM_TRA_BUFFER_SIZE);
	concatStirngsToStr1(uartModem.ucTraBuffer,meter.PARA.ucMeterKey,UART_MODEM_TRA_BUFFER_SIZE);
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);
	
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"IMEI\":\"",UART_MODEM_TRA_BUFFER_SIZE);
	concatStirngsToStr1(uartModem.ucTraBuffer,modem.ucIMEINumber,UART_MODEM_TRA_BUFFER_SIZE);
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);
	
	
	
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"SS\":\"",UART_MODEM_TRA_BUFFER_SIZE);
	getStrLength(uartModem.ucTraBuffer,&ulLocationF);
	intToArray(modem.ucSignalStrength,3,UART_MODEM_TRA_BUFFER_SIZE,&uartModem.ucTraBuffer[ulLocationF]);
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);
	
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"BV\":\"",UART_MODEM_TRA_BUFFER_SIZE);
	getStrLength(uartModem.ucTraBuffer,&ulLocationF);
	floatToASCIIStr(analog.fBatteryVolts,2,2,UART_MODEM_TRA_BUFFER_SIZE,&uartModem.ucTraBuffer[ulLocationF]);
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);
	
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"STATUS\":\"",UART_MODEM_TRA_BUFFER_SIZE);
	getStrLength(uartModem.ucTraBuffer,&ulLocationF);
	intToArray(meter.PARA.ucAlarmStatus,2,UART_MODEM_TRA_BUFFER_SIZE,&uartModem.ucTraBuffer[ulLocationF]);
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);
		
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"SV\":\"",UART_MODEM_TRA_BUFFER_SIZE);
	getStrLength(uartModem.ucTraBuffer,&ulLocationF);
	intToArray(1,3,UART_MODEM_TRA_BUFFER_SIZE,&uartModem.ucTraBuffer[ulLocationF]);
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);
	
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"HV\":\"",UART_MODEM_TRA_BUFFER_SIZE);
	getStrLength(uartModem.ucTraBuffer,&ulLocationF);
	intToArray(1,3,UART_MODEM_TRA_BUFFER_SIZE,&uartModem.ucTraBuffer[ulLocationF]);
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);

	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"LAT\":\"",UART_MODEM_TRA_BUFFER_SIZE);
	concatStirngsToStr1(uartModem.ucTraBuffer,meter.PARA.ucLocationLatitude,UART_MODEM_TRA_BUFFER_SIZE);
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);

	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"LONG\":\"",UART_MODEM_TRA_BUFFER_SIZE);
	concatStirngsToStr1(uartModem.ucTraBuffer,meter.PARA.ucLocationLongitude,UART_MODEM_TRA_BUFFER_SIZE);
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);

	readExtEEPROMArray(MEMORY_LOC_TOWER_ID,ucTowerIdPayload,MEMORY_LOC_TOWER_ID_SIZE);
	ucTowerIdPayload[MEMORY_LOC_TOWER_ID_SIZE-1]=0x00;
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"TOWER\":\"",UART_MODEM_TRA_BUFFER_SIZE);
	concatStirngsToStr1(uartModem.ucTraBuffer,ucTowerIdPayload,UART_MODEM_TRA_BUFFER_SIZE);
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);

	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"STORED_DATA\":[",UART_MODEM_TRA_BUFFER_SIZE);
	
	for(ucPacketCounter=0;ucPacketCounter<ulPendingPackets;ucPacketCounter++)
	{
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"{",UART_MODEM_TRA_BUFFER_SIZE);
		
		ulEepromStartLocation=MEMORY_LOC_DATA_STORAGE_START +
		( (ulReadStart + ucPacketCounter)* dataStorage.PARA.ulSizeOfIndividualPacket);
		
		//readExtEEPROMArray((UINT16)ulEepromStartLocation,ucGeneralPurposeBuffer,(UINT16)dataStorage.PARA.ulSizeOfIndividualPacket);
		//readDataFromFlash(ulEepromStartLocation,ucGeneralPurposeBuffer,(UINT16)dataStorage.PARA.ulSizeOfIndividualPacket);
		flashReadCharMulti(ulEepromStartLocation,(UINT16)dataStorage.PARA.ulSizeOfIndividualPacket,  ucGeneralPurposeBuffer);
		ulLocationF=1;
		uConvert.ucArray[0]=ucGeneralPurposeBuffer[ulLocationF++];
		uConvert.ucArray[1]=ucGeneralPurposeBuffer[ulLocationF++];
		uConvert.ucArray[2]=ucGeneralPurposeBuffer[ulLocationF++];
		uConvert.ucArray[3]=ucGeneralPurposeBuffer[ulLocationF++];
		ulEpochDate=uConvert.ulLongVar;
		
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"DATE\":\"",UART_MODEM_TRA_BUFFER_SIZE);
		getStrLength(uartModem.ucTraBuffer,&ulLocationStr);
		intToArray(ulEpochDate,10,UART_MODEM_TRA_BUFFER_SIZE,&uartModem.ucTraBuffer[ulLocationStr]);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);
		
		
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"MEM_LOC\":\"",UART_MODEM_TRA_BUFFER_SIZE);
		getStrLength(uartModem.ucTraBuffer,&ulLocationStr);
		intToArray(ulReadStart+ucPacketCounter,5,UART_MODEM_TRA_BUFFER_SIZE,&uartModem.ucTraBuffer[ulLocationStr]);
		concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);
		
		for(ucChannelCounter=0;ucChannelCounter<meter.PARA.ucNoOfChannels;ucChannelCounter++)
		{
			ucStatusF=ucGeneralPurposeBuffer[ulLocationF++];
			uConvert.ucArray[0]=ucGeneralPurposeBuffer[ulLocationF++];
			uConvert.ucArray[1]=ucGeneralPurposeBuffer[ulLocationF++];
			uConvert.ucArray[2]=ucGeneralPurposeBuffer[ulLocationF++];
			uConvert.ucArray[3]=ucGeneralPurposeBuffer[ulLocationF++];
			fValue=uConvert.fFloatVar;
			
		
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"CH",UART_MODEM_TRA_BUFFER_SIZE);
			getStrLength(uartModem.ucTraBuffer,&ulLocationStr);
			intToArray(ucChannelCounter+1,1,UART_MODEM_TRA_BUFFER_SIZE,&uartModem.ucTraBuffer[ulLocationStr]);
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\":\"",UART_MODEM_TRA_BUFFER_SIZE);
			
			if(ucStatusF==1)
				concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"10",UART_MODEM_TRA_BUFFER_SIZE);
			else if(ucStatusF==2)
				concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"11",UART_MODEM_TRA_BUFFER_SIZE);
			else
				concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"00",UART_MODEM_TRA_BUFFER_SIZE);
			
			getStrLength(uartModem.ucTraBuffer,&ulLocationStr);
			floatHexToHexBytes(fValue,&uartModem.ucTraBuffer[ulLocationStr]);
			
			if(ucChannelCounter!=(meter.PARA.ucNoOfChannels-1))
				concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\",",UART_MODEM_TRA_BUFFER_SIZE);	
			else
				concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"\"",UART_MODEM_TRA_BUFFER_SIZE);
			
			
		}
			
		if(ucPacketCounter!=(ulPendingPackets-1))
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"},",UART_MODEM_TRA_BUFFER_SIZE);	
		else
			concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"}",UART_MODEM_TRA_BUFFER_SIZE);	
		
	}
	
	
	concatStirngsToStr1(uartModem.ucTraBuffer,(UINT8*)"]}",UART_MODEM_TRA_BUFFER_SIZE);	
	
	if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) && (ulStartPacket==0) )
	{
		if(ulNoOfPackets==0)
		{
			debugSendStr((UINT8C*)"\r\nRead packet, ulEepromStartLocation, lstpkt ");
			debugSendLong(ulEepromStartLocation,8);
		debugSendStr((UINT8C*)"\r\nRead Pkts : ");
		debugSendLong(ulPendingPackets,3);
		debugSendStr((UINT8C*)"\r\n");
		}
	}
	return ulPendingPackets;
	
}




void saveChannelDataToFlash()
{
	UINT32 ulEepromStartLocation=0;	
	UINT32 ulEpochTime=0;	
	UINT8 ucCntrLocation=0;
	UINT8 ucChannelCounter=0;
	UINT8 ucCntrF=0;
	UINT8 ucStatusF=0x00;
	
	readRTC();
	ulEpochTime=ucGetEpochTime();
	ulEepromStartLocation=MEMORY_LOC_DATA_STORAGE_START +
	+ (dataStorage.PARA.ulPacketCounterWrite * dataStorage.PARA.ulSizeOfIndividualPacket);
	
	ucGeneralPurposeBuffer[ucCntrLocation++]='#';
	uConvert.ulLongVar=ulEpochTime;
	
	ucGeneralPurposeBuffer[ucCntrLocation++]=uConvert.ucArray[0];
	ucGeneralPurposeBuffer[ucCntrLocation++]=uConvert.ucArray[1];
	ucGeneralPurposeBuffer[ucCntrLocation++]=uConvert.ucArray[2];
	ucGeneralPurposeBuffer[ucCntrLocation++]=uConvert.ucArray[3];
	
	
	for(ucChannelCounter=0;ucChannelCounter<meter.PARA.ucNoOfChannels;ucChannelCounter++)
	{
		if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucMode,(UINT8*)"MAX")==SUCCESS)
		{
			channelConfig[ucChannelCounter].PARA.fValue=channelConfig[ucChannelCounter].PARA.fMaxValue;
			channelConfig[ucChannelCounter].PARA.fMaxValue=0;
		}
		else if(isStringsEqual(channelConfig[ucChannelCounter].PARA.ucMode,(UINT8*)"MIN")==SUCCESS)
		{
			channelConfig[ucChannelCounter].PARA.fValue=channelConfig[ucChannelCounter].PARA.fMinValue;
			channelConfig[ucChannelCounter].PARA.fMinValue=0;
		}
		uConvert.fFloatVar=channelConfig[ucChannelCounter].PARA.fValue;

		ucStatusF=0x00;
		if(channelConfig[ucChannelCounter].PARA.ucStatusData==1)
			ucStatusF=1;
		if(channelConfig[ucChannelCounter].PARA.ucStatucAlarm==1)
			ucStatusF=2;
		ucGeneralPurposeBuffer[ucCntrLocation++]=ucStatusF;
			
		ucGeneralPurposeBuffer[ucCntrLocation++]=uConvert.ucArray[0];
		ucGeneralPurposeBuffer[ucCntrLocation++]=uConvert.ucArray[1];
		ucGeneralPurposeBuffer[ucCntrLocation++]=uConvert.ucArray[2];
		ucGeneralPurposeBuffer[ucCntrLocation++]=uConvert.ucArray[3];
		
		channelConfig[ucChannelCounter].PARA.fAvgValueCumulative=0;//CLEAR AVG CUMULTIVE VALUE
		channelConfig[ucChannelCounter].PARA.fAvgValueCounter=0;//CLEAR AVG COUNTER
	}
	
	//writeDataToFlash(ulEepromStartLocation,ucGeneralPurposeBuffer,ucCntrLocation);
	flashWriteCharMulti(ulEepromStartLocation,ucCntrLocation,  ucGeneralPurposeBuffer);
	fillBufferWithValue(ucGeneralPurposeBuffer,UART_MODEM_TRA_BUFFER_SIZE,0x00);
	//readDataFromFlash(ulEepromStartLocation,ucGeneralPurposeBuffer,ucGeneralPurposeBuffer);
	flashReadCharMulti(ulEepromStartLocation,(UINT16)dataStorage.PARA.ulSizeOfIndividualPacket,  ucGeneralPurposeBuffer);
	
	dataStorage.PARA.ulPacketCounterWrite++;
	
	if(dataStorage.PARA.ulPacketCounterWrite>=dataStorage.PARA.ulMaxNoOfPacketsAllowed)
	{
		/* Write pointer wraps: oldest slot is reused. The send pointer stays
		   where it is; the wrap-aware pending calculation in
		   readDataToBeTransmittedFromEeprom handles the crossed-pointer case. */
		dataStorage.PARA.ulPacketCounterWrite=0;
		if(dataStorage.PARA.ucFlashWrapped==0)
		{
			dataStorage.PARA.ucFlashWrapped=1;
			writeExtEEPROMChar(MEMORY_LOC_DATA_STORAGE_FLASH_WRAPPED, dataStorage.PARA.ucFlashWrapped);
		}
		debugSendStr((UINT8C*)"\rINFO: flash write pointer wrapped to 0");
	}
	writeExtEEPROMLong(MEMORY_LOC_DATA_STORAGE_NO_OF_WRITTEN_PACKETS,dataStorage.PARA.ulPacketCounterWrite);
	
	if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_NETWORK) )
	{

		
		debugSendStr((UINT8C*)"\r\nsaveChannelDataToFlash, ulEepromStartLocation ");
		debugSendLong(ulEepromStartLocation,8);
		sendRtcViaDebug();
		debugSendStr((UINT8C*)"\r\nulPacketCounterWrite ");
		debugSendLong(dataStorage.PARA.ulPacketCounterWrite,6);
		
		debugSendStr((UINT8C*)", ulEpochTime,  :  ");
		debugSendLong(ulEpochTime,10);
		
	}
}



void checkBufferForCommands(UINT8* pucBuffer, UINT16 uiBufferSize, UINT8 ucClearBuffer)
{
	UINT8 ucModemSplCommandPresent=0;
	UINT8 ucSystemConfigPresent=0;
	UINT8 ucServerConfigPresent=0;
	UINT8 ucMeterConfigPresent=0;
	UINT8 ucChannelConfigPresent=0;
	UINT8 ucAlarmConfigPresent=0;
	UINT8 ucModbusConfigPresent=0;
	
	
	UINT8 ucCntr;
	UINT16 uiTempF;
	UINT32 ulLength;
	
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"FACTORY_RESET",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		/* Clear the EEPROM-initialised marker so readStoredConfigs()
		   re-writes all factory defaults on the next call. */
		flagsUnit.PARA.ucEepromStatus = 0;
		writeExtEEPROMChar(MEMORY_LOC_FLAGS_UNIT_STATUS_EEPROM, 0);
		fillBufferWithValue(ucGeneralPurposeBuffer,MEMORY_LOC_TOWER_ID_SIZE,0x00);
		writeExtEEPROMArray(MEMORY_LOC_TOWER_ID,ucGeneralPurposeBuffer,MEMORY_LOC_TOWER_ID_SIZE);
		readStoredConfigs();
		btSendStr((UINT8C*)"{\"FACTORY_RESET\":\"OK\"}\r\n");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"INSTALLATION_STATE",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		flagsUnit.PARA.ucInstallationState =
			(ucGeneralPurposeBuffer[0]=='1') ? INSTALLATION_STATE_INSTALLED
			                                 : INSTALLATION_STATE_NOT_INSTALLED;
		writeExtEEPROMChar(MEMORY_LOC_FLAGS_UNIT_INSTALLATION_STATE,
		                   flagsUnit.PARA.ucInstallationState);
		btSendStr((UINT8C*)"{\"INSTALLATION_STATE\":\"OK\"}\r\n");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"EEPROM_RESET",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		flagsUnit.PARA.ucEepromStatus		='Y';
		flagsUnit.PARA.ucStatusRegistration	= 0;
		flagsUnit.PARA.ucStatusServerConfig	= 0;
		flagsUnit.PARA.ucStatusMeterConfig	= 0;
		flagsUnit.PARA.ucStatusChannelConfig	= 0;
		flagsUnit.PARA.ucStatusAlarmConfig	= 0;
		flagsUnit.PARA.ucModbusConfigStatus	= 0;
		writeExtEEPROMArray(MEMORY_LOC_FLAGS_UNIT,flagsUnit.ucArray,MEMORY_LOC_FLAGS_UNIT_SIZE);
		fillBufferWithValue(ucGeneralPurposeBuffer,MEMORY_LOC_TOWER_ID_SIZE,0x00);
		writeExtEEPROMArray(MEMORY_LOC_TOWER_ID,ucGeneralPurposeBuffer,MEMORY_LOC_TOWER_ID_SIZE);

		debugSendStr((UINT8C*)"\r\n  RESET EEPROM - starting config download");

		startUARTModem();
		startUARTRS485();
		system.ucFlagPowerUpSendData = 1;
		system.ucDataTransmitMaxdDurationMinExtWakeup = meter.PARA.ucMaxTranmissionInverwal ? meter.PARA.ucMaxTranmissionInverwal : 10;
		system.ucFlagPowerStatus = LOGGER_STATUS_FULL_OPERATION;
	}
	
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"UTC",ucGeneralPurposeBuffer,15)==SUCCESS)
	{
		getRTCFromEpochTimeString(ucGeneralPurposeBuffer,meter.PARA.fUTCOffsetSec);
		system.ucFlagRTCSynced=1;
	}
	
	
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CONFIG_UNIT",ucGeneralPurposeBuffer,15)==SUCCESS)
	{
		
		flagsUnit.PARA.ucStatusServerConfig	= 0;
		flagsUnit.PARA.ucStatusMeterConfig	= 0;
		flagsUnit.PARA.ucStatusChannelConfig	= 0;
		flagsUnit.PARA.ucStatusAlarmConfig	= 0;
		flagsUnit.PARA.ucModbusConfigStatus	= 0;
		writeExtEEPROMArray(MEMORY_LOC_FLAGS_UNIT,flagsUnit.ucArray,MEMORY_LOC_FLAGS_UNIT_SIZE);
		
		debugSendStr((UINT8C*)"\r\n CONFIG_UNIT ");
	}
	
	
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"FILE_INFO",ucGeneralPurposeBuffer,15)==SUCCESS)
	{
		btSendStr((UINT8C*)"{\"SAVE_CNTR\":\"");
		btSendLongAuto(dataStorage.PARA.ulPacketCounterWrite);
		btSendStr((UINT8C*)"\",\"SENT_CNTR\":\"");
		btSendLongAuto(dataStorage.PARA.ulPacketCounterSend);
		btSendStr((UINT8C*)"\",\"MAX_REC\":\"");
		btSendLongAuto(dataStorage.PARA.ulMaxNoOfPacketsAllowed);
		btSendStr((UINT8C*)"\",\"WRAPPED\":\"");
		btSendLongAuto(dataStorage.PARA.ucFlashWrapped);
		btSendStr((UINT8C*)"\"}\r\n");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"GET_CONFIG",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		btSendStr((UINT8C*)"{\"METER_SLNO\":\"");
		btSendStrJsonSafe(meter.PARA.ucMeterSlno);
		btSendStr((UINT8C*)"\",\"MOBILE_1\":\"");
		btSendStrJsonSafe(meter.PARA.ucAlertMobileNumber);
		btSendStr((UINT8C*)"\",\"HTTP_SERVER_ADD\":\"");
		btSendStrJsonSafe(serverHttp.PARA.ucSerAdd);
		btSendStr((UINT8C*)"\",\"HTTP_SERVER_PATH\":\"");
		btSendStrJsonSafe(serverHttp.PARA.ucSerPath);
		btSendStr((UINT8C*)"\",\"HTTP_APP\":\"");
		btSendStrJsonSafe(serverHttp.PARA.ucSerAppName);
		btSendStr((UINT8C*)"\",\"HTTP_SERVER_PORT\":\"");
		btSendStrJsonSafe(serverHttp.PARA.ucSerPort);
		btSendStr((UINT8C*)"\",\"FTP_SERVER_ADD\":\"");
		btSendStrJsonSafe(serverFtp.PARA.ucSerAdd);
		btSendStr((UINT8C*)"\",\"FTP_SERVER_USERNAME\":\"");
		btSendStrJsonSafe(serverFtp.PARA.ucSerUserName);
		btSendStr((UINT8C*)"\",\"FTP_SERVER_PASSWORD\":\"");
		btSendStrJsonSafe(serverFtp.PARA.ucSerPassword);
		btSendStr((UINT8C*)"\",\"FTP_SERVER_FILEPATH\":\"");
		btSendStrJsonSafe(serverFtp.PARA.ucSerFilePath);
		btSendStr((UINT8C*)"\",\"FTP_SERVER_PORT\":\"");
		btSendStrJsonSafe(serverFtp.PARA.ucSerPort);
		btSendStr((UINT8C*)"\",\"MQTT_SERVER\":\"");
		btSendStrJsonSafe(serverMqtt.PARA.ucSerAdd);
		btSendStr((UINT8C*)"\",\"MQTT_USERNAME\":\"");
		btSendStrJsonSafe(serverMqtt.PARA.ucSerUsername);
		btSendStr((UINT8C*)"\",\"MQTT_PASSWORD\":\"");
		btSendStrJsonSafe(serverMqtt.PARA.ucSerPassword);
		btSendStr((UINT8C*)"\",\"MQTT_PUBLISH\":\"");
		btSendStrJsonSafe(serverMqtt.PARA.ucTopicPublish);
		btSendStr((UINT8C*)"\",\"MQTT_SUBSCRIBE\":\"");
		btSendStrJsonSafe(serverMqtt.PARA.ucTopicSubscribe);
		btSendStr((UINT8C*)"\",\"MQTT_PORT\":\"");
		btSendStrJsonSafe(serverMqtt.PARA.ucSerPort);
		btSendStr((UINT8C*)"\"}\r\n");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"GET_UNIT_PROFILE",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		UINT8 ucNumBuf[20];
		UINT8 ucD;
		btSendStr((UINT8C*)"{\"METER_SLNO\":\"");
		btSendStrJsonSafe(meter.PARA.ucMeterSlno);
		btSendStr((UINT8C*)"\",\"METER_KEY\":\"");
		btSendStrJsonSafe(meter.PARA.ucMeterKey);
		btSendStr((UINT8C*)"\",\"METER_ID\":\"");
		ucD=getNoOfDigits(meter.PARA.ulMeterId); if(ucD==0)ucD=1;
		intToASCIIStr(meter.PARA.ulMeterId,ucD,20,ucNumBuf); ucNumBuf[19]=0;
		btSendStr(ucNumBuf);
		btSendStr((UINT8C*)"\",\"LAT\":\"");
		btSendStrJsonSafe(meter.PARA.ucLocationLatitude);
		btSendStr((UINT8C*)"\",\"LONG\":\"");
		btSendStrJsonSafe(meter.PARA.ucLocationLongitude);
		btSendStr((UINT8C*)"\",\"DEV_MOBILE\":\"");
		btSendStrJsonSafe(meter.PARA.ucDeviceMobileNumber);
		btSendStr((UINT8C*)"\",\"MOBILE_1\":\"");
		btSendStrJsonSafe(meter.PARA.ucAlertMobileNumber);
		btSendStr((UINT8C*)"\",\"MOBILE_2\":\"");
		btSendStrJsonSafe(ucAlertMobileNumber2);
		btSendStr((UINT8C*)"\",\"MOBILE_3\":\"");
		btSendStrJsonSafe(ucAlertMobileNumber3);
		btSendStr((UINT8C*)"\",\"IMEI\":\"");
		btSendStrJsonSafe(modem.ucIMEINumber);
		btSendStr((UINT8C*)"\"}\r\n");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"GET_SERVER_CFG",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		UINT8 ucNumBuf[20];
		UINT8 ucD;
		btSendStr((UINT8C*)"{\"ACQ_MODE\":\"");
		ucD=getNoOfDigits((UINT32)meter.PARA.ucDataTransferMode); if(ucD==0)ucD=1;
		intToASCIIStr((UINT32)meter.PARA.ucDataTransferMode,ucD,20,ucNumBuf); ucNumBuf[19]=0;
		btSendStr(ucNumBuf);
		btSendStr((UINT8C*)"\",\"HTTP_SERVER_ADD\":\"");
		btSendStrJsonSafe(serverHttp.PARA.ucSerAdd);
		btSendStr((UINT8C*)"\",\"HTTP_SERVER_PATH\":\"");
		btSendStrJsonSafe(serverHttp.PARA.ucSerPath);
		btSendStr((UINT8C*)"\",\"HTTP_APP\":\"");
		btSendStrJsonSafe(serverHttp.PARA.ucSerAppName);
		btSendStr((UINT8C*)"\",\"HTTP_SERVER_PORT\":\"");
		btSendStrJsonSafe(serverHttp.PARA.ucSerPort);
		btSendStr((UINT8C*)"\",\"UDP_SERVER\":\"");
		btSendStrJsonSafe(serverUdp.PARA.ucSerAdd);
		btSendStr((UINT8C*)"\",\"UDP_PORT\":\"");
		btSendStrJsonSafe(serverUdp.PARA.ucSerPort);
		btSendStr((UINT8C*)"\",\"FTP_SERVER_ADD\":\"");
		btSendStrJsonSafe(serverFtp.PARA.ucSerAdd);
		btSendStr((UINT8C*)"\",\"FTP_SERVER_USERNAME\":\"");
		btSendStrJsonSafe(serverFtp.PARA.ucSerUserName);
		btSendStr((UINT8C*)"\",\"FTP_SERVER_PASSWORD\":\"");
		btSendStrJsonSafe(serverFtp.PARA.ucSerPassword);
		btSendStr((UINT8C*)"\",\"FTP_SERVER_FILEPATH\":\"");
		btSendStrJsonSafe(serverFtp.PARA.ucSerFilePath);
		btSendStr((UINT8C*)"\",\"FTP_SERVER_PORT\":\"");
		btSendStrJsonSafe(serverFtp.PARA.ucSerPort);
		btSendStr((UINT8C*)"\",\"MQTT_SERVER\":\"");
		btSendStrJsonSafe(serverMqtt.PARA.ucSerAdd);
		btSendStr((UINT8C*)"\",\"MQTT_USERNAME\":\"");
		btSendStrJsonSafe(serverMqtt.PARA.ucSerUsername);
		btSendStr((UINT8C*)"\",\"MQTT_PASSWORD\":\"");
		btSendStrJsonSafe(serverMqtt.PARA.ucSerPassword);
		btSendStr((UINT8C*)"\",\"MQTT_PUBLISH\":\"");
		btSendStrJsonSafe(serverMqtt.PARA.ucTopicPublish);
		btSendStr((UINT8C*)"\",\"MQTT_SUBSCRIBE\":\"");
		btSendStrJsonSafe(serverMqtt.PARA.ucTopicSubscribe);
		btSendStr((UINT8C*)"\",\"MQTT_PORT\":\"");
		btSendStrJsonSafe(serverMqtt.PARA.ucSerPort);
		btSendStr((UINT8C*)"\"}\r\n");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"GET_DEVICE_CFG",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		UINT8 ucNumBuf[20];
		UINT8 ucD;
		btSendStr((UINT8C*)"{\"SCAN_INT\":\"");
		ucD=getNoOfDigits((UINT32)(UINT16)meter.PARA.uiScanningInterwalSec); if(ucD==0)ucD=1;
		intToASCIIStr((UINT32)(UINT16)meter.PARA.uiScanningInterwalSec,ucD,20,ucNumBuf); ucNumBuf[19]=0;
		btSendStr(ucNumBuf);
		btSendStr((UINT8C*)"\",\"LOG_INT\":\"");
		ucD=getNoOfDigits((UINT32)(UINT16)(meter.PARA.uiLoggingInterwalSec/60)); if(ucD==0)ucD=1;
		intToASCIIStr((UINT32)(UINT16)(meter.PARA.uiLoggingInterwalSec/60),ucD,20,ucNumBuf); ucNumBuf[19]=0;
		btSendStr(ucNumBuf);
		btSendStr((UINT8C*)"\",\"TX_SCHED\":\"");
		ucD=getNoOfDigits((UINT32)meter.PARA.ucTxScheduleMode); if(ucD==0)ucD=1;
		intToASCIIStr((UINT32)meter.PARA.ucTxScheduleMode,ucD,20,ucNumBuf); ucNumBuf[19]=0;
		btSendStr(ucNumBuf);
		btSendStr((UINT8C*)"\",\"TX_FREQ\":\"");
		btSendStrJsonSafe(meter.PARA.ucTxFreqMinStr);
		btSendStr((UINT8C*)"\",\"TX_T1\":\"");
		btSendStrJsonSafe(meter.PARA.ucDataTransferInt1);
		btSendStr((UINT8C*)"\",\"TX_T2\":\"");
		btSendStrJsonSafe(meter.PARA.ucDataTransferInt2);
		btSendStr((UINT8C*)"\",\"TX_T3\":\"");
		btSendStrJsonSafe(meter.PARA.ucDataTransferInt3);
		btSendStr((UINT8C*)"\",\"TX_T4\":\"");
		btSendStrJsonSafe(meter.PARA.ucDataTransferInt4);
		btSendStr((UINT8C*)"\",\"TX_T5\":\"");
		btSendStrJsonSafe(meter.PARA.ucDataTransferInt5);
		btSendStr((UINT8C*)"\",\"MOBILE_1\":\"");
		btSendStrJsonSafe(meter.PARA.ucAlertMobileNumber);
		btSendStr((UINT8C*)"\",\"MOBILE_2\":\"");
		btSendStrJsonSafe(ucAlertMobileNumber2);
		btSendStr((UINT8C*)"\",\"MOBILE_3\":\"");
		btSendStrJsonSafe(ucAlertMobileNumber3);
		btSendStr((UINT8C*)"\",\"MAX_TX_MIN\":\"");
		ucD=getNoOfDigits((UINT32)meter.PARA.ucMaxTranmissionInverwal); if(ucD==0)ucD=1;
		intToASCIIStr((UINT32)meter.PARA.ucMaxTranmissionInverwal,ucD,20,ucNumBuf); ucNumBuf[19]=0;
		btSendStr(ucNumBuf);
		btSendStr((UINT8C*)"\",\"MAX_PKTS\":\"");
		ucD=getNoOfDigits((UINT32)meter.PARA.ucTransmitPacketsPerTransmission); if(ucD==0)ucD=1;
		intToASCIIStr((UINT32)meter.PARA.ucTransmitPacketsPerTransmission,ucD,20,ucNumBuf); ucNumBuf[19]=0;
		btSendStr(ucNumBuf);
		btSendStr((UINT8C*)"\",\"USE_TLS\":\"");
		ucD=getNoOfDigits((UINT32)meter.PARA.ucUseTLS); if(ucD==0)ucD=1;
		intToASCIIStr((UINT32)meter.PARA.ucUseTLS,ucD,20,ucNumBuf); ucNumBuf[19]=0;
		btSendStr(ucNumBuf);
		btSendStr((UINT8C*)"\",\"INST_STATE\":\"");
		ucD=getNoOfDigits((UINT32)flagsUnit.PARA.ucInstallationState); if(ucD==0)ucD=1;
		intToASCIIStr((UINT32)flagsUnit.PARA.ucInstallationState,ucD,20,ucNumBuf); ucNumBuf[19]=0;
		btSendStr(ucNumBuf);
		btSendStr((UINT8C*)"\",\"RTC_SYNCED\":\"");
		ucNumBuf[0] = '0' + (system.ucFlagRTCSynced ? 1 : 0);
		ucNumBuf[1] = 0;
		btSendStr(ucNumBuf);
		btSendStr((UINT8C*)"\"}\r\n");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"GET_MODBUS_CFG",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		UINT8 ucN;
		UINT8 ucNumBuf[20];
		UINT8 ucD;
		btSendStr((UINT8C*)"{\"MB\":[");
		for(ucN=0; ucN<MODBUS_CONFIG_MAX; ucN++)
		{
			if(ucN>0) btSendStr((UINT8C*)",");
			btSendStr((UINT8C*)"{\"SLV\":\"");
			ucD=getNoOfDigits((UINT32)modbusConfig[ucN].PARA.ucSlaveID); if(ucD==0)ucD=1;
			intToASCIIStr((UINT32)modbusConfig[ucN].PARA.ucSlaveID,ucD,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"FC\":\"");
			ucD=getNoOfDigits((UINT32)modbusConfig[ucN].PARA.ucFunctionCode); if(ucD==0)ucD=1;
			intToASCIIStr((UINT32)modbusConfig[ucN].PARA.ucFunctionCode,ucD,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"DTYPE\":\"");
			ucD=getNoOfDigits((UINT32)modbusConfig[ucN].PARA.ucDataType); if(ucD==0)ucD=1;
			intToASCIIStr((UINT32)modbusConfig[ucN].PARA.ucDataType,ucD,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"DFMT\":\"");
			ucD=getNoOfDigits((UINT32)modbusConfig[ucN].PARA.ucDataFormat); if(ucD==0)ucD=1;
			intToASCIIStr((UINT32)modbusConfig[ucN].PARA.ucDataFormat,ucD,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"BAUD\":\"");
			ucD=getNoOfDigits((UINT32)modbusConfig[ucN].PARA.ucBaud); if(ucD==0)ucD=1;
			intToASCIIStr((UINT32)modbusConfig[ucN].PARA.ucBaud,ucD,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"DBITS\":\"");
			ucD=getNoOfDigits((UINT32)modbusConfig[ucN].PARA.ucDataBits); if(ucD==0)ucD=1;
			intToASCIIStr((UINT32)modbusConfig[ucN].PARA.ucDataBits,ucD,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"SBITS\":\"");
			ucD=getNoOfDigits((UINT32)modbusConfig[ucN].PARA.ucStopBits); if(ucD==0)ucD=1;
			intToASCIIStr((UINT32)modbusConfig[ucN].PARA.ucStopBits,ucD,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"PAR\":\"");
			ucD=getNoOfDigits((UINT32)modbusConfig[ucN].PARA.ucParity); if(ucD==0)ucD=1;
			intToASCIIStr((UINT32)modbusConfig[ucN].PARA.ucParity,ucD,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"REG\":\"");
			ucD=getNoOfDigits((UINT32)modbusConfig[ucN].PARA.uiRegisterID); if(ucD==0)ucD=1;
			intToASCIIStr((UINT32)modbusConfig[ucN].PARA.uiRegisterID,ucD,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"TO\":\"");
			ucD=getNoOfDigits((UINT32)modbusConfig[ucN].PARA.uiTimeOutMs); if(ucD==0)ucD=1;
			intToASCIIStr((UINT32)modbusConfig[ucN].PARA.uiTimeOutMs,ucD,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\"}");
		}
		btSendStr((UINT8C*)"]}\r\n");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"GET_CHANNEL_CFG",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		UINT8 ucN;
		UINT8 ucNumBuf[20];
		UINT8 ucD;
		btSendStr((UINT8C*)"{\"NO_CHANNELS\":\"");
		ucD=getNoOfDigits((UINT32)meter.PARA.ucNoOfChannels); if(ucD==0)ucD=1;
		intToASCIIStr((UINT32)meter.PARA.ucNoOfChannels,ucD,20,ucNumBuf); ucNumBuf[19]=0;
		btSendStr(ucNumBuf);
		btSendStr((UINT8C*)"\",\"CH\":[");
		for(ucN=0; ucN<CHANNEL_CONFIG_MAX && ucN<meter.PARA.ucNoOfChannels; ucN++)
		{
			if(ucN>0) btSendStr((UINT8C*)",");
			btSendStr((UINT8C*)"{\"SENSOR\":\"");
			btSendStrJsonSafe(channelConfig[ucN].PARA.ucSensor);
			btSendStr((UINT8C*)"\",\"TYPE\":\"");
			btSendStrJsonSafe(channelConfig[ucN].PARA.ucType);
			btSendStr((UINT8C*)"\",\"MODE\":\"");
			btSendStrJsonSafe(channelConfig[ucN].PARA.ucMode);
			btSendStr((UINT8C*)"\",\"MUL\":\"");
			floatToASCIIStr(channelConfig[ucN].PARA.fMultiplicationFactor,6,4,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"OFFSET\":\"");
			floatToASCIIStr(channelConfig[ucN].PARA.fOffset,6,4,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"MAX\":\"");
			floatToASCIIStr(channelConfig[ucN].PARA.fConfigMaxValue,6,4,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\"}");
		}
		btSendStr((UINT8C*)"]}\r\n");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"GET_ALARM_CFG",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		UINT8 ucN;
		UINT8 ucNumBuf[20];
		UINT8 ucD;
		btSendStr((UINT8C*)"{\"NO_ALARMS\":\"");
		ucD=getNoOfDigits((UINT32)meter.PARA.ucNoOfAlarms); if(ucD==0)ucD=1;
		intToASCIIStr((UINT32)meter.PARA.ucNoOfAlarms,ucD,20,ucNumBuf); ucNumBuf[19]=0;
		btSendStr(ucNumBuf);
		btSendStr((UINT8C*)"\",\"AL\":[");
		for(ucN=0; ucN<ALARM_CONFIG_MAX && ucN<meter.PARA.ucNoOfAlarms; ucN++)
		{
			if(ucN>0) btSendStr((UINT8C*)",");
			btSendStr((UINT8C*)"{\"CH\":\"");
			ucD=getNoOfDigits((UINT32)alarmConfig[ucN].PARA.ucChannelID); if(ucD==0)ucD=1;
			intToASCIIStr((UINT32)alarmConfig[ucN].PARA.ucChannelID,ucD,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"TYPE\":\"");
			btSendStrJsonSafe(alarmConfig[ucN].PARA.ucType);
			btSendStr((UINT8C*)"\",\"V1\":\"");
			floatToASCIIStr(alarmConfig[ucN].PARA.fAlarmVal1,6,4,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"V2\":\"");
			floatToASCIIStr(alarmConfig[ucN].PARA.fAlarmVal2,6,4,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"HYS\":\"");
			floatToASCIIStr(alarmConfig[ucN].PARA.fHysterysis,6,4,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"PER\":\"");
			ucD=getNoOfDigits((UINT32)alarmConfig[ucN].PARA.ucPersistance); if(ucD==0)ucD=1;
			intToASCIIStr((UINT32)alarmConfig[ucN].PARA.ucPersistance,ucD,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\",\"POF\":\"");
			ucD=getNoOfDigits((UINT32)alarmConfig[ucN].PARA.ucPersistanceOF); if(ucD==0)ucD=1;
			intToASCIIStr((UINT32)alarmConfig[ucN].PARA.ucPersistanceOF,ucD,20,ucNumBuf); ucNumBuf[19]=0;
			btSendStr(ucNumBuf);
			btSendStr((UINT8C*)"\"}");
		}
		btSendStr((UINT8C*)"]}\r\n");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"SEND_DATA",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		UINT16 uiStartRecord=0;
		UINT16 uiNoOFRecords=0;
		if(getParameterFromJsonString(pucBuffer,(UINT8*)"START",ucGeneralPurposeBuffer,10)==SUCCESS)
		{
			ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
			uiStartRecord =  uConvert.uiIntVar;
			debugSendStr((UINT8C*)"\r\n  Start Rec : ");
			debugSendLongAuto(uiStartRecord);
			if(getParameterFromJsonString(pucBuffer,(UINT8*)"RECORDS",ucGeneralPurposeBuffer,10)==SUCCESS)
			{
				ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
				uiNoOFRecords =  uConvert.uiIntVar;
				debugSendStr((UINT8C*)"\r\n No Of Rec : ");
				debugSendLongAuto(uiNoOFRecords);
				readDataToBeTransmittedFromEeprom(uiStartRecord,uiNoOFRecords);
				btSendStr(uartModem.ucTraBuffer);
				btSendStr((UINT8C*)"\r\n");

			}
			
		}
		
		
		
	}

	/* ADV_SENT: advance the send counter by N records without GPRS transmission.
	   Used by the app offline relay feature to mark BT-retrieved records as sent.
	   Value is a 4-digit uppercase hex count, e.g. "0005" = advance by 5. */
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"ADV_SENT",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		UINT16 uiAdvCount;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		uiAdvCount = (UINT16)uConvert.ulLongVar;
		if(uiAdvCount > 0)
		{
			dataStorage.PARA.ulPacketCounterSend += uiAdvCount;
			if(dataStorage.PARA.ulPacketCounterSend >= dataStorage.PARA.ulMaxNoOfPacketsAllowed)
				dataStorage.PARA.ulPacketCounterSend -= dataStorage.PARA.ulMaxNoOfPacketsAllowed;
			writeExtEEPROMLong(MEMORY_LOC_DATA_STORAGE_NO_OF_SENT_PACKETS, dataStorage.PARA.ulPacketCounterSend);
		}
		debugSendStr((UINT8C*)"\rADV_SENT: ulPacketCounterSend = ");
		debugSendLong(dataStorage.PARA.ulPacketCounterSend, 6);
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DELETE_DATA_RECORDS",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		dataStorage.PARA.ulPacketCounterWrite = 0;
		dataStorage.PARA.ulPacketCounterSend  = 0;
		dataStorage.PARA.ucFlashWrapped       = 0;
		writeExtEEPROMLong(MEMORY_LOC_DATA_STORAGE_NO_OF_WRITTEN_PACKETS, 0);
		writeExtEEPROMLong(MEMORY_LOC_DATA_STORAGE_NO_OF_SENT_PACKETS, 0);
		writeExtEEPROMChar(MEMORY_LOC_DATA_STORAGE_FLASH_WRAPPED, 0);
		btSendStr((UINT8C*)"{\"DELETE_DATA_RECORDS\":\"OK\"}\r\n");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"BT_DISCONNECT",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		btSendStr((UINT8C*)"{\"BT_DISCONNECT\":\"OK\"}\r\n");
		system.ucFlagPowerStatus=LOGGER_STATUS_POWER_DOWN;
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"MODEM_SLP_CMD_PRE",modemSetupSettings.PARA.ucModemSetupSettingsPre,MEMORY_LOC_APN_SETTINGS_POST_SIZE)==SUCCESS)
	{
		
		getStrLength(modemSetupSettings.PARA.ucModemSetupSettingsPre,&ulLength);	
		for(ucCntr=0;ucCntr<(UINT8)ulLength;ucCntr++)
		{
			if(modemSetupSettings.PARA.ucModemSetupSettingsPre[ucCntr]==0x27)
				modemSetupSettings.PARA.ucModemSetupSettingsPre[ucCntr]='"';
			
		}
		modemSetupSettings.PARA.ucModemSetupSettingsPre[ulLength]=0x0D;
		modemSetupSettings.PARA.ucModemSetupSettingsPre[ulLength+1]=0x0A;
		modemSetupSettings.PARA.ucModemSetupSettingsPre[ulLength+2]=0x00;
		
		debugSendStr((UINT8C*)"\r\n  MODEM_SLP_CMD_PRE : ");
		debugSendStr(modemSetupSettings.PARA.ucModemSetupSettingsPre);
		ucModemSplCommandPresent=1;
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"MODEM_SLP_CMD_POST",modemSetupSettings.PARA.ucModemSetupSettingsPost,MEMORY_LOC_APN_SETTINGS_PRE_SIZE)==SUCCESS)
	{
		getStrLength(modemSetupSettings.PARA.ucModemSetupSettingsPost,&ulLength);	
		for(ucCntr=0;ucCntr<(UINT8)ulLength;ucCntr++)
		{
			if(modemSetupSettings.PARA.ucModemSetupSettingsPost[ucCntr]==0x27)//'-> to double quotes conversion
				modemSetupSettings.PARA.ucModemSetupSettingsPost[ucCntr]='"';
			
		}
		modemSetupSettings.PARA.ucModemSetupSettingsPost[ulLength]=0x0D;
		modemSetupSettings.PARA.ucModemSetupSettingsPost[ulLength+1]=0x0A;
		modemSetupSettings.PARA.ucModemSetupSettingsPost[ulLength+2]=0x00;
		
		debugSendStr((UINT8C*)"\r\n  MODEM_SLP_CMD_POST : ");
		debugSendStr(modemSetupSettings.PARA.ucModemSetupSettingsPost);
		ucModemSplCommandPresent=1;
	}
	if(ucModemSplCommandPresent==1)
	{
		ucModemSplCommandPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_MODEM_SETUP_COMMAND,modemSetupSettings.ucArray,MEMORY_LOC_MODEM_SETUP_COMMAND_SIZE);
		
	}
	
	
	//REGISTRATION COMMANDS
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"METER_SLNO",meter.PARA.ucMeterSlno,MEMORY_LOC_METER_SLNO_LENGTH)==SUCCESS)
	{
		ucSystemConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  METER_SLNO : ");
		debugSendStr(meter.PARA.ucMeterSlno);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"METER_KEY",meter.PARA.ucMeterKey,MEMORY_LOC_METER_KEY_LENGTH)==SUCCESS)
	{
		ucSystemConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  METER_KEY : ");
		debugSendStr(meter.PARA.ucMeterKey);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"METER_ID",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucSystemConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		meter.PARA.ulMeterId =  uConvert.ulLongVar;
		debugSendStr((UINT8C*)"\r\n  METER_ID : ");
		debugSendLong(meter.PARA.ulMeterId,5);

	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"LOC_LAT",meter.PARA.ucLocationLatitude,MEMORY_LOC_METER_LOC_LAT_LENGTH)==SUCCESS)
	{
		ucSystemConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  LOC_LAT : ");
		debugSendStr(meter.PARA.ucLocationLatitude);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"LOC_LONG",meter.PARA.ucLocationLongitude,MEMORY_LOC_METER_LOC_LONG_LENGTH)==SUCCESS)
	{
		ucSystemConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  LOC_LONG : ");
		debugSendStr(meter.PARA.ucLocationLongitude);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DEV_MOBILE",meter.PARA.ucDeviceMobileNumber,MEMORY_LOC_METER_DEV_MOBILE_NO_LENGTH)==SUCCESS)
	{
		ucSystemConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  DEV_MOBILE : ");
		debugSendStr(meter.PARA.ucDeviceMobileNumber);
	}


	if(ucSystemConfigPresent==1)
	{
		debugSendStr((UINT8C*)"\r\n  Saving meter data : ");
		flagsUnit.PARA.ucStatusRegistration = 1;
		R_WDT_Restart();
		writeExtEEPROMChar(MEMORY_LOC_FLAGS_UNIT_STATUS_REGISTRATION,flagsUnit.PARA.ucStatusRegistration);
		writeExtEEPROMArray(MEMORY_LOC_METER,meter.ucArray,MEMORY_LOC_METER_SIZE);
		btSendStr((UINT8C*)"{\"SET_OK\":\"IDENTITY\"}\r\n");
	}
	
	
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"HTTP_SERVER_ADD",serverHttp.PARA.ucSerAdd,MEMORY_LOC_HTTP_SERVER_SERVER_ADD_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  HTTP_SERVER_ADD : ");
		debugSendStr(serverHttp.PARA.ucSerAdd);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"HTTP_SERVER_PATH",serverHttp.PARA.ucSerPath,MEMORY_LOC_HTTP_SERVER_SERVER_PATH_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  HTTP_SERVER_PATH : ");
		debugSendStr(serverHttp.PARA.ucSerPath);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"HTTP_SERVER_PORT",serverHttp.PARA.ucSerPort,MEMORY_LOC_HTTP_SERVER_SERVER_PORT_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  HTTP_SERVER_PORT : ");
		debugSendStr(serverHttp.PARA.ucSerPort);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"HTTP_APP",serverHttp.PARA.ucSerAppName,MEMORY_LOC_HTTP_SERVER_SERVER_APP_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  HTTP_APP : ");
		debugSendStr(serverHttp.PARA.ucSerAppName);
	}
	
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"UDP_SERVER",serverUdp.PARA.ucSerAdd,MEMORY_LOC_UDP_SERVER_ADDRESS_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  UDP_SERVER : ");
		debugSendStr(serverUdp.PARA.ucSerAdd);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"UDP_PORT",serverUdp.PARA.ucSerPort,MEMORY_LOC_UDP_SERVER_PORT_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  UDP_PORT : ");
		debugSendStr(serverUdp.PARA.ucSerPort);
	}
	
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"FTP_SERVER_ADD",serverFtp.PARA.ucSerAdd,MEMORY_LOC_FTP_SERVER_ADD_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  FTP_SERVER_ADD : ");
		debugSendStr(serverFtp.PARA.ucSerAdd);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"FTP_SERVER_USERNAME",serverFtp.PARA.ucSerUserName,MEMORY_LOC_FTP_SERVER_USERNAME_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  FTP_SERVER_USERNAME : ");
		debugSendStr(serverFtp.PARA.ucSerUserName);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"FTP_SERVER_PASSWORD",serverFtp.PARA.ucSerPassword,MEMORY_LOC_FTP_SERVER_PASSWORD_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  FTP_SERVER_PASSWORD : ");
		debugSendStr(serverFtp.PARA.ucSerPassword);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"FTP_SERVER_FILEPATH",serverFtp.PARA.ucSerFilePath,MEMORY_LOC_FTP_SERVER_FILE_PATH_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  FTP_SERVER_FILEPATH : ");
		debugSendStr(serverFtp.PARA.ucSerFilePath);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"FTP_SERVER_PORT",serverFtp.PARA.ucSerPort,MEMORY_LOC_FTP_SERVER_PORT_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  FTP_SERVER_PORT : ");
		debugSendStr(serverFtp.PARA.ucSerPort);
	}
	
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"MQTT_SERVER",serverMqtt.PARA.ucSerAdd,MEMORY_LOC_MQTT_SERVER_ADDRESS_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  MQTT_SERVER : ");
		debugSendStr(serverMqtt.PARA.ucSerAdd);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"MQTT_PORT",serverMqtt.PARA.ucSerPort,MEMORY_LOC_MQTT_SERVER_PORT_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  MQTT_PORT : ");
		debugSendStr(serverMqtt.PARA.ucSerPort);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"MQTT_USERNAME",serverMqtt.PARA.ucSerUsername,MEMORY_LOC_MQTT_SERVER_USERNAME_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  MQTT_USERNAME : ");
		debugSendStr(serverMqtt.PARA.ucSerUsername);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"MQTT_PASSWORD",serverMqtt.PARA.ucSerPassword,MEMORY_LOC_MQTT_SERVER_PASSWORD_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  MQTT_PASSWORD : ");
		debugSendStr(serverMqtt.PARA.ucSerPassword);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"MQTT_PUBLISH",serverMqtt.PARA.ucTopicPublish,MEMORY_LOC_MQTT_SERVER_TOPIC_PUB_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  MQTT_PUBLISH : ");
		debugSendStr(serverMqtt.PARA.ucTopicPublish);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"MQTT_SUBSCRIBE",serverMqtt.PARA.ucTopicSubscribe,MEMORY_LOC_MQTT_SERVER_TOPIC_SUB_SIZE)==SUCCESS)
	{
		ucServerConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  MQTT_SUBSCRIBE : ");
		debugSendStr(serverMqtt.PARA.ucTopicSubscribe);
	}
	if(ucServerConfigPresent==1)
	{
		debugSendStr((UINT8C*)"\r\n  Saving server config : ");
		R_WDT_Restart();
		writeExtEEPROMArray(MEMORY_LOC_HTTP_SERVER,serverHttp.ucArray,MEMORY_LOC_HTTP_SERVER_SIZE);
		writeExtEEPROMArray(MEMORY_LOC_UDP_SERVER,serverUdp.ucArray,MEMORY_LOC_UDP_SERVER_SIZE);
		writeExtEEPROMArray(MEMORY_LOC_FTP_SERVER,serverFtp.ucArray,MEMORY_LOC_FTP_SERVER_SIZE);
		writeExtEEPROMArray(MEMORY_LOC_MQTT_SERVER,serverMqtt.ucArray,MEMORY_LOC_MQTT_SERVER_SIZE);
		btSendStr((UINT8C*)"{\"SET_OK\":\"SERVER\"}\r\n");
	}
	
	//meter config
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"MOBILE_1",meter.PARA.ucAlertMobileNumber,MEMORY_LOC_METER_ALERT_MOBILE_NO_LENGTH)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  MOBILE_1 : ");
		debugSendStr(meter.PARA.ucAlertMobileNumber);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"PIPE_DIA",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		meter.PARA.fPipeDia =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  PIPE_DIA : ");
		debugSendFloat(meter.PARA.fPipeDia,3,2);
	}
	
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"SCANNING_INTERWAL_SEC",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		meter.PARA.uiScanningInterwalSec =  uConvert.uiIntVar;
		debugSendStr((UINT8C*)"\r\n  SCANNING_INTERWAL_SEC : ");
		debugSendLong(meter.PARA.uiScanningInterwalSec,3);
	}
	
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"LOGGING_INTERWAL_MIN",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		meter.PARA.uiLoggingInterwalSec = (INT16)uConvert.uiIntVar * 60;
		debugSendStr((UINT8C*)"\r\n  LOGGING_INTERWAL_MIN : ");
		debugSendLong(meter.PARA.uiLoggingInterwalSec,5);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"ACQ_MODE",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		meter.PARA.ucDataTransferMode =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  ACQ_MODE : ");
		debugSendLong(meter.PARA.ucDataTransferMode,3);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"UTC_OFFSET_MIN",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		/*
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		meter.PARA.fUTCOffsetSec = (F32)uConvert.uiIntVar * 60.0f;
		debugSendStr((UINT8C*)"\r\n  UTC_OFFSET_MIN : ");
		debugSendFloat(meter.PARA.fUTCOffsetSec,6,1);
		*/
		
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		meter.PARA.fUTCOffsetSec =  uConvert.fFloatVar * 60.0F;
		debugSendStr((UINT8C*)"\r\n  UTC_OFFSET_MIN : ");
		debugSendFloat(meter.PARA.fUTCOffsetSec/60.0f,6,1);
		//debugSendStr((UINT8C*)"\r\n  PIPE_DIA : ");
		//debugSendFloat(meter.PARA.fPipeDia,3,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"MAX_TRANSMISSION_TIME_MIN",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		meter.PARA.ucMaxTranmissionInverwal =  (UINT8)uConvert.uiIntVar;
		debugSendStr((UINT8C*)"\r\n  MAX_TRANSMISSION_TIME_MIN : ");
		debugSendLong(meter.PARA.ucMaxTranmissionInverwal,3);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"MAX_PACKETS_PER_TRANSMISSION",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		meter.PARA.ucTransmitPacketsPerTransmission = (UINT8)  uConvert.uiIntVar;
		if(meter.PARA.ucTransmitPacketsPerTransmission>20)
					meter.PARA.ucTransmitPacketsPerTransmission=5;
		debugSendStr((UINT8C*)"\r\n  MAX_PACKETS_PER_TRANSMISSION : ");
		debugSendLong(meter.PARA.ucTransmitPacketsPerTransmission,3);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DATA_TRA_TIME_1",meter.PARA.ucDataTransferInt1,MEMORY_LOC_METER_DATA_TRANSFER_TIME_1_LENGTH)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  DATA_TRA_TIME_1 : ");
		debugSendStr(meter.PARA.ucDataTransferInt1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DATA_TRA_TIME_2",meter.PARA.ucDataTransferInt2,MEMORY_LOC_METER_DATA_TRANSFER_TIME_2_LENGTH)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  DATA_TRA_TIME_2 : ");
		debugSendStr(meter.PARA.ucDataTransferInt2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DATA_TRA_TIME_3",meter.PARA.ucDataTransferInt3,MEMORY_LOC_METER_DATA_TRANSFER_TIME_3_LENGTH)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  DATA_TRA_TIME_3 : ");
		debugSendStr(meter.PARA.ucDataTransferInt3);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DATA_TRA_TIME_4",meter.PARA.ucDataTransferInt4,MEMORY_LOC_METER_DATA_TRANSFER_TIME_4_LENGTH)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  DATA_TRA_TIME_4 : ");
		debugSendStr(meter.PARA.ucDataTransferInt4);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DATA_TRA_TIME_5",meter.PARA.ucDataTransferInt5,MEMORY_LOC_METER_DATA_TRANSFER_TIME_5_LENGTH)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  DATA_TRA_TIME_5 : ");
		debugSendStr(meter.PARA.ucDataTransferInt5);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"USE_TLS",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		meter.PARA.ucUseTLS = (uConvert.ucCharVal) ? 1 : 0;
		debugSendStr((UINT8C*)"\r\n  USE_TLS : ");
		debugSendLong(meter.PARA.ucUseTLS, 1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"TX_FREQ_MIN",ucGeneralPurposeBuffer,MEMORY_LOC_TX_FREQ_MIN_STR_LENGTH)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ulLength=0;
		while(ulLength<(MEMORY_LOC_TX_FREQ_MIN_STR_LENGTH-1) && ucGeneralPurposeBuffer[ulLength]>='0' && ucGeneralPurposeBuffer[ulLength]<='9')
			ulLength++;
		ucGeneralPurposeBuffer[ulLength]=0;
		copyString(meter.PARA.ucTxFreqMinStr,MEMORY_LOC_TX_FREQ_MIN_STR_LENGTH,ucGeneralPurposeBuffer);
		meter.PARA.ucTxScheduleMode=TX_SCHEDULE_MODE_FREQ;
		debugSendStr((UINT8C*)"\r\n  TX_FREQ_MIN : ");
		debugSendStr(meter.PARA.ucTxFreqMinStr);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"ACQ_TIME",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		ulLength = getNoOfDigits((UINT32)uConvert.uiIntVar);
		if(ulLength==0) ulLength=1;
		intToASCIIStr((UINT32)uConvert.uiIntVar,(UINT8)ulLength,MEMORY_LOC_TX_FREQ_MIN_STR_LENGTH,ucGeneralPurposeBuffer);
		ucGeneralPurposeBuffer[ulLength]=0;
		copyString(meter.PARA.ucTxFreqMinStr,MEMORY_LOC_TX_FREQ_MIN_STR_LENGTH,ucGeneralPurposeBuffer);
		meter.PARA.ucTxScheduleMode=TX_SCHEDULE_MODE_FREQ;
		debugSendStr((UINT8C*)"\r\n  ACQ_TIME -> TX_FREQ_MIN : ");
		debugSendStr(meter.PARA.ucTxFreqMinStr);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"TX_SCHED",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 0);
		meter.PARA.ucTxScheduleMode = uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  TX_SCHED : ");
		debugSendLong(meter.PARA.ucTxScheduleMode, 1);
	}
	if(ucMeterConfigPresent==1)
	{
		debugSendStr((UINT8C*)"\r\n  Saving meter config : ");
		ucMeterConfigPresent=0;
		flagsUnit.PARA.ucStatusMeterConfig = 1;
		R_WDT_Restart();
		writeExtEEPROMChar(MEMORY_LOC_FLAGS_UNIT_STATUS_METER_CONFIG,flagsUnit.PARA.ucStatusMeterConfig);
		writeExtEEPROMArray(MEMORY_LOC_METER,meter.ucArray,MEMORY_LOC_METER_SIZE);
		btSendStr((UINT8C*)"{\"SET_OK\":\"CONFIG\"}\r\n");
	}
	
	
	//channel config
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"NO_OF_CHANNELS",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		if(meter.PARA.ucNoOfChannels !=  uConvert.ucCharVal)
		{
			dataStorage.PARA.ulPacketCounterWrite=0;
			dataStorage.PARA.ulPacketCounterSend=0;	
			//chipErase();				//IF THE NUMBER OF CHANNEL CHANGES THEN THE DATA STORE MAPPING WILL BE DIFFERENT SO OLD DATA MAPPING WILL USELESS
		}
		meter.PARA.ucNoOfChannels =  uConvert.ucCharVal;
		writeExtEEPROMChar(MEMORY_LOC_METER_NO_OF_CHANNELS,meter.PARA.ucNoOfChannels );
		dataStorage.PARA.ulSizeOfIndividualPacket = SIZE_DATA_STORAGE_DATE_BYTES + (SIZE_DATA_STORAGE_IND_CHANNEL * meter.PARA.ucNoOfChannels) + 1;
		dataStorage.PARA.ulMaxNoOfPacketsAllowed  = (MEMORY_LOC_DATA_STORAGE_END_LOCATON - MEMORY_LOC_DATA_STORAGE_START) / dataStorage.PARA.ulSizeOfIndividualPacket;
		
		flagsUnit.PARA.ucStatusChannelConfig = 1;	
		writeExtEEPROMChar(MEMORY_LOC_FLAGS_UNIT_STATUS_CHANNEL_CONFIG,flagsUnit.PARA.ucStatusChannelConfig);
	
		
		debugSendStr((UINT8C*)"\r\n  NO_OF_CHANNELS : ");
		debugSendLong(meter.PARA.ucNoOfChannels,2);
		
	}
	//CHANNEL1
	 ucChannelConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH1_SENSOR",channelConfig[0].PARA.ucSensor,CHANNEL_CONFIG_SENSOR_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH1_SENSOR : "); debugSendStr(channelConfig[0].PARA.ucSensor);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH1_TYPE",channelConfig[0].PARA.ucType,CHANNEL_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH1_TYPE : "); debugSendStr(channelConfig[0].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH1_MODE",channelConfig[0].PARA.ucMode,CHANNEL_CONFIG_SENSOR_MODE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH1_MODE : "); debugSendStr(channelConfig[0].PARA.ucMode);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH1_MUL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[0].PARA.fMultiplicationFactor =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH1_MUL : ");
		debugSendFloat(channelConfig[0].PARA.fMultiplicationFactor,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH1_OFFSET",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[0].PARA.fOffset =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH1_OFFSET : ");
		debugSendFloat(channelConfig[0].PARA.fOffset,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH1_VAL_MAX",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[0].PARA.fConfigMaxValue =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH1_VAL_MAX : ");
		debugSendFloat(channelConfig[0].PARA.fConfigMaxValue,6,1);
	}
	if(ucChannelConfigPresent==1)
	{
		debugSendStr((UINT8C*)"\r\n  Saving Ch1 config : ");
		ucChannelConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_CHANNEL_CONFIG+(0*MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL),channelConfig[0].ucArray,MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL);
	}	
	
	
	//CHANNEL2
	 ucChannelConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH2_SENSOR",channelConfig[1].PARA.ucSensor,CHANNEL_CONFIG_SENSOR_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH2_SENSOR : "); debugSendStr(channelConfig[1].PARA.ucSensor);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH2_TYPE",channelConfig[1].PARA.ucType,CHANNEL_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH2_TYPE : "); debugSendStr(channelConfig[1].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH2_MODE",channelConfig[1].PARA.ucMode,CHANNEL_CONFIG_SENSOR_MODE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH2_MODE : "); debugSendStr(channelConfig[1].PARA.ucMode);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH2_MUL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[1].PARA.fMultiplicationFactor =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH2_MUL : ");
		debugSendFloat(channelConfig[1].PARA.fMultiplicationFactor,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH2_OFFSET",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[1].PARA.fOffset =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH2_OFFSET : ");
		debugSendFloat(channelConfig[1].PARA.fOffset,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH2_VAL_MAX",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[1].PARA.fConfigMaxValue =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH2_VAL_MAX : ");
		debugSendFloat(channelConfig[1].PARA.fConfigMaxValue,6,1);
	}
	if(ucChannelConfigPresent==1)
	{
		debugSendStr((UINT8C*)"\r\n  Saving Ch2 config : ");
		ucChannelConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_CHANNEL_CONFIG+(1*MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL),channelConfig[1].ucArray,MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL);
	}
	
	//CHANNEL3
	ucChannelConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH3_SENSOR",channelConfig[2].PARA.ucSensor,CHANNEL_CONFIG_SENSOR_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH3_SENSOR : "); debugSendStr(channelConfig[2].PARA.ucSensor);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH3_TYPE",channelConfig[2].PARA.ucType,CHANNEL_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH3_TYPE : "); debugSendStr(channelConfig[2].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH3_MODE",channelConfig[2].PARA.ucMode,CHANNEL_CONFIG_SENSOR_MODE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH3_MODE : "); debugSendStr(channelConfig[2].PARA.ucMode);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH3_MUL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[2].PARA.fMultiplicationFactor =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH3_MUL : ");
		debugSendFloat(channelConfig[2].PARA.fMultiplicationFactor,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH3_OFFSET",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[2].PARA.fOffset =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH3_OFFSET : ");
		debugSendFloat(channelConfig[2].PARA.fOffset,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH3_VAL_MAX",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[2].PARA.fConfigMaxValue =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH3_VAL_MAX : ");
		debugSendFloat(channelConfig[2].PARA.fConfigMaxValue,6,1);
	}
	if(ucChannelConfigPresent==1)
	{
		debugSendStr((UINT8C*)"\r\n  Saving Ch3 config : ");
		ucChannelConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_CHANNEL_CONFIG+(2*MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL),channelConfig[2].ucArray,MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL);
	}
	
	//CHANNEL4
	ucChannelConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH4_SENSOR",channelConfig[3].PARA.ucSensor,CHANNEL_CONFIG_SENSOR_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH4_SENSOR : "); debugSendStr(channelConfig[3].PARA.ucSensor);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH4_TYPE",channelConfig[3].PARA.ucType,CHANNEL_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH4_TYPE : "); debugSendStr(channelConfig[3].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH4_MODE",channelConfig[3].PARA.ucMode,CHANNEL_CONFIG_SENSOR_MODE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH4_MODE : "); debugSendStr(channelConfig[3].PARA.ucMode);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH4_MUL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[3].PARA.fMultiplicationFactor =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH4_MUL : ");
		debugSendFloat(channelConfig[3].PARA.fMultiplicationFactor,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH4_OFFSET",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[3].PARA.fOffset =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH4_OFFSET : ");
		debugSendFloat(channelConfig[3].PARA.fOffset,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH4_VAL_MAX",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[3].PARA.fConfigMaxValue =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH4_VAL_MAX : ");
		debugSendFloat(channelConfig[3].PARA.fConfigMaxValue,6,1);
	}
	if(ucChannelConfigPresent==1)
	{
		debugSendStr((UINT8C*)"\r\n  Saving Ch4 config : ");
		ucChannelConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_CHANNEL_CONFIG+(3*MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL),channelConfig[3].ucArray,MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL);
	}
	
	
	//CHANNEL5
	ucChannelConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH5_SENSOR",channelConfig[4].PARA.ucSensor,CHANNEL_CONFIG_SENSOR_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH5_SENSOR : "); debugSendStr(channelConfig[4].PARA.ucSensor);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH5_TYPE",channelConfig[4].PARA.ucType,CHANNEL_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH5_TYPE : "); debugSendStr(channelConfig[4].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH5_MODE",channelConfig[4].PARA.ucMode,CHANNEL_CONFIG_SENSOR_MODE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH5_MODE : "); debugSendStr(channelConfig[4].PARA.ucMode);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH5_MUL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[4].PARA.fMultiplicationFactor =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH5_MUL : ");
		debugSendFloat(channelConfig[4].PARA.fMultiplicationFactor,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH5_OFFSET",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[4].PARA.fOffset =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH5_OFFSET : ");
		debugSendFloat(channelConfig[4].PARA.fOffset,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH5_VAL_MAX",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[4].PARA.fConfigMaxValue =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH5_VAL_MAX : ");
		debugSendFloat(channelConfig[4].PARA.fConfigMaxValue,6,1);
	}
	if(ucChannelConfigPresent==1)
	{
		debugSendStr((UINT8C*)"\r\n  Saving Ch5 config : ");
		ucChannelConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_CHANNEL_CONFIG+(4*MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL),channelConfig[4].ucArray,MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL);
	}
	
	//CHANNEL6
	ucChannelConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH6_SENSOR",channelConfig[5].PARA.ucSensor,CHANNEL_CONFIG_SENSOR_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH6_SENSOR : "); debugSendStr(channelConfig[5].PARA.ucSensor);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH6_TYPE",channelConfig[5].PARA.ucType,CHANNEL_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH6_TYPE : "); debugSendStr(channelConfig[5].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH6_MODE",channelConfig[5].PARA.ucMode,CHANNEL_CONFIG_SENSOR_MODE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH6_MODE : "); debugSendStr(channelConfig[5].PARA.ucMode);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH6_MUL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[5].PARA.fMultiplicationFactor =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH6_MUL : ");
		debugSendFloat(channelConfig[5].PARA.fMultiplicationFactor,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH6_OFFSET",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[5].PARA.fOffset =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH6_OFFSET : ");
		debugSendFloat(channelConfig[5].PARA.fOffset,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH6_VAL_MAX",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[5].PARA.fConfigMaxValue =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH6_VAL_MAX : ");
		debugSendFloat(channelConfig[5].PARA.fConfigMaxValue,6,1);
	}
	if(ucChannelConfigPresent==1)
	{
		debugSendStr((UINT8C*)"\r\n  Saving Ch6 config : ");
		ucChannelConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_CHANNEL_CONFIG+(5*MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL),channelConfig[5].ucArray,MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL);
	}
	
	//CHANNEL7
	ucChannelConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH7_SENSOR",channelConfig[6].PARA.ucSensor,CHANNEL_CONFIG_SENSOR_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH7_SENSOR : "); debugSendStr(channelConfig[6].PARA.ucSensor);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH7_TYPE",channelConfig[6].PARA.ucType,CHANNEL_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH7_TYPE : "); debugSendStr(channelConfig[6].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH7_MODE",channelConfig[6].PARA.ucMode,CHANNEL_CONFIG_SENSOR_MODE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH7_MODE : "); debugSendStr(channelConfig[6].PARA.ucMode);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH7_MUL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[6].PARA.fMultiplicationFactor =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH7_MUL : ");
		debugSendFloat(channelConfig[6].PARA.fMultiplicationFactor,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH7_OFFSET",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[6].PARA.fOffset =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH7_OFFSET : ");
		debugSendFloat(channelConfig[6].PARA.fOffset,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH7_VAL_MAX",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[6].PARA.fConfigMaxValue =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH7_VAL_MAX : ");
		debugSendFloat(channelConfig[6].PARA.fConfigMaxValue,6,1);
	}
	if(ucChannelConfigPresent==1)
	{
		debugSendStr((UINT8C*)"\r\n  Saving Ch7 config : ");
		ucChannelConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_CHANNEL_CONFIG+(6*MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL),channelConfig[6].ucArray,MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL);
	}
	
	
	//CHANNEL8
	 ucChannelConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH8_SENSOR",channelConfig[7].PARA.ucSensor,CHANNEL_CONFIG_SENSOR_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH8_SENSOR : "); debugSendStr(channelConfig[7].PARA.ucSensor);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH8_TYPE",channelConfig[7].PARA.ucType,CHANNEL_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH8_TYPE : "); debugSendStr(channelConfig[7].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH8_MODE",channelConfig[7].PARA.ucMode,CHANNEL_CONFIG_SENSOR_MODE_SIZE)==SUCCESS)
	{
		ucChannelConfigPresent=1;
		debugSendStr((UINT8C*)"\r\n  CH8_MODE : "); debugSendStr(channelConfig[7].PARA.ucMode);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH8_MUL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[7].PARA.fMultiplicationFactor =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH8_MUL : ");
		debugSendFloat(channelConfig[7].PARA.fMultiplicationFactor,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH8_OFFSET",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[7].PARA.fOffset =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH8_OFFSET : ");
		debugSendFloat(channelConfig[7].PARA.fOffset,6,1);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CH8_VAL_MAX",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucMeterConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		channelConfig[7].PARA.fConfigMaxValue =  uConvert.fFloatVar;
		debugSendStr((UINT8C*)"\r\n  CH8_VAL_MAX : ");
		debugSendFloat(channelConfig[7].PARA.fConfigMaxValue,6,1);
	}
	if(ucChannelConfigPresent==1)
	{
		debugSendStr((UINT8C*)"\r\n  Saving Ch8 config : ");
		ucChannelConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_CHANNEL_CONFIG+(7*MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL),channelConfig[7].ucArray,MEMORY_LOC_CHANNEL_CONFIG_SIZE_INDIVIDUAL);
	}
	
	
	
	//alarm config
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"NO_OF_ALARMS",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		meter.PARA.ucNoOfAlarms =  uConvert.ucCharVal;

		flagsUnit.PARA.ucStatusAlarmConfig = 1;	
		writeExtEEPROMChar(MEMORY_LOC_FLAGS_UNIT_STATUS_ALARM_CONFIG,flagsUnit.PARA.ucStatusAlarmConfig);
		writeExtEEPROMChar(MEMORY_LOC_METER_NO_OF_ALARMS,meter.PARA.ucNoOfAlarms);		
		debugSendStr((UINT8C*)"\r\n  NO_OF_ALARMS : ");
		debugSendLong(meter.PARA.ucNoOfAlarms,2);
	}
	//Alarm
	ucAlarmConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL1_TYPE",alarmConfig[0].PARA.ucType,ALARM_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		//debugSendStr((UINT8C*)"\r\n  AL1_TYPE : "); //debugSendStr(alarmConfig[0].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL1_CH_ID",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[0].PARA.ucChannelID =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL1_CH_ID : ");
		//debugSendLong(alarmConfig[0].PARA.ucChannelID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL1_VAL1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[0].PARA.fAlarmVal1 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL1_VAL1 : ");
		//debugSendFloat(alarmConfig[0].PARA.fAlarmVal1,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL1_VAL2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[0].PARA.fAlarmVal2 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL1_VAL2 : ");
		//debugSendFloat(alarmConfig[0].PARA.fAlarmVal2,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL1_HYS",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[0].PARA.fHysterysis =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL1_HYS : ");
		//debugSendFloat(alarmConfig[0].PARA.fHysterysis,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL1_PER_VAL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[0].PARA.ucPersistance =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL1_PER_VAL : ");
		//debugSendLong(alarmConfig[0].PARA.ucPersistance,5);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL1_PER_OF",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[0].PARA.ucPersistanceOF =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL1_PER_OF : ");
		//debugSendLong(alarmConfig[0].PARA.ucPersistanceOF,5);
	}
	if(ucAlarmConfigPresent==1)
	{
		//debugSendStr((UINT8C*)"\r\n  Saving Alarm1 config : ");
		ucAlarmConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_ALARM_CONFIG+(0*MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL),alarmConfig[0].ucArray,MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL);
	}
	//Alarm2
	ucAlarmConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL2_TYPE",alarmConfig[1].PARA.ucType,ALARM_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		//debugSendStr((UINT8C*)"\r\n  AL2_TYPE : "); //debugSendStr(alarmConfig[1].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL2_CH_ID",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[1].PARA.ucChannelID =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL2_CH_ID : ");
		//debugSendLong(alarmConfig[1].PARA.ucChannelID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL2_VAL1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[1].PARA.fAlarmVal1 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL2_VAL1 : ");
		//debugSendFloat(alarmConfig[1].PARA.fAlarmVal1,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL2_VAL2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[1].PARA.fAlarmVal2 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL2_VAL2 : ");
		//debugSendFloat(alarmConfig[1].PARA.fAlarmVal2,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL2_HYS",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[1].PARA.fHysterysis =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL2_HYS : ");
		//debugSendFloat(alarmConfig[1].PARA.fHysterysis,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL2_PER_VAL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[1].PARA.ucPersistance =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL2_PER_VAL : ");
		//debugSendLong(alarmConfig[1].PARA.ucPersistance,5);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL2_PER_OF",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[1].PARA.ucPersistanceOF =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL2_PER_OF : ");
		//debugSendLong(alarmConfig[1].PARA.ucPersistanceOF,5);
	}
	if(ucAlarmConfigPresent==1)
	{
		//debugSendStr((UINT8C*)"\r\n  Saving Alarm2 config : ");
		ucAlarmConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_ALARM_CONFIG+(1*MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL),alarmConfig[1].ucArray,MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL);
	}
	
	//Alarm3
	ucAlarmConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL3_TYPE",alarmConfig[2].PARA.ucType,ALARM_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		//debugSendStr((UINT8C*)"\r\n  AL3_TYPE : "); //debugSendStr(alarmConfig[2].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL3_CH_ID",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[2].PARA.ucChannelID =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL3_CH_ID : ");
		//debugSendLong(alarmConfig[2].PARA.ucChannelID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL3_VAL1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[2].PARA.fAlarmVal1 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL3_VAL1 : ");
		//debugSendFloat(alarmConfig[2].PARA.fAlarmVal1,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL3_VAL2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[2].PARA.fAlarmVal2 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL3_VAL2 : ");
		//debugSendFloat(alarmConfig[2].PARA.fAlarmVal2,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL3_HYS",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[2].PARA.fHysterysis =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL3_HYS : ");
		//debugSendFloat(alarmConfig[2].PARA.fHysterysis,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL3_PER_VAL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[2].PARA.ucPersistance =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL3_PER_VAL : ");
		//debugSendLong(alarmConfig[2].PARA.ucPersistance,5);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL3_PER_OF",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[2].PARA.ucPersistanceOF =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL3_PER_OF : ");
		//debugSendLong(alarmConfig[2].PARA.ucPersistanceOF,5);
	}
	if(ucAlarmConfigPresent==1)
	{
		//debugSendStr((UINT8C*)"\r\n  Saving Alarm3 config : ");
		ucAlarmConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_ALARM_CONFIG+(2*MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL),alarmConfig[2].ucArray,MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL);
	}	
	
		//Alarm4
	ucAlarmConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL4_TYPE",alarmConfig[3].PARA.ucType,ALARM_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		//debugSendStr((UINT8C*)"\r\n  AL4_TYPE : "); //debugSendStr(alarmConfig[3].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL4_CH_ID",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[3].PARA.ucChannelID =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL4_CH_ID : ");
		//debugSendLong(alarmConfig[3].PARA.ucChannelID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL4_VAL1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[3].PARA.fAlarmVal1 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL4_VAL1 : ");
		//debugSendFloat(alarmConfig[3].PARA.fAlarmVal1,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL4_VAL2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[3].PARA.fAlarmVal2 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL4_VAL2 : ");
		//debugSendFloat(alarmConfig[3].PARA.fAlarmVal2,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL4_HYS",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[3].PARA.fHysterysis =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL4_HYS : ");
		//debugSendFloat(alarmConfig[3].PARA.fHysterysis,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL4_PER_VAL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[3].PARA.ucPersistance =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL4_PER_VAL : ");
		//debugSendLong(alarmConfig[3].PARA.ucPersistance,5);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL4_PER_OF",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[3].PARA.ucPersistanceOF =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL4_PER_OF : ");
		//debugSendLong(alarmConfig[3].PARA.ucPersistanceOF,5);
	}
	if(ucAlarmConfigPresent==1)
	{
		//debugSendStr((UINT8C*)"\r\n  Saving Alarm4 config : ");
		ucAlarmConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_ALARM_CONFIG+(3*MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL),alarmConfig[3].ucArray,MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL);
	}
	
		//Alarm5
	ucAlarmConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL5_TYPE",alarmConfig[4].PARA.ucType,ALARM_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		//debugSendStr((UINT8C*)"\r\n  AL5_TYPE : "); //debugSendStr(alarmConfig[4].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL5_CH_ID",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[4].PARA.ucChannelID =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL5_CH_ID : ");
		//debugSendLong(alarmConfig[4].PARA.ucChannelID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL5_VAL1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[4].PARA.fAlarmVal1 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL5_VAL1 : ");
		//debugSendFloat(alarmConfig[4].PARA.fAlarmVal1,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL5_VAL2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[4].PARA.fAlarmVal2 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL5_VAL2 : ");
		//debugSendFloat(alarmConfig[4].PARA.fAlarmVal2,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL5_HYS",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[4].PARA.fHysterysis =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL5_HYS : ");
		//debugSendFloat(alarmConfig[4].PARA.fHysterysis,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL5_PER_VAL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[4].PARA.ucPersistance =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL5_PER_VAL : ");
		//debugSendLong(alarmConfig[4].PARA.ucPersistance,5);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL5_PER_OF",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[4].PARA.ucPersistanceOF =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL5_PER_OF : ");
		//debugSendLong(alarmConfig[4].PARA.ucPersistanceOF,5);
	}
	if(ucAlarmConfigPresent==1)
	{
		//debugSendStr((UINT8C*)"\r\n  Saving Alarm5 config : ");
		ucAlarmConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_ALARM_CONFIG+(4*MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL),alarmConfig[4].ucArray,MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL);
	}
	
		//Alarm6
	ucAlarmConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL6_TYPE",alarmConfig[5].PARA.ucType,ALARM_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		//debugSendStr((UINT8C*)"\r\n  AL6_TYPE : "); //debugSendStr(alarmConfig[5].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL6_CH_ID",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[5].PARA.ucChannelID =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL6_CH_ID : ");
		//debugSendLong(alarmConfig[5].PARA.ucChannelID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL6_VAL1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[5].PARA.fAlarmVal1 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL6_VAL1 : ");
		//debugSendFloat(alarmConfig[5].PARA.fAlarmVal1,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL6_VAL2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[5].PARA.fAlarmVal2 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL6_VAL2 : ");
		//debugSendFloat(alarmConfig[5].PARA.fAlarmVal2,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL6_HYS",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[5].PARA.fHysterysis =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL6_HYS : ");
		//debugSendFloat(alarmConfig[5].PARA.fHysterysis,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL6_PER_VAL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[5].PARA.ucPersistance =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL6_PER_VAL : ");
		//debugSendLong(alarmConfig[5].PARA.ucPersistance,5);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL6_PER_OF",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[5].PARA.ucPersistanceOF =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL6_PER_OF : ");
		//debugSendLong(alarmConfig[5].PARA.ucPersistanceOF,5);
	}
	if(ucAlarmConfigPresent==1)
	{
		//debugSendStr((UINT8C*)"\r\n  Saving Alarm6 config : ");
		ucAlarmConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_ALARM_CONFIG+(5*MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL),alarmConfig[5].ucArray,MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL);
	}
	
	//Alarm7
	ucAlarmConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL7_TYPE",alarmConfig[6].PARA.ucType,ALARM_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		//debugSendStr((UINT8C*)"\r\n  AL7_TYPE : "); //debugSendStr(alarmConfig[6].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL7_CH_ID",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[6].PARA.ucChannelID =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL7_CH_ID : ");
		//debugSendLong(alarmConfig[6].PARA.ucChannelID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL7_VAL1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[6].PARA.fAlarmVal1 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL7_VAL1 : ");
		//debugSendFloat(alarmConfig[6].PARA.fAlarmVal1,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL7_VAL2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[6].PARA.fAlarmVal2 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL7_VAL2 : ");
		//debugSendFloat(alarmConfig[6].PARA.fAlarmVal2,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL7_HYS",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[6].PARA.fHysterysis =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL7_HYS : ");
		//debugSendFloat(alarmConfig[6].PARA.fHysterysis,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL7_PER_VAL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[6].PARA.ucPersistance =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL7_PER_VAL : ");
		//debugSendLong(alarmConfig[6].PARA.ucPersistance,5);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL7_PER_OF",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[6].PARA.ucPersistanceOF =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL7_PER_OF : ");
		//debugSendLong(alarmConfig[6].PARA.ucPersistanceOF,5);
	}
	if(ucAlarmConfigPresent==1)
	{
		//debugSendStr((UINT8C*)"\r\n  Saving Alarm7 config : ");
		ucAlarmConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_ALARM_CONFIG+(6*MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL),alarmConfig[6].ucArray,MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL);
	}
	//Alarm8
	ucAlarmConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL8_TYPE",alarmConfig[7].PARA.ucType,ALARM_CONFIG_SENSOR_TYPE_SIZE)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		//debugSendStr((UINT8C*)"\r\n  AL8_TYPE : "); //debugSendStr(alarmConfig[7].PARA.ucType);	
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL8_CH_ID",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[7].PARA.ucChannelID =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL8_CH_ID : ");
		//debugSendLong(alarmConfig[7].PARA.ucChannelID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL8_VAL1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[7].PARA.fAlarmVal1 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL8_VAL1 : ");
		//debugSendFloat(alarmConfig[7].PARA.fAlarmVal1,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL8_VAL2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[7].PARA.fAlarmVal2 =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL8_VAL2 : ");
		//debugSendFloat(alarmConfig[7].PARA.fAlarmVal2,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL8_HYS",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[7].PARA.fHysterysis =  uConvert.fFloatVar;
		//debugSendStr((UINT8C*)"\r\n  AL8_HYS : ");
		//debugSendFloat(alarmConfig[7].PARA.fHysterysis,5,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL8_PER_VAL",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[7].PARA.ucPersistance =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL8_PER_VAL : ");
		//debugSendLong(alarmConfig[7].PARA.ucPersistance,5);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"AL8_PER_OF",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucAlarmConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		alarmConfig[7].PARA.ucPersistanceOF =  uConvert.ucCharVal;
		//debugSendStr((UINT8C*)"\r\n  AL8_PER_OF : ");
		//debugSendLong(alarmConfig[7].PARA.ucPersistanceOF,5);
	}
	if(ucAlarmConfigPresent==1)
	{
		//debugSendStr((UINT8C*)"\r\n  Saving Alarm8 config : ");
		ucAlarmConfigPresent=0;
		writeExtEEPROMArray(MEMORY_LOC_ALARM_CONFIG+(7*MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL),alarmConfig[7].ucArray,MEMORY_LOC_ALARM_CONFIG_SIZE_INDIVIDUAL);
	}
	
	
	//MODBUS CONFIG
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"NO_OF_MODBUS_CONFIG",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		
		meter.PARA.ucNoOfModbus =  uConvert.ucCharVal;
		writeExtEEPROMChar(MEMORY_LOC_METER_NO_OF_MODBUS,meter.PARA.ucNoOfModbus);
		
		flagsUnit.PARA.ucModbusConfigStatus = 1;	
		writeExtEEPROMChar(MEMORY_LOC_FLAGS_UNIT_STATUS_MODBUS_CONFIG,flagsUnit.PARA.ucModbusConfigStatus);		
		debugSendStr((UINT8C*)"\r\n  NO_OF_MODBUS_CONFIG : ");
		debugSendLong(meter.PARA.ucNoOfModbus,2);
	}
	//MODBUS CONFIG1
	ucModbusConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"SLAVE_ID_1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[0].PARA.ucSlaveID =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  SLAVE_ID_1 : ");
		debugSendLong(modbusConfig[0].PARA.ucSlaveID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"FUNCTION_CODE_1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[0].PARA.ucFunctionCode =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  FC_1 : ");
		debugSendLong(modbusConfig[0].PARA.ucSlaveID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DATA_TYPE_1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[0].PARA.ucDataType =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  DATA_TYPE_1 : ");
		debugSendLong(modbusConfig[0].PARA.ucDataType,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DATA_FORMAT_1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[0].PARA.ucDataFormat =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  DATA_FORMAT_1 : ");
		debugSendLong(modbusConfig[0].PARA.ucDataFormat,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"BAUDRATE_1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[0].PARA.ucBaud =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  BAUDRATE_1 : ");
		debugSendLong(modbusConfig[0].PARA.ucBaud,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DATABITS_1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[0].PARA.ucDataBits =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  DATABITS_1 : ");
		debugSendLong(modbusConfig[0].PARA.ucDataBits,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"STOP_BITS_1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[0].PARA.ucStopBits =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  STOP_BITS_1 : ");
		debugSendLong(modbusConfig[0].PARA.ucStopBits,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"PARITY_1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[0].PARA.ucParity =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  PARITY_1 : ");
		debugSendLong(modbusConfig[0].PARA.ucParity,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"REG_ADDRESS_1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[0].PARA.uiRegisterID =  uConvert.uiIntVar;
		debugSendStr((UINT8C*)"\r\n  REG_ADDRESS_1 : ");
		debugSendLong(modbusConfig[0].PARA.uiRegisterID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"TIMEOUT_1",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[0].PARA.uiTimeOutMs =  uConvert.uiIntVar;
		debugSendStr((UINT8C*)"\r\n  TIMEOUT_1 : ");
		debugSendLong(modbusConfig[0].PARA.uiTimeOutMs,2);
	}
	if(ucModbusConfigPresent)
	{
		debugSendStr((UINT8C*)"\r\n  Saving Modbus1 config : ");
		writeExtEEPROMArray(MEMORY_LOC_MODBUS_CONFIG+(0*MEMORY_LOC_MODBUS_CONFIG_SIZE_INDIVIDUAL),modbusConfig[0].ucArray,MEMORY_LOC_MODBUS_CONFIG_SIZE_INDIVIDUAL);	
	}
	
		//MODBUS CONFIG2
	ucModbusConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"SLAVE_ID_2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[1].PARA.ucSlaveID =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  SLAVE_ID_2 : ");
		debugSendLong(modbusConfig[1].PARA.ucSlaveID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"FUNCTION_CODE_2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[1].PARA.ucFunctionCode =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  FC_2 : ");
		debugSendLong(modbusConfig[1].PARA.ucSlaveID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DATA_TYPE_2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[1].PARA.ucDataType =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  DATA_TYPE_2 : ");
		debugSendLong(modbusConfig[1].PARA.ucDataType,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DATA_FORMAT_2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[1].PARA.ucDataFormat =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  DATA_FORMAT_2 : ");
		debugSendLong(modbusConfig[1].PARA.ucDataFormat,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"BAUDRATE_2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[1].PARA.ucBaud =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  BAUDRATE_2 : ");
		debugSendLong(modbusConfig[1].PARA.ucBaud,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DATABITS_2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[1].PARA.ucDataBits =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  DATABITS_2 : ");
		debugSendLong(modbusConfig[1].PARA.ucDataBits,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"STOP_BITS_2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[1].PARA.ucStopBits =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  STOP_BITS_2 : ");
		debugSendLong(modbusConfig[1].PARA.ucStopBits,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"PARITY_2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[1].PARA.ucParity =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  PARITY_2 : ");
		debugSendLong(modbusConfig[1].PARA.ucParity,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"REG_ADDRESS_2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[1].PARA.uiRegisterID =  uConvert.uiIntVar;
		debugSendStr((UINT8C*)"\r\n  REG_ADDRESS_2 : ");
		debugSendLong(modbusConfig[1].PARA.uiRegisterID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"TIMEOUT_2",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[1].PARA.uiTimeOutMs =  uConvert.uiIntVar;
		debugSendStr((UINT8C*)"\r\n  TIMEOUT_2 : ");
		debugSendLong(modbusConfig[1].PARA.uiTimeOutMs,2);
	}
	if(ucModbusConfigPresent)
	{
		debugSendStr((UINT8C*)"\r\n  Saving Modbus2 config : ");
		writeExtEEPROMArray(MEMORY_LOC_MODBUS_CONFIG+(1*MEMORY_LOC_MODBUS_CONFIG_SIZE_INDIVIDUAL),modbusConfig[1].ucArray,MEMORY_LOC_MODBUS_CONFIG_SIZE_INDIVIDUAL);	
	}
	
		//MODBUS CONFIG3
	ucModbusConfigPresent=0;
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"SLAVE_ID_3",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[2].PARA.ucSlaveID =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  SLAVE_ID_3 : ");
		debugSendLong(modbusConfig[2].PARA.ucSlaveID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"FUNCTION_CODE_3",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[2].PARA.ucFunctionCode =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  FC_3 : ");
		debugSendLong(modbusConfig[2].PARA.ucSlaveID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DATA_TYPE_3",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[2].PARA.ucDataType =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  DATA_TYPE_3 : ");
		debugSendLong(modbusConfig[2].PARA.ucDataType,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DATA_FORMAT_3",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[2].PARA.ucDataFormat =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  DATA_FORMAT_3 : ");
		debugSendLong(modbusConfig[2].PARA.ucDataFormat,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"BAUDRATE_3",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[2].PARA.ucBaud =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  BAUDRATE_3 : ");
		debugSendLong(modbusConfig[2].PARA.ucBaud,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DATABITS_3",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[2].PARA.ucDataBits =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  DATABITS_3 : ");
		debugSendLong(modbusConfig[2].PARA.ucDataBits,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"STOP_BITS_3",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[2].PARA.ucStopBits =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  STOP_BITS_3 : ");
		debugSendLong(modbusConfig[2].PARA.ucStopBits,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"PARITY_3",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[2].PARA.ucParity =  uConvert.ucCharVal;
		debugSendStr((UINT8C*)"\r\n  PARITY_3 : ");
		debugSendLong(modbusConfig[2].PARA.ucParity,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"REG_ADDRESS_3",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[2].PARA.uiRegisterID =  uConvert.uiIntVar;
		debugSendStr((UINT8C*)"\r\n  REG_ADDRESS_3 : ");
		debugSendLong(modbusConfig[2].PARA.uiRegisterID,2);
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"TIMEOUT_3",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		ucModbusConfigPresent=1;
		ASCIIHexToNumber(ucGeneralPurposeBuffer, 2);
		modbusConfig[2].PARA.uiTimeOutMs =  uConvert.uiIntVar;
		debugSendStr((UINT8C*)"\r\n  TIMEOUT_3 : ");
		debugSendLong(modbusConfig[2].PARA.uiTimeOutMs,2);
	}
	if(ucModbusConfigPresent)
	{
		debugSendStr((UINT8C*)"\r\n  Saving Modbus3 config : ");
		writeExtEEPROMArray(MEMORY_LOC_MODBUS_CONFIG+(2*MEMORY_LOC_MODBUS_CONFIG_SIZE_INDIVIDUAL),modbusConfig[2].ucArray,MEMORY_LOC_MODBUS_CONFIG_SIZE_INDIVIDUAL);	
	}
	
	
	
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"DEBUG",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		if(isStringsEqual(ucGeneralPurposeBuffer,(UINT8*)"ALL")==SUCCESS)
			flagsDebug.ucDebugMode=DEBUG_MODE_ALL;
		else if(isStringsEqual(ucGeneralPurposeBuffer,(UINT8*)"NETWORK")==SUCCESS)
			flagsDebug.ucDebugMode=DEBUG_MODE_NETWORK;
		else if(isStringsEqual(ucGeneralPurposeBuffer,(UINT8*)"LOGGER")==SUCCESS)
			flagsDebug.ucDebugMode=DEBUG_MODE_LOGGER;
		else
			flagsDebug.ucDebugMode=DEBUG_MODE_OFF;
		debugSendStr((UINT8C*)"\r\n  DEBUG : ");
		debugSendStr(ucGeneralPurposeBuffer);
		btSendStr((UINT8C*)"{\"DEBUG\":\"OK\"}\r\n");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"SIM_ALARM",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		debugSendStr((UINT8C*)"\r\n SIM_ALARM:");
		debugSendStr((UINT8C*)"\r\n  Pressure  = ");
		debugSendFloatAuto(channelConfig[0].PARA.fValue);
		debugSendStr((UINT8C*)"\r\n  Pulse Cnt = ");
		debugSendLongAuto(system.ulPulseCounter);
		system.ucSMSAlarmIndex = 0;
		system.fSMSAlarmValue  = channelConfig[0].PARA.fValue;
		system.ucSMSSimulated  = 1;
		if(meter.PARA.ucAlertMobileNumber[0] != 0x00)
			system.ucFlagSendSMSAlert = 1;
		else
			debugSendStr((UINT8C*)"\r\n  (no alert number set)");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"XMIT_NOW",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		debugSendStr((UINT8C*)"\r\n XMIT_NOW : saving and transmitting");
		saveChannelDataToFlash();
		system.ucFlagPowerUpSendData=0;
		system.ucDataTransmitMaxdDurationMin = meter.PARA.ucMaxTranmissionInverwal ? meter.PARA.ucMaxTranmissionInverwal : 1;
		system.ucDataTransmitMaxdDurationMinExtWakeup = meter.PARA.ucMaxTranmissionInverwal ? meter.PARA.ucMaxTranmissionInverwal : 1;
		system.ucFlagXmitNow=1;
	}

	/* ---- Certificate provisioning (Method 1: direct BT upload) ---- */

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CERT_WRITE_START",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		UINT8 ucIdx=0;
		uiCertWriteTotal=0;
		while(ucGeneralPurposeBuffer[ucIdx]>='0' && ucGeneralPurposeBuffer[ucIdx]<='9' && ucIdx<5)
			uiCertWriteTotal=(UINT16)(uiCertWriteTotal*10+(ucGeneralPurposeBuffer[ucIdx++]-'0'));
		uiCertWriteOffset=0;
		writeExtEEPROMChar(MEMORY_LOC_CERT_SOURCE,CERT_SOURCE_UNKNOWN);
		debugSendStr((UINT8C*)"\r\n CERT_WRITE_START size=");
		debugSendLong(uiCertWriteTotal,4);
		btSendStr((UINT8C*)"{\"CERT_WRITE_START\":\"OK\"}\r\n");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CERT_WRITE_DATA",ucGeneralPurposeBuffer,GENERAL_PURPOSE_BUFF_SIZE)==SUCCESS)
	{
		UINT16 uiIdx=0;
		UINT8 ucHi,ucLo,ucByte;
		while(ucGeneralPurposeBuffer[uiIdx]!=0 && ucGeneralPurposeBuffer[uiIdx+1]!=0
		      && uiCertWriteOffset<MEMORY_CERT_MAX_SIZE)
		{
			ucHi=ucGeneralPurposeBuffer[uiIdx];
			if(ucHi>='0'&&ucHi<='9') ucHi-='0';
			else if(ucHi>='A'&&ucHi<='F') ucHi=(UINT8)(ucHi-'A'+10);
			else if(ucHi>='a'&&ucHi<='f') ucHi=(UINT8)(ucHi-'a'+10);
			else break;
			ucLo=ucGeneralPurposeBuffer[uiIdx+1];
			if(ucLo>='0'&&ucLo<='9') ucLo-='0';
			else if(ucLo>='A'&&ucLo<='F') ucLo=(UINT8)(ucLo-'A'+10);
			else if(ucLo>='a'&&ucLo<='f') ucLo=(UINT8)(ucLo-'a'+10);
			else break;
			ucByte=(UINT8)((ucHi<<4)|ucLo);
			writeExtEEPROMChar((UINT16)(MEMORY_LOC_CERT_DATA+uiCertWriteOffset),ucByte);
			uiCertWriteOffset++;
			uiIdx+=2;
		}
		debugSendStr((UINT8C*)"\r\n CERT_WRITE_DATA offset=");
		debugSendLong(uiCertWriteOffset,4);
		btSendStr((UINT8C*)"{\"CERT_WRITE_DATA\":\"OK\"}\r\n");
	}

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CERT_WRITE_END",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		writeExtEEPROMInt(MEMORY_LOC_CERT_LEN,uiCertWriteOffset);
		writeExtEEPROMChar(MEMORY_LOC_CERT_SOURCE,CERT_SOURCE_NEW_FILE_RECEIVED);
		debugSendStr((UINT8C*)"\r\n CERT_WRITE_END size=");
		debugSendLong(uiCertWriteOffset,4);
		btSendStr((UINT8C*)"{\"CERT_WRITE_END\":\"OK\"}\r\n");
		uiCertWriteOffset=0;
		uiCertWriteTotal=0;
	}

	/* ---- Certificate FTP config (Method 2: FTP download) ---- */

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CERT_FTP_SERVER",certFtpConfig.PARA.ucServer,50)==SUCCESS)
	{
		writeExtEEPROMArray(MEMORY_LOC_CERT_FTP_CONFIG,certFtpConfig.ucArray,MEMORY_LOC_CERT_FTP_CONFIG_SIZE);
		debugSendStr((UINT8C*)"\r\n CERT_FTP_SERVER : ");
		debugSendStr(certFtpConfig.PARA.ucServer);
		btSendStr((UINT8C*)"{\"CERT_FTP_SERVER\":\"OK\"}\r\n");
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CERT_FTP_PORT",certFtpConfig.PARA.ucPort,6)==SUCCESS)
	{
		writeExtEEPROMArray(MEMORY_LOC_CERT_FTP_CONFIG,certFtpConfig.ucArray,MEMORY_LOC_CERT_FTP_CONFIG_SIZE);
		debugSendStr((UINT8C*)"\r\n CERT_FTP_PORT : ");
		debugSendStr(certFtpConfig.PARA.ucPort);
		btSendStr((UINT8C*)"{\"CERT_FTP_PORT\":\"OK\"}\r\n");
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CERT_FTP_USER",certFtpConfig.PARA.ucUser,30)==SUCCESS)
	{
		writeExtEEPROMArray(MEMORY_LOC_CERT_FTP_CONFIG,certFtpConfig.ucArray,MEMORY_LOC_CERT_FTP_CONFIG_SIZE);
		debugSendStr((UINT8C*)"\r\n CERT_FTP_USER : ");
		debugSendStr(certFtpConfig.PARA.ucUser);
		btSendStr((UINT8C*)"{\"CERT_FTP_USER\":\"OK\"}\r\n");
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CERT_FTP_PASS",certFtpConfig.PARA.ucPass,30)==SUCCESS)
	{
		writeExtEEPROMArray(MEMORY_LOC_CERT_FTP_CONFIG,certFtpConfig.ucArray,MEMORY_LOC_CERT_FTP_CONFIG_SIZE);
		debugSendStr((UINT8C*)"\r\n CERT_FTP_PASS : set");
		btSendStr((UINT8C*)"{\"CERT_FTP_PASS\":\"OK\"}\r\n");
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CERT_FTP_PATH",certFtpConfig.PARA.ucPath,54)==SUCCESS)
	{
		writeExtEEPROMArray(MEMORY_LOC_CERT_FTP_CONFIG,certFtpConfig.ucArray,MEMORY_LOC_CERT_FTP_CONFIG_SIZE);
		debugSendStr((UINT8C*)"\r\n CERT_FTP_PATH : ");
		debugSendStr(certFtpConfig.PARA.ucPath);
		btSendStr((UINT8C*)"{\"CERT_FTP_PATH\":\"OK\"}\r\n");
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"CERT_FTP_DOWNLOAD",ucGeneralPurposeBuffer,10)==SUCCESS)
	{
		system.ucFlagDownloadCert=1;
		debugSendStr((UINT8C*)"\r\n CERT_FTP_DOWNLOAD : pending");
		btSendStr((UINT8C*)"{\"CERT_FTP_DOWNLOAD\":\"PENDING\"}\r\n");
	}

	/* ---- Extra alert mobile numbers ---- */

	if(getParameterFromJsonString(pucBuffer,(UINT8*)"MOBILE_2",ucAlertMobileNumber2,MEMORY_LOC_ALERT_MOBILE_NO_2_LEN)==SUCCESS)
	{
		writeExtEEPROMArray(MEMORY_LOC_ALERT_MOBILE_NO_2,ucAlertMobileNumber2,MEMORY_LOC_ALERT_MOBILE_NO_2_LEN);
		debugSendStr((UINT8C*)"\r\n MOBILE_2 : ");
		debugSendStr(ucAlertMobileNumber2);
		btSendStr((UINT8C*)"{\"MOBILE_2\":\"OK\"}\r\n");
	}
	if(getParameterFromJsonString(pucBuffer,(UINT8*)"MOBILE_3",ucAlertMobileNumber3,MEMORY_LOC_ALERT_MOBILE_NO_3_LEN)==SUCCESS)
	{
		writeExtEEPROMArray(MEMORY_LOC_ALERT_MOBILE_NO_3,ucAlertMobileNumber3,MEMORY_LOC_ALERT_MOBILE_NO_3_LEN);
		debugSendStr((UINT8C*)"\r\n MOBILE_3 : ");
		debugSendStr(ucAlertMobileNumber3);
		btSendStr((UINT8C*)"{\"MOBILE_3\":\"OK\"}\r\n");
	}

	if(ucClearBuffer==BUFFER_CLEAR)
	{
		for(uiTempF=0;uiTempF<uiBufferSize;uiTempF++)
		{
			pucBuffer[uiTempF]=0x00;
		}
	}
	
					
	
}



