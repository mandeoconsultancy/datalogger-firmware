#include "mcp3422.h"

#include "eeprom.h"
#include "clock.h"
#include "delay.h"
#include "global.h"
#include "generalfunctions.h"
#include "analog.h"
#include "uart.h"

#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_serial.h"



	
	


F32 getVoltageFromMCP3422(UINT8 ucChannel,UINT8 ucNoOfBits,UINT8 ucGain, UINT8 ucNoOfSamples)
{
	F32 fValue=0;
	UINT8 ucData[5];
	UINT16 uiDelayTime=4;
	UINT16 uiDelayTimeTemp=0;
	UINT32 ulMaxADCValue=0;
	F32 fGainValue;
	UINT8 ucCntr=0;
	UINT8 ucStatus=0;
	UINT8 ucCnterRetry=10;
	INT32 ulAdcValue; INT32 ulAdcValueCumulative=0;
	//config
	ucData[0]=0x00;
	ucData[0] |= (ucChannel << 5); //channel
	ucData[0] |= (ucNoOfBits << 2); //nof of bits
	ucData[0] |= (ucGain); //gain
	ucData[0] |= 0b00010000; //contineous converstion
	
	if(ucNoOfBits==MCP3422_BITS_CURRENT_SENSOR_18_BIT)
	{
		uiDelayTime=300;
		ulMaxADCValue=131072;
	}
	else if(ucNoOfBits==MCP3422_BITS_CURRENT_SENSOR_16_BIT)
	{
		uiDelayTime=100;
		ulMaxADCValue=32768;
	}
	else if(ucNoOfBits==MCP3422_BITS_CURRENT_SENSOR_14_BIT)
	{
		uiDelayTime=40;
		ulMaxADCValue=8192;
	}
	else
	{
		uiDelayTime=8;
		ulMaxADCValue=2048;
	}
	
	if(ucGain==MCP3422_GAIN_1)
		fGainValue=1.0;
	else if(ucGain==MCP3422_GAIN_2)
		fGainValue=2.0;
	else if(ucGain==MCP3422_GAIN_4)
		fGainValue=4.0;
	else if(ucGain==MCP3422_GAIN_8)
		fGainValue=8.0;
	
	/* Re-init IICA0 before each use: clears stale peripheral state,
	   releases any bus lock via LREL0, and restores PM6 pin directions. */
	R_IICA0_Create();

	ucI2CError=0;
	ucI2CFlag=0;
	uiI2CTimerMs=250;
	R_IICA0_Master_Send(MCP3422_ADD,&ucData[0],1,0);
	while(ucI2CFlag==0)
	{
		if(uiI2CTimerMs==0)
		{
			R_IICA0_Stop_condition();
			if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
				debugSendStr((UINT8C*)"\r\nMCP3422: I2C bus hung (send timeout)");
			return 0.0;
		}
	}
	R_IICA0_Stop_condition();
	if(ucI2CError)
	{
		if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
			debugSendStr((UINT8C*)"\r\nMCP3422: I2C send NACK - device not responding");
		return 0.0;
	}
	
	
	for(ucCntr=0;ucCntr<ucNoOfSamples;ucCntr++)
	{	uiDelayTimeTemp=uiDelayTime;
		while(uiDelayTimeTemp)
		{
			
			ucI2CError=0;
			ucI2CFlag=0;
			uiI2CTimerMs=25;
			ucData[0]=0x00;
			R_IICA0_Master_Receive(MCP3422_ADD,&ucData,4,100);
			while(ucI2CFlag==0)
			{
				if(uiI2CTimerMs==0)
				{
					R_IICA0_Stop_condition();
					if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
						debugSendStr((UINT8C*)"\r\nMCP3422: I2C bus hung (receive timeout)");
					return 0.0;
				}
			}
			R_IICA0_Stop_condition();
			if(ucI2CError)
			{
				if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
					debugSendStr((UINT8C*)"\r\nMCP3422: I2C receive NACK - device not responding");
				return 0.0;
			}
			if(ucNoOfBits==MCP3422_BITS_CURRENT_SENSOR_18_BIT)
				ucStatus=ucData[3];
			else
				ucStatus=ucData[2];
			if(!(ucStatus&0b10000000))
				uiDelayTimeTemp=0;	
			else
				delayMs(1);
			if(uiDelayTimeTemp>0)	
				uiDelayTimeTemp--;
			
		}
		
		if(ucNoOfBits==MCP3422_BITS_CURRENT_SENSOR_18_BIT)
		{
			 ulAdcValue = ((UINT32)ucData[0] << 16) | ((UINT32)ucData[1] << 8) | (UINT32)ucData[2];
			 if (ulAdcValue & 0x20000) 
			 	ulAdcValue |= 0xFFFC0000;
			 
		}
		else
		{
			 ulAdcValue = ((UINT32)ucData[0] << 8) | (UINT32)ucData[1];
            		if (ulAdcValue & 0x8000) 
			 	ulAdcValue |= 0xFFFF0000; // Sign extend 16-bit value
		}
		
		ulAdcValueCumulative+=ulAdcValue;
	}

	ulAdcValue=ulAdcValueCumulative/ucNoOfSamples;
	fValue= ( (F32)ulAdcValue * MCP3422_VREF) / (F32)ulMaxADCValue / fGainValue;
	if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
	{
		debugSendStr((UINT8C*)"\r\nMCP3422 ch=");
		debugSendLong(ucChannel,1);
		debugSendStr((UINT8C*)" bits=");
		debugSendLong(ucNoOfBits,2);
		debugSendStr((UINT8C*)" rawADC=");
		debugSendLong((UINT32)ulAdcValue,8);
		debugSendStr((UINT8C*)" V=");
		debugSendFloat(fValue,6,6);
	}
	return fValue;
	
}

UINT8 writeToMCP3422( UINT8 ucDeviceAddress,UINT8 ucLocAddress,UINT8 ucData)
{

	unsigned char ucTraBuf[3];
	 R_WDT_Restart();
	
	ucTraBuf[0]=ucLocAddress;
	ucTraBuf[1]=ucData;
	
	ucI2CFlag=0;	
	uiI2CTimerMs=25;
	R_IICA0_Master_Send(ucDeviceAddress,&ucTraBuf[0],2,0);		
	while(ucI2CFlag==0)
	{
		if(uiI2CTimerMs==0)
		{
			R_IICA0_Stop_condition();
			return FAILURE;
		}
	}
	
	R_IICA0_Stop_condition();
	
	delayMs(1);
	//delay10Us(50);
	
	return SUCCESS;														
}

UINT8 readFromMCP3422(UINT8 ucDeviceAddress,UINT8* ucReadData)
{

	unsigned char ucStatus=FAILURE,ucTemp;
	unsigned char ucLowNibble,ucHighNibble;
	unsigned char ucTempData;


	unsigned char ucDataAdd[5];//=ucRTCREGAddress;
	ucDataAdd[0]=0b10110000;
	
	
	ucI2CFlag=0;	
	uiI2CTimerMs=25;
	R_IICA0_Master_Send(ucDeviceAddress,&ucDataAdd[0],1,10);		
	while(ucI2CFlag==0)
	{
		if(uiI2CTimerMs==0)
		{
			R_IICA0_Stop_condition();
			return FAILURE;
		}
	}

	delayMs(1000);
	for(ucStatus=0;ucStatus<10;ucStatus++)
	{
		ucI2CFlag=0;
		uiI2CTimerMs=25;
		R_IICA0_Master_Receive(ucDeviceAddress,&ucDataAdd,4,100);
		while(ucI2CFlag==0)
		{
			if(uiI2CTimerMs==0)
			{
				R_IICA0_Stop_condition();
				return FAILURE;
			}
		}
			
		R_IICA0_Stop_condition();
	}
	delayMs(100);
	//delay10Us(10);
	
	*ucReadData = ucTempData;

	return 0;

}



