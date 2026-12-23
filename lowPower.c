#include "lowPower.h"
#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"
#include "r_cg_timer.h"
#include "r_cg_wdt.h"
#include "r_cg_adc.h"
#include "r_cg_serial.h"

#include "global.h"
#include "iomap.h"
#include "uart.h"
#include "delay.h"
#include "logger.h"
#include "delay.h"
#include "memory.h"
#include "generalfunctions.h"

void goToLowPower(UINT8 ucSleepSeconds)
{
	while(ucSleepSeconds--)
	{
		R_WDT_Restart();
		STOP();
		if ( (system.ucFlagAcqdataFlag==1) || (system.ucFlagPowerStatus==LOGGER_STATUS_POWER_UP_FULL) )
		{
			
			return;
				
		}
			
	}
	
	
}


void startUARTRS485(void)
{
	RS485_POWER=RS485_POWER_ON;
	R_UART3_Start();
	R_UART3_Receive(&uartRS485.ucReceiveData,1);
	RS485DE_PIN_STATUS=RS485DE_DISABLE;
	RS485RE_PIN_STATUS=RS485RE_ENABLE;
	
	system.ucFlagPowerONRS485=1;
}
void shutdownUARTRS485(void)
{
	RS485_POWER=RS485_POWER_OFF;
	RS485DE_PIN_STATUS=RS485DE_DISABLE;
	RS485RE_PIN_STATUS=RS485RE_ENABLE;
	R_UART3_Stop();
	
	system.ucFlagPowerONRS485=0;
}



void startUARTModem(void)
{
	MODEM_PWR=MODEM_PWR_ENABLE;
	
	R_UART2_Start();
	R_UART2_Receive(&uartModem.ucReceiveData,1);
	system.ucFlagPowerONModem=1;
	
}
void shutdownUARTModem(void)
{
	MODEM_PWR=MODEM_PWR_DISABLE;
	MODEM_PWR_KEY=0;
	R_UART2_Stop();
	system.ucFlagPowerONModem=0;
	system.ucModemRestarted=1;
}

void btSetName(void)
{
	UINT8  ucCmd[40];
	UINT16 uiTimer;
	UINT16 uiLoc;
	UINT32 ulLen;

	copyString(ucCmd, 40, (UINT8*)"AT+NAME2CHL-");
	getStrLength(meter.PARA.ucMeterSlno, &ulLen);
	if(ulLen > 0)
		concatStirngsToStr1(ucCmd, meter.PARA.ucMeterSlno, 40);

	uartBluetooth.ucReceiveCount    = 0;
	uartBluetooth.ucReceiveFlag     = 0;
	uartBluetooth.uiLineIdleTimerMs = 0;
	uartBluetooth.ucRecvBuffer[0]   = 0x00;

	debugSendStr((UINT8C*)"\r\nBT : set name -> ");
	debugSendStr(ucCmd);

	/* HC-06: no \r\n terminator; module processes on idle */
	UARTSendStr(UART_PORT_BLUETOOTH, ucCmd);

	/* poll up to 1500 ms for "OKsetname" response */
	for(uiTimer = 0; uiTimer < 1500; uiTimer++)
	{
		delayMs(1);
		if(uartBluetooth.ucReceiveCount > 0)
		{
			uartBluetooth.ucRecvBuffer[uartBluetooth.ucReceiveCount] = 0x00;
			if(searchString(uartBluetooth.ucRecvBuffer, uartBluetooth.ucReceiveCount,
			                (UINT8*)"OKsetname", 9, &uiLoc) == SUCCESS)
			{
				debugSendStr((UINT8C*)"\r\nBT : name OK");
				break;
			}
		}
	}

	uartBluetooth.ucReceiveCount    = 0;
	uartBluetooth.ucReceiveFlag     = 0;
	uartBluetooth.uiLineIdleTimerMs = 0;
}

void startUARTBluetooth(void)
{
	PM3 &= 0xFDU;   /* ensure P3.1 is output mode before driving it */
	BLUETOOTH_POWER=BLUETOOTH_POWER_OFF;
	delayMs(10);
	BLUETOOTH_POWER=BLUETOOTH_POWER_ON;
	delayMs(1000);

	/* Reset receive state so stale data from the previous session does not
	   confuse checkBufferForCommands or trigger a spurious ucReceiveFlag. */
	uartBluetooth.ucReceiveCount    = 0;
	uartBluetooth.ucReceiveFlag     = 0;
	uartBluetooth.uiLineIdleTimerMs = 0;
	uartBluetooth.ucRecvBuffer[0]   = 0x00;

	/* Step 1: send AT+BAUD4 at 115200 baud.
	   Force SPS0/SDR00 to 115200 regardless of what the previous session
	   left them at.  An HC-06 at factory-default 115200 will process the
	   command and switch to 9600 permanently.  An HC-06 that is already at
	   9600 (all sessions after the first) will receive the frame as noise
	   at the baud mismatch and silently ignore it — avoiding the ~2 s
	   BT-stack restart that would otherwise make it unreachable when the
	   MCU enters BT_WAIT.
	   TX (CH0) may be running at 9600 for debug-only output after a prior
	   BT shutdown — stop it before touching the baud-rate registers. */
	STMK0 = 1U;
	ST0  |= _0001_SAU_CH0_STOP_TRG_ON;
	SOE0 &= ~_0001_SAU_CH0_OUTPUT_ENABLE;
	STIF0 = 0U;
	SPS0 = (SPS0 & 0xFFF0U) | _0001_SAU_CK00_FCLK_1;  /* CK00 = fCLK/2 = 16 MHz */
	SDR00 = _8800_UART0_TRANSMIT_DIVISOR;               /* 115200 baud TX         */
	R_UART0_Start();
	SRMK0 = 1U;   /* suppress RX interrupt – AT response is not needed */
	UARTSendStr(UART_PORT_BLUETOOTH, (UINT8*)"AT+BAUD4");
	delayMs(300);
	R_UART0_Stop();

	/* Step 2: switch MCU UART0 to 9600 baud.
	   CK00 = fCLK / 2^4 = 2 MHz; divisor n=104 gives 9615 baud (0.16% error). */
	SPS0 = (SPS0 & 0xFFF0U) | 0x0004U;
	SDR00 = 0xCE00U;
	SDR01 = 0xCE00U;

	/* Discard anything buffered during the AT phase. */
	uartBluetooth.ucReceiveCount    = 0;
	uartBluetooth.ucReceiveFlag     = 0;
	uartBluetooth.uiLineIdleTimerMs = 0;
	uartBluetooth.ucRecvBuffer[0]   = 0x00;

	R_UART0_Start();
	R_UART0_Receive(&uartBluetooth.ucReceiveData,1);
	system.ucFlagPowerONBluetooth=1;

	LED_STATUS=LED_ON;  delayMs(200);
	LED_STATUS=LED_OFF; delayMs(200);
	LED_STATUS=LED_ON;  delayMs(200);
	LED_STATUS=LED_OFF;
}
void shutdownUARTBluetooth(void)
{
	if(system.ucFlagPowerONBluetooth)
	{
		LED_STATUS=LED_ON;  delayMs(200);
		LED_STATUS=LED_OFF; delayMs(200);
		LED_STATUS=LED_ON;  delayMs(200);
		LED_STATUS=LED_OFF;
	}
	BLUETOOTH_POWER=BLUETOOTH_POWER_OFF;
	R_UART0_Stop();                              /* stop both channels cleanly */
	/* Restart TX (CH0) only so debug output continues when HC-06 is off.
	   Baud registers (SPS0/SDR00) are already at 9600 from the BT session. */
	SO0  |= _0001_SAU_CH0_DATA_OUTPUT_1;
	SOE0 |= _0001_SAU_CH0_OUTPUT_ENABLE;
	SS0  |= _0001_SAU_CH0_START_TRG_ON;
	STIF0 = 0U;
	STMK0 = 0U;                                  /* enable TX interrupt */
	/* CH1 (RX) intentionally left stopped — HC-06 is unpowered */
	system.ucFlagPowerONBluetooth=0;
}

void startUARTDebug(void)
{
	R_UART0_Start();
	R_UART0_Receive(&uartBluetooth.ucReceiveData, 1);
	system.ucFlagPowerONBluetooth=1;
}

void shutDownADCModules(void)
{
	ANALOG_POWER=ANALOG_POWER_OFF;
	R_ADC_Set_OperationOff();
	R_ADC_Stop();
	ADCEN = 0U;
	system.ucFlagPowerONAnalog=0;
}

void startADCModule(void)
{
	ANALOG_POWER=ANALOG_POWER_ON;
	ADCEN = 1U;
	R_ADC_Create();
	R_ADC_Start();
	R_ADC_Set_OperationOn();
	system.ucFlagPowerONAnalog=1;

}