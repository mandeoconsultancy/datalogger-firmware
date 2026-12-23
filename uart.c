#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"
#include "r_cg_serial.h"


#include "uart.h"
#include "generalFunctions.h"
#include "logger.h"

UART_BLUETOOTH uartBluetooth;
UART_MODEM uartModem;
UART_RS485 uartRS485;
FLAGS_DEBUG flagsDebug;


UINT8 UARTSendChar(UINT8 ucUARTModuleNo,UINT8 ucData)
{
    if(ucUARTModuleNo==UART_PORT_BLUETOOTH)
    {
        uartBluetooth.ucSendFlag=0;
	R_UART0_Send(&ucData,1);
	while(uartBluetooth.ucSendFlag==0);
    }
    else if(ucUARTModuleNo==UART_PORT_MODEM)
    {
        uartModem.ucSendFlag=0;
	R_UART2_Send(&ucData,1);
	while(uartModem.ucSendFlag==0);
    }
    else if(ucUARTModuleNo==UART_PORT_RS485)
    {
        uartRS485.ucSendFlag=0;
	R_UART3_Send(&ucData,1);
	while(uartRS485.ucSendFlag==0);
    }
 
    return SUCCESS;
}

UINT8 UARTSendStr(UINT8 ucUARTModuleNo,UINT8C *ucStr)
{
	unsigned char ucTraData=0;
	ucTraData=*ucStr;
	while(*ucStr)
	{
		UARTSendChar(ucUARTModuleNo,*ucStr++);
	}
    return SUCCESS;
}


UINT8 UARTSendLong(UINT8 ucUARTModuleNo,UINT32 ulNumber,UINT8 ucNoOfDigits)
{
	unsigned char ucArray[11];
	unsigned char ucResult;
	ucResult = intToASCIIStr(ulNumber,ucNoOfDigits,11,ucArray);
	if(ucResult == FAILURE)
	{
		return FAILURE;
	}
	UARTSendStr(ucUARTModuleNo,ucArray);
	return SUCCESS;
}

UINT8 UARTSendFloat(UINT8 ucUARTModuleNo,F32 fData,UINT8 ucNoOfDigitsReal,UINT8 ucNoOfDigitFraction)
{
	unsigned char ucArray[15];
	floatToASCIIStr(fData,ucNoOfDigitsReal,ucNoOfDigitFraction,15,ucArray);
	UARTSendStr(ucUARTModuleNo,ucArray);
	return SUCCESS;
}

/* ── Protocol responses ─────────────────────────────────────────────────────
   These fire whenever BT is powered, regardless of debug mode.
   Used for JSON command responses the app must always receive. */

UINT8 btSendStr(UINT8C *ucStr)
{
	if(system.ucFlagPowerONBluetooth==0) return SUCCESS;
	while(*ucStr)
		UARTSendChar(UART_PORT_BLUETOOTH,*ucStr++);
	return SUCCESS;
}

UINT8 btSendStrJsonSafe(UINT8C *ucStr)
{
	if(system.ucFlagPowerONBluetooth==0) return SUCCESS;
	while(*ucStr)
	{
		UARTSendChar(UART_PORT_BLUETOOTH, (*ucStr == '"') ? ' ' : *ucStr);
		ucStr++;
	}
	return SUCCESS;
}

UINT8 btSendLong(UINT32 ulNumber,UINT8 ucNoOfDigits)
{
	if(system.ucFlagPowerONBluetooth==0) return SUCCESS;
	UARTSendLong(UART_PORT_BLUETOOTH,ulNumber,ucNoOfDigits);
	return SUCCESS;
}

UINT8 btSendLongAuto(UINT32 ulNumber)
{
	UINT8 ucNoOfDigits;
	if(system.ucFlagPowerONBluetooth==0) return SUCCESS;
	ucNoOfDigits=getNoOfDigits(ulNumber);
	UARTSendLong(UART_PORT_BLUETOOTH,ulNumber,ucNoOfDigits);
	return SUCCESS;
}

/* ── Debug output ────────────────────────────────────────────────────────────
   Suppressed when ucDebugMode == DEBUG_MODE_OFF.
   Caller-side if-blocks in modem.c / logger.c further filter by category. */

UINT8 debugSendChar(UINT8 ucData)
{
	if(flagsDebug.ucDebugMode==DEBUG_MODE_OFF) return SUCCESS;
	UARTSendChar(UART_PORT_BLUETOOTH,ucData);
	return SUCCESS;
}

UINT8 debugSendStr(UINT8C *ucStr)
{
	unsigned char ucTraData=0;
	if(flagsDebug.ucDebugMode==DEBUG_MODE_OFF) return SUCCESS;
	ucTraData=*ucStr;
	while(*ucStr)
	{
		UARTSendChar(UART_PORT_BLUETOOTH,*ucStr++);
	}
    	return SUCCESS;
}

UINT8 debugSendStrJsonSafe(UINT8C *ucStr)
{
	if(flagsDebug.ucDebugMode==DEBUG_MODE_OFF) return SUCCESS;
	while(*ucStr)
	{
		UARTSendChar(UART_PORT_BLUETOOTH, (*ucStr == '"') ? ' ' : *ucStr);
		ucStr++;
	}
	return SUCCESS;
}

UINT8 debugSendLong(UINT32 ulNumber,UINT8 ucNoOfDigits)
{
	if(flagsDebug.ucDebugMode==DEBUG_MODE_OFF) return SUCCESS;
	UARTSendLong(UART_PORT_BLUETOOTH,ulNumber,ucNoOfDigits);
	return SUCCESS;
}

UINT8 debugSendFloat(F32 fData,UINT8 ucNoOfDigitsReal,UINT8 ucNoOfDigitFraction)
{
	if(flagsDebug.ucDebugMode==DEBUG_MODE_OFF) return SUCCESS;
	UARTSendFloat(UART_PORT_BLUETOOTH,fData,ucNoOfDigitsReal,ucNoOfDigitFraction);
	return SUCCESS;
}

UINT8 debugSendLongAuto(UINT32 ulNumber)
{
	UINT8 ucNoOfDigits;
	if(flagsDebug.ucDebugMode==DEBUG_MODE_OFF) return SUCCESS;
	ucNoOfDigits=getNoOfDigits(ulNumber);
	UARTSendLong(UART_PORT_BLUETOOTH,ulNumber,ucNoOfDigits);
	return SUCCESS;
}

UINT8 debugSendFloatAuto(F32 fData)
{
	unsigned char ucArray[15];
	UINT8 ucNoOfDigitsReal=0;
	if(flagsDebug.ucDebugMode==DEBUG_MODE_OFF) return SUCCESS;
	if(fData<0)
		UARTSendStr(UART_PORT_BLUETOOTH,ucArray);
	ucNoOfDigitsReal=getNoOfDigits((UINT32)fData);
	floatToASCIIStr(fData,ucNoOfDigitsReal,2,15,ucArray);
	UARTSendStr(UART_PORT_BLUETOOTH,ucArray);
	return SUCCESS;
}

UINT8 debugSendATCommand(UINT8C *ucStr)
{
	UINT8 ucTraData=0;
	if(flagsDebug.ucDebugMode==DEBUG_MODE_OFF) return SUCCESS;
	ucTraData=*ucStr;
	while(*ucStr)
	{
		ucTraData=*ucStr++;
		if((ucTraData==0x0d)|| (ucTraData==0x0a))
			ucTraData='_';
		UARTSendChar(UART_PORT_BLUETOOTH,ucTraData);
	}
    	return SUCCESS;
}

/* Reconfigure UART3 (RS485) for the given baud rate and frame format.
   Only UART_PORT_RS485 is supported.
   UART2 (modem) uses CK00, so adjusting CK01 in SPS1 does not affect it.
   SDR formula: SDR[15:9] = CK01/(2*baud) - 1 (max SDR[15:9] = 127).
   fCLK = 32 MHz; CK01 = fCLK/2^4 = 2 MHz cannot reach 4800 (needs SDR[15:9]=207),
   so 4800 baud switches CK01 to fCLK/2^5 = 1 MHz instead. */
void ucUartInit(UINT8 ucUartType, UINT8 ucBaud, UINT8 ucDataBits, UINT8 ucParity, UINT8 ucStopBits)
{
	UINT16 uiSDR;
	UINT16 uiLen;
	UINT16 uiPar;
	UINT16 uiStop;

	if(ucUartType != UART_PORT_RS485) return;

	/* Baud rate → CK01 prescaler + SDR lookup.
	   Each case sets SPS1[7:4] explicitly so residual state never matters. */
	switch(ucBaud)
	{
		case UART_BAUD_4800:
			/* 1 MHz clock: SDR[15:9]=103 → 1e6/(2*104) = 4808 baud (0.16% err) */
			SPS1 = (SPS1 & 0x000FU) | _0050_SAU_CK01_FCLK_5;
			uiSDR = 0xCE00U;
			break;
		case UART_BAUD_19200:
			SPS1 = (SPS1 & 0x000FU) | _0040_SAU_CK01_FCLK_4;
			uiSDR = 0x6600U;  /* 2e6/(2*52)  = 19231 baud (0.16% err) */
			break;
		case UART_BAUD_38400:
			SPS1 = (SPS1 & 0x000FU) | _0040_SAU_CK01_FCLK_4;
			uiSDR = 0x3200U;  /* 2e6/(2*26)  = 38462 baud (0.16% err) */
			break;
		case UART_BAUD_57600:
			SPS1 = (SPS1 & 0x000FU) | _0040_SAU_CK01_FCLK_4;
			uiSDR = 0x2000U;  /* 2e6/(2*17)  = 58824 baud (2.1%  err) */
			break;
		case UART_BAUD_115200:
			SPS1 = (SPS1 & 0x000FU) | _0040_SAU_CK01_FCLK_4;
			uiSDR = 0x1000U;  /* 2e6/(2*9)   = 111111 baud (3.5% err) */
			break;
		case UART_BAUD_9600:
		default:
			SPS1 = (SPS1 & 0x000FU) | _0040_SAU_CK01_FCLK_4;
			uiSDR = 0xCE00U;  /* 2e6/(2*104) = 9615 baud  (0.16% err) */
			break;
	}

	/* Data length */
	switch(ucDataBits)
	{
		case UART_DATABIT_SEVEN: uiLen = _0006_SAU_LENGTH_7; break;
		case UART_DATABIT_EIGHT:
		default:                 uiLen = _0007_SAU_LENGTH_8; break;
	}

	/* Parity */
	switch(ucParity)
	{
		case UART_PARITY_ODD:  uiPar = _0300_SAU_PARITY_ODD;  break;
		case UART_PARITY_EVEN: uiPar = _0200_SAU_PARITY_EVEN; break;
		default:               uiPar = _0000_SAU_PARITY_NONE; break;
	}

	/* Stop bits */
	uiStop = (ucStopBits == UART_STOPBIT_TWO) ? _0020_SAU_STOP_2 : _0010_SAU_STOP_1;

	R_UART3_Reinit(uiSDR, uiLen | uiPar | uiStop);
}

