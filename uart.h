#ifndef _UART_H_
#define _UART_H_

#include "r_cg_macrodriver.h"
#include "r_cg_cgc.h"
#include "r_cg_port.h"

#include "global.h"

#define UART_PORT_BLUETOOTH	 0
#define UART_PORT_MODEM		 2
#define UART_PORT_RS485		 3



#define UART_BAUD_4800		0
#define UART_BAUD_9600		1
#define UART_BAUD_19200		2
#define UART_BAUD_38400		3
#define UART_BAUD_57600		4
#define UART_BAUD_115200	5

#define UART_PARITY_NONE	0
#define UART_PARITY_ODD		1
#define UART_PARITY_EVEN	2	

#define UART_STOPBIT_ONE	0
#define UART_STOPBIT_NO		1
#define UART_STOPBIT_TWO	2

#define UART_DATABIT_EIGHT	0
#define UART_DATABIT_SEVEN	1
#define UART_DATABIT_NINE	2

#define UART_BLUETOOTH_REC_BUFFER_SIZE		1024

#define UART_MODEM_REC_BUFFER_SIZE		1536
#define UART_MODEM_TRA_BUFFER_SIZE		1024

#define UART_RS485_REC_BUFFER_SIZE		25

typedef struct{
	    	UINT8 ucSendFlag;
		UINT8 ucReceiveFlag;
		UINT8 ucReceiveData;
		UINT8 ucDummy;
		UINT16 ucReceiveCount;
		UINT8 ucRecvBuffer[UART_BLUETOOTH_REC_BUFFER_SIZE];
		UINT16 uiLineIdleTimerMs;
		UINT16 uiTimerMs;
	}UART_BLUETOOTH;

extern UART_BLUETOOTH uartBluetooth;



typedef struct{
	    	UINT8 ucSendFlag;
		UINT8 ucReceiveFlag;
		UINT8 ucReceiveData;
		UINT16 uiReceiveCount;
		UINT16 uiTransmitCount;
		UINT8 ucRecvBuffer[UART_MODEM_REC_BUFFER_SIZE];
		UINT8 ucTraBuffer[UART_MODEM_TRA_BUFFER_SIZE];
		UINT16 uiLineIdleTimerMs;
		UINT16 uiTimerMs;
	}UART_MODEM;

extern UART_MODEM uartModem;


typedef struct{
	    	UINT8 ucSendFlag;
		UINT8 ucReceiveFlag;
		UINT8 ucReceiveData;
		UINT8 ucReceiveCount;
		UINT8 ucFlagWaitForStartPacket;
		UINT8 ucRecvBuffer[UART_RS485_REC_BUFFER_SIZE];
		UINT16 uiLineIdleTimerMs;
		UINT16 uiTimerMs;
		
	}UART_RS485;

extern UART_RS485 uartRS485;


#define DEBUG_MODE_OFF     0
#define DEBUG_MODE_ALL     1
#define DEBUG_MODE_NETWORK 2
#define DEBUG_MODE_LOGGER  3
#define DEBUG_MODE_SENSOR  DEBUG_MODE_LOGGER   /* alias */

typedef struct{
	UINT8 ucDebugMode;
}FLAGS_DEBUG;
extern FLAGS_DEBUG flagsDebug;


void ucUartInit(UINT8 ucUartType, UINT8 ucBaud, UINT8 ucDataBits, UINT8 ucParity, UINT8 ucStopBits);
UINT8 UARTSendChar(UINT8 ucUARTModuleNo,UINT8 ucData);
UINT8 UARTSendStr(UINT8 ucUARTModuleNo,UINT8C *ucStr);
UINT8 UARTSendLong(UINT8 ucUARTModuleNo,UINT32 ulNumber,UINT8 ucNoOfDigits);
UINT8 UARTSendFloat(UINT8 ucUARTModuleNo,F32 fData,UINT8 ucNoOfDigitsReal,UINT8 ucNoOfDigitFraction);

/* BT protocol responses — sent whenever BT is powered, regardless of debug mode. */
UINT8 btSendStr(UINT8C *ucStr);
UINT8 btSendStrJsonSafe(UINT8C *ucStr);
UINT8 btSendLong(UINT32 ulNumber,UINT8 ucNoOfDigits);
UINT8 btSendLongAuto(UINT32 ulNumber);

/* Debug output — suppressed when ucDebugMode == DEBUG_MODE_OFF. */
UINT8 debugSendChar(UINT8 ucData);
UINT8 debugSendStr(UINT8C *ucStr);
UINT8 debugSendStrJsonSafe(UINT8C *ucStr);
UINT8 debugSendLong(UINT32 ulNumber,UINT8 ucNoOfDigits);
UINT8 debugSendFloat(F32 fData,UINT8 ucNoOfDigitsReal,UINT8 ucNoOfDigitFraction);
UINT8 debugSendATCommand(UINT8C *ucStr);

UINT8 debugSendLong(UINT32 ulNumber,UINT8 ucNoOfDigits);
UINT8 debugSendLongAuto(UINT32 ulNumber);
UINT8 debugSendFloatAuto(F32 fData);


#endif