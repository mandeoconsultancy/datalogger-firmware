#include "analog.h"
#include "global.h"
#include "logger.h"
#include "uart.h"
#include "iomap.h"
#include "delay.h"
#include "mcp3422.h"
#include "lowPower.h"

#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"

ANALOG analog;

UINT32 getADCValue(UINT8 ucChannel)
{
 	UINT32 uiADCValue=0;
	UINT8 ucCntr=0;
	for(ucCntr=0;ucCntr<25;ucCntr++)
	{
		ADS = ucChannel;
		ADIF = 0;
		while(ADIF == 0);
		uiADCValue += (ADCR >> 6U);
		
	}
	uiADCValue=uiADCValue/25;
	return uiADCValue;
}


void getPressureValue()
{
	
	startADCModule();
	delayMs(20);//sensor settling delay
	analog.fPressureIntVolts=getVoltageFromMCP3422(MCP3422_CHANNEL_PRESSURE_SENSOR,MCP3422_BITS_CURRENT_SENSOR_18_BIT,MCP3422_GAIN_1,MCP3422_NO_OF_SAMPLES);
	analog.fPressure=analog.fPressureIntVolts * PRESSURE_SENSOR_CONVERSION_FACTOR_BAR;
	shutDownADCModules();
	if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
	{
		debugSendStr((UINT8C*)"\r\nPressure: rawV=");
		debugSendFloat(analog.fPressureIntVolts,6,6);
		debugSendStr((UINT8C*)" bar=");
		debugSendFloat(analog.fPressure,7,3);
	}
}

void getCurrentValue()
{
	startADCModule();
	delayMs(20);//sensor settling delay
	analog.fCurrentIntVolts=getVoltageFromMCP3422(MCP3422_CHANNEL_CURRENT_SENSOR,MCP3422_BITS_CURRENT_SENSOR_12_BIT,MCP3422_GAIN_1,MCP3422_NO_OF_SAMPLES);
	analog.fCurrent=analog.fCurrentIntVolts*CURRENT_SENSOR_CONVERSION_FACTOR;
	shutDownADCModules();
}



void getOnSupplyVolts(void)
{
	startADCModule();
	delayMs(20);//sensor settling delay
	analog.fSupplyVolts=(float)getADCValue(ADC_CH_SUPPLY)*ADC_MULT_FACTOR_VOLTS;
	analog.fSupplyVolts=(analog.fBatteryVolts*ADC_MULT_FACTOR_SUPPLY_VOLTS)+0.7;
	
	analog.fBatteryVolts=(float)getADCValue(ADC_CH_BATTERY)*ADC_MULT_FACTOR_VOLTS;
	analog.fBatteryVolts=(analog.fBatteryVolts*ADC_MULT_FACTOR_SUPPLY_VOLTS)+0.7;
	
	shutDownADCModules();
	
	if( (flagsDebug.ucDebugMode==DEBUG_MODE_ALL) || (flagsDebug.ucDebugMode==DEBUG_MODE_LOGGER) )
	{
		debugSendStr((UINT8C*)"\r\ngetOnSupplyVolts, SV= ");			
		debugSendFloat(analog.fSupplyVolts,5,3);
		debugSendStr((UINT8C*)", BV= ");			
		debugSendFloat(analog.fBatteryVolts,5,3);
		
	}	
}